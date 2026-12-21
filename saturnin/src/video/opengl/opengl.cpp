//
// opengl.cpp
// Saturnin
//
// Copyright (c) 2018 Renaud Toumazet
//
// Licensed under the Apache License, Version 2.0 (the "License");
// you may not use this file except in compliance with the License.
// You may obtain a copy of the License at
//
// http://www.apache.org/licenses/LICENSE-2.0
//
// Unless required by applicable law or agreed to in writing, software
// distributed under the License is distributed on an "AS IS" BASIS,
// WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
// See the License for the specific language governing permissions and
// limitations under the License.
//

#include <saturnin/src/pch.h>
#include <saturnin/src/video/opengl/opengl.h>
#include <Windows.h> // removes C4005 warning
#include <algorithm>
#include <cstdlib>    // getenv
#include <fstream>    // ifstream
#include <filesystem> // filesystem
#include <iostream>   // cout
#include <lodepng.h>
#include <ranges>
#include <span>
#include <sstream> // stringstream
#include <glbinding/glbinding.h>
#include <glbinding/Version.h>
#include <glbinding-aux/ContextInfo.h>
#include <glbinding/gl33core/gl.h>
#include <glbinding/gl33ext/gl.h>
#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtc/type_ptr.hpp>
#include <imgui_impl_glfw.h>
#include <imgui_impl_opengl3.h>
#define GLFW_INCLUDE_NONE
#include <GLFW/glfw3.h>
#include <saturnin/src/config.h>
#include <saturnin/src/locale.h> // tr
#include <saturnin/src/log.h>
#include <saturnin/src/utilities.h> // format
#include <saturnin/src/timer.h>     // Timer
#include <saturnin/src/video/gui.h>
#include <saturnin/src/video/opengl/opengl_render.h>
#include <saturnin/src/video/opengl/opengl_compute_render.h>
#include <saturnin/src/video/opengl/opengl_texturing.h>
#include <saturnin/src/video/opengl/opengl_utilities.h>
#include <saturnin/src/video/opengl/opengl_texturing.h>
#include <saturnin/src/video/renderer.h> // rendererTypeName
#include <saturnin/src/video/texture.h>
#include <saturnin/src/video/vdp_common.h>
#include <saturnin/src/resource_holder.hpp>

using namespace gl33core;
using namespace gl33ext;

using namespace std::string_literals; // enables s-suffix for std::string literals

namespace saturnin::video {

namespace uti = saturnin::utilities;

using core::Log;
using core::Logger;
using core::tr;

namespace {
// Picks the rendering backend matching the configured renderer type.
auto createRenderBackend(core::Config* config, Opengl* opengl) -> std::unique_ptr<RenderInterface> {
    const std::string renderer = config->readValue(core::AccessKeys::cfg_rendering_renderer);
    if (!opengl->isModernRendererForced()
        && config->getRenderer(renderer) == RendererType::renderer_opengl_compute_shader) {
        core::Log::info(core::Logger::opengl, "Rendering backend : OpenGL compute (raster.comp).");
        return std::make_unique<OpenglComputeRender>(opengl);
    }
    if (opengl->isModernRendererForced()) {
        core::Log::warning(core::Logger::opengl, "OpenGL 4.3 unavailable: using OpenGL 3.3 renderer instead.");
        core::Log::info(core::Logger::opengl, "Rendering backend : OpenGL 3.3 (fallback).");
    } else {
        core::Log::info(core::Logger::opengl, "Rendering backend : {}.", renderer);
    }
    return std::make_unique<OpenglRender>(opengl);
}
} // namespace

Opengl::Opengl(core::Config* config) :
    config_(config),
    opengl_render_(std::make_unique<OpenglRender>(this)),
    opengl_texturing_(std::make_unique<OpenglTexturing>(this)) {};

Opengl::~Opengl() { shutdown(); }

auto Opengl::getMutex(const MutexType& type) -> std::mutex& { return mutexes_[uti::toUnderlying(type)]; }

void Opengl::initialize() {
    hostScreenResolution(ScreenResolution{video::minimum_window_width, video::minimum_window_height});

    glbinding::initialize(glfwGetProcAddress);

    // The configuration file is only loaded by now, so the backend is chosen here rather than in the constructor.
    opengl_render_ = createRenderBackend(config_, this);

    render()->initialize();
    texturing()->initialize();
    render()->postInitialize();
}

void Opengl::shutdown() {
    render()->shutdown();
    texturing()->shutdown();
}

auto Opengl::areFbosInitialized() const -> bool { return opengl_texturing_->getFboId(FboType::general) != 0; };

void Opengl::bindFbo(const u32 fbo_id) const { gl33core::glBindFramebuffer(GL_FRAMEBUFFER, fbo_id); }

void Opengl::unbindFbo() const { bindFbo(0); }

auto Opengl::getRenderedBufferTextureId(const GuiTextureType type) -> u32 {
    auto layer = u8{};

    switch (type) {
        using enum GuiTextureType;
        case render_buffer: {
            layer = texturing()->getFboTextureLayer(render()->currentRenderedBuffer());
            break;
        }
        case vdp1_debug_buffer: {
            layer = texturing()->getFboTextureLayer(FboTextureType::vdp1_debug_overlay);
            break;
        }
        case vdp2_debug_buffer: {
            layer = texturing()->getFboTextureLayer(FboTextureType::vdp2_debug_layer);
            break;
        }
        case layer_buffer: {
            Log::warning(Logger::opengl, "getRenderedBufferTextureId() called with a layer_buffer type !");
            break;
        }
    }

    auto texture_id = texturing()->generateTextureFromTextureArrayLayer(type, layer);
    return texture_id;
}

auto Opengl::isSaturnResolutionSet() const -> bool {
    return (screen_resolutions_.saturn.width == 0 || screen_resolutions_.saturn.height == 0) ? false : true;
}

auto runOpengl(core::EmulatorContext& state) -> s32 {
    const std::string renderer = state.config()->readValue(core::AccessKeys::cfg_rendering_renderer);
    auto is_compute_shader
        = state.config()->getRenderer(renderer) == RendererType::renderer_opengl_compute_shader;

    // Setup window
    glfwSetErrorCallback(errorCallback);
    if (glfwInit() == GLFW_FALSE) { return EXIT_FAILURE; }

    // Decide GL+GLSL versions
#if __APPLE__
    // GL 3.2 + GLSL 150
    const char* glsl_version = "#version 150";
    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, is_compute_shader ? 4 : 3);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, is_compute_shader ? 3 : 2);
    glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE); // 3.2+ only
    glfwWindowHint(GLFW_OPENGL_FORWARD_COMPAT, GL_TRUE);           // Required on Mac
    if (is_compute_shader) { glsl_version = "#version 430"; }
#else
    // GL 3.3 + GLSL 130
    const char* glsl_version = "#version 130";
    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, is_compute_shader ? 4 : 3);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 3);
    glfwWindowHint(GLFW_OPENGL_PROFILE,
                   GLFW_OPENGL_CORE_PROFILE); // 3.2+ only
    // Change call to glfwWindowHint(GLFW_OPENGL_FORWARD_COMPAT, GL_TRUE); for 3.0+ only
    glfwWindowHint(GLFW_OPENGL_DEBUG_CONTEXT, true);
    if (is_compute_shader) { glsl_version = "#version 430"; }
#endif
    // Dev hook: force an impossible context version so the fallback path can be tested on any GPU.
    if (is_compute_shader && std::getenv("SATURNIN_FORCE_NO_GL43") != nullptr) {
        glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 9);
        glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 9);
    }
    const auto requested_renderer = is_compute_shader ? RendererType::renderer_opengl_compute_shader
                                                      : RendererType::renderer_opengl_modern;
    const std::string window_title = util::format(core::tr("Saturnin {0} - {1} rendering"),
                                                  core::saturnin_version, rendererTypeName(requested_renderer));

    auto window = createMainWindow(minimum_window_width, minimum_window_height, window_title);
    if (window == nullptr && is_compute_shader) {
        // Some GPUs/drivers have no 4.3 context. Retry with 3.3 and switch the backend accordingly.
        core::Log::warning(core::Logger::opengl,
                           "Could not create an OpenGL 4.3 context; falling back to the OpenGL 3.3 renderer.");
        state.opengl()->forceModernRenderer();
        is_compute_shader = false;
        glsl_version       = "#version 130";
#if __APPLE__
        glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 3);
        glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 2);
#else
        glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 3);
        glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 3);
#endif
        window = createMainWindow(minimum_window_width, minimum_window_height, window_title);
    }
    if (window == nullptr) { return EXIT_FAILURE; }
    state.openglWindow(window);

    // Updates the title if the compute shader request fell back to the modern OpenGL renderer.
    if (state.opengl()->isModernRendererForced()) {
        const std::string fallback_title
            = util::format(core::tr("Saturnin {0} - {1} rendering"), core::saturnin_version,
                           rendererTypeName(RendererType::renderer_opengl_modern));
        glfwSetWindowTitle(window, fallback_title.c_str());
    }

    glfwSetWindowCloseCallback(window, windowCloseCallback);
    glfwSetWindowSizeCallback(window, windowSizeCallback);

    glfwSetWindowUserPointer(window, static_cast<void*>(&state));

    glfwSetInputMode(window, GLFW_STICKY_KEYS, GLFW_TRUE);

    glfwMakeContextCurrent(window);
    glbinding::initialize(glfwGetProcAddress);
    glfwSwapInterval(1); // Enable vsync
    const auto ico_16 = rh::embed("saturnin-ico-16.png");
    const auto ico_32 = rh::embed("saturnin-ico-32.png");
    const auto ico_48 = rh::embed("saturnin-ico-48.png");
    auto       icons  = std::array<GLFWimage, 3>{
        {loadPngImage(ico_16.data(), ico_16.size()),
         loadPngImage(ico_32.data(), ico_32.size()),
         loadPngImage(ico_48.data(), ico_48.size())}
    };
    glfwSetWindowIcon(window, 3, icons.data());

    int flags;
    glGetIntegerv(GL_CONTEXT_FLAGS, &flags);
    if (uti::toEnum<ContextFlagMask>(flags) == ContextFlagMask::GL_CONTEXT_FLAG_DEBUG_BIT) {
        glEnable(GL_DEBUG_OUTPUT);
        glEnable(GL_DEBUG_OUTPUT_SYNCHRONOUS);
        glDebugMessageCallback(glDebugOutput, nullptr);
        glDebugMessageControl(GL_DONT_CARE, GL_DONT_CARE, GL_DONT_CARE, 0, nullptr, GL_TRUE);
    }

    // Setup Dear ImGui binding
    IMGUI_CHECKVERSION();
    ImGui::CreateContext();

    ImGuiIO& io = ImGui::GetIO();
    (void)io;
    io.ConfigFlags |= ImGuiConfigFlags_ViewportsEnable; // Enable Viewports

    // Setup style
    ImGui::StyleColorsDark();

    ImGui_ImplGlfw_InitForOpenGL(window, true);
    ImGui_ImplOpenGL3_Init(glsl_version);

    // Load Fonts
    // (there is a default font, this is only if you want to change it. see extra_fonts/README.txt for more details)
    // ImGuiIO& io = ImGui::GetIO();
    // io.Fonts->AddFontDefault();
    // io.Fonts->AddFontFromFileTTF("../../extra_fonts/Cousine-Regular.ttf", 15.0f);
    // io.Fonts->AddFontFromFileTTF("../../extra_fonts/DroidSans.ttf", 16.0f);
    // io.Fonts->AddFontFromFileTTF("../../extra_fonts/Roboto-Medium.ttf", 16.0f);
    // io.Fonts->AddFontFromFileTTF("../../extra_fonts/ProggyTiny.ttf", 10.0f);
    // io.Fonts->AddFontFromFileTTF("c:\\Windows\\Fonts\\ArialUni.ttf", 18.0f, NULL, io.Fonts->GetGlyphRangesJapanese());

    // Adding glyphs that will be used as images in text
    ImFontConfig   configDefault;
    constexpr auto font_size           = 13.0f;
    configDefault.SizePixels           = font_size;
    configDefault.FontDataOwnedByAtlas = false;
    io.Fonts->AddFontDefault(&configDefault);
    static const std::array<ImWchar, 3> icons_ranges = {0xe900, 0xe908, 0}; // Will not be copied by AddFont* so keep in scope.
    ImFontConfig                        config;
    config.MergeMode        = true;
    auto       data         = rh::embed("saturnin-icons.ttf");
    const auto glyph_offset = ImVec2(0, 2);
    config.GlyphOffset      = glyph_offset;

    config.SizePixels           = font_size;
    config.FontDataOwnedByAtlas = false;

    io.Fonts->AddFontFromMemoryTTF((void*)data.data(), static_cast<u32>(data.size()), font_size, &config, icons_ranges.data());
    if (!io.Fonts->Build()) {
        Log::error(Logger::opengl, "ImFontAtlas build failed.");
    }
    io.ConfigFlags |= ImGuiConfigFlags_NavEnableKeyboard;

    if (ImGui::GetCurrentContext() != nullptr) {
        ImGui::GetStyle().ScaleAllSizes(1.0f);
    }

    const auto clear_color = ImVec4{0.0f, 0.0f, 0.0f, 1.00f};

    updateMainWindowSizeAndRatio(window, minimum_window_width, minimum_window_height);

    state.opengl()->initialize();

    Log::info(Logger::opengl, "Card : {}", reinterpret_cast<const char*>(glGetString(GL_RENDERER)));

    if (state.memory()->selectedBinaryFile().full_path.size() > 0) {
        state.startEmulation();
        if (!state.memory()->selectedBinaryFile().is_auto_started) { state.debugStatus(core::DebugStatus::paused); }
    } else if (std::getenv("SATURNIN_COMPUTE_LIVE_PARITY") != nullptr) {
        // Dev hook: boot the BIOS with no disc so real VDP output reaches the parity check.
        state.startEmulation();
    }

    // Main loop
    static const auto frame_timing = std::getenv("SATURNIN_FRAME_TIMING") != nullptr;
    static auto       loop_index   = u32{0};
    while (glfwWindowShouldClose(window) == GLFW_FALSE) {
        const auto loop_start = std::chrono::steady_clock::now();
        // Poll and handle events (inputs, window resize, etc.)
        // You can read the io.WantCaptureMouse, io.WantCaptureKeyboard flags to tell if dear imgui wants to use your inputs.
        // - When io.WantCaptureMouse is true, do not dispatch mouse input data to your main application.
        // - When io.WantCaptureKeyboard is true, do not dispatch keyboard input data to your main application.
        // Generally you may always pass all inputs to dear imgui, and hide them from your application based on those two
        // flags.
        glfwPollEvents();

        // Start the ImGui frame
        ImGui_ImplOpenGL3_NewFrame();
        ImGui_ImplGlfw_NewFrame();
        ImGui::NewFrame();

        // Rendering
        auto display_w = s32{};
        auto display_h = s32{};
        glfwMakeContextCurrent(window);
        glfwGetFramebufferSize(window, &display_w, &display_h);

        glClearColor(clear_color.x, clear_color.y, clear_color.z, clear_color.w);
        glClear(GL_COLOR_BUFFER_BIT);

        gui::buildGui(state);
        const auto gui_ms
            = std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - loop_start).count();
        if (state.renderingStatus() != core::RenderingStatus::running) { glfwSetWindowShouldClose(window, GLFW_TRUE); }

        ImGui::Render();
        ImGui_ImplOpenGL3_RenderDrawData(ImGui::GetDrawData());

        // Update and Render additional Platform Windows
        if ((io.ConfigFlags & ImGuiConfigFlags_ViewportsEnable) > 0) {
            ImGui::UpdatePlatformWindows();
            ImGui::RenderPlatformWindowsDefault();
        }

        glfwSwapBuffers(window);

        ++loop_index;
        if (frame_timing && (loop_index % 60u == 1u)) {
            const auto total_ms
                = std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - loop_start).count();
            core::Log::info(core::Logger::opengl, "Frame loop gui_ms={:.2f} total_ms={:.2f}", gui_ms, total_ms);
        }
    }

    // Cleanup
    ImGui_ImplOpenGL3_Shutdown();
    ImGui_ImplGlfw_Shutdown();
    ImGui::DestroyContext();

    glfwDestroyWindow(window);
    glfwTerminate();

    return EXIT_SUCCESS;
}

namespace {
// Per draw-type parameters for generateVertexIndicesAndDrawRanges. A switch replaces the previous four
// std::map lookups per part (this runs once per part per frame).
struct DrawTypeParams {
    std::span<const u32> indices;
    u32                  vertex_increment;
    bool                 is_textured;
    gl::GLenum           primitive;
    bool                 drawable;
};

const auto polygon_indices  = std::array<u32, 6>{0, 1, 2, 0, 2, 3};
const auto polyline_indices = std::array<u32, 4>{0, 1, 2, 3};
const auto line_indices     = std::array<u32, 2>{0, 1};

auto drawTypeParams(const DrawType type) -> DrawTypeParams {
    using enum DrawType;
    switch (type) {
        case textured_polygon:     return {polygon_indices, 4, true,  gl::GL_TRIANGLES, true};
        case non_textured_polygon: return {polygon_indices, 4, false, gl::GL_TRIANGLES, true};
        case polyline:             return {polyline_indices, 4, false, gl::GL_LINE_LOOP, true};
        case line:                 return {line_indices, 2, false, gl::GL_LINES, true};
        default:                   return {{}, 0, false, gl::GL_TRIANGLES, false};
    }
}
} // namespace

auto generateVertexIndicesAndDrawRanges(const PartsList& parts) -> std::tuple<std::vector<u32>, std::vector<DrawRange>> {
    using enum DrawType;

    auto indices              = std::vector<u32>{};
    auto ranges               = std::vector<DrawRange>{};
    auto increment            = u32{};
    auto current_range        = DrawRange{.vertex_array_start  = 0,
                                          .vertex_array_end    = 0,
                                          .indices_nb          = 0,
                                          .indices_array_start = 0,
                                          .is_textured         = false,
                                          .draw_type           = DrawType::undefined,
                                          .primitive           = gl::GL_TRIANGLES};
    auto previous_vertexes_nb = u32{};

    if (!parts.empty()) {
        current_range.draw_type = parts.at(0).draw_type;

        indices.reserve(parts.size() * polygon_indices.size()); // Size will be a bit bigger than needed, but that's not important.
        for (const auto& p : parts) {
            const auto params = drawTypeParams(p.draw_type);
            if (!params.drawable) { continue; } // Non drawable parts are skipped

            if (current_range.draw_type != p.draw_type && current_range.indices_nb > 0) {
                --current_range.vertex_array_end;
                current_range.indices_array_start += previous_vertexes_nb;
                ranges.push_back(current_range);

                previous_vertexes_nb             = current_range.indices_nb;
                current_range.vertex_array_start = current_range.vertex_array_end + 1;
                current_range.vertex_array_end   = current_range.vertex_array_start;
                current_range.indices_nb         = 0;
                current_range.is_textured        = params.is_textured;
                current_range.draw_type          = p.draw_type;
                current_range.primitive          = params.primitive;
            } else {
                current_range.is_textured = params.is_textured;
            }

            for (const auto i : params.indices) { indices.push_back(i + increment); }

            increment += params.vertex_increment;

            current_range.vertex_array_end += params.vertex_increment;
            current_range.indices_nb += static_cast<u32>(params.indices.size());
        }

        // The last range is added if needed
        const auto last_params = drawTypeParams(current_range.draw_type);
        if (last_params.drawable) {
            --current_range.vertex_array_end;
            current_range.indices_array_start += previous_vertexes_nb;
            current_range.is_textured = last_params.is_textured;
            current_range.primitive   = last_params.primitive;

            ranges.push_back(current_range);
        }
    }

    return {indices, ranges};
}
}; // namespace saturnin::video
