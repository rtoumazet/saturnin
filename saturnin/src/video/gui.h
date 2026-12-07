//
// gui.h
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

// Declares everything related to GUI display.

#pragma once

#include <vector>
#include <saturnin/src/emulator_context.h> // EmulatorContext
#include <saturnin/src/emulator_defs.h>    // s32, u32, Coord
#include <saturnin/src/smpc.h>

namespace saturnin::gui {

constexpr auto icon_debug      = "\xEE\xA4\x80 ";
constexpr auto icon_config     = "\xEE\xA4\x81 ";
constexpr auto icon_step_into  = "\xEE\xA4\x82 ";
constexpr auto icon_step_out   = "\xEE\xA4\x83 ";
constexpr auto icon_step_over  = "\xEE\xA4\x84 ";
constexpr auto icon_play       = "\xEE\xA4\x85 ";
constexpr auto icon_pause      = "\xEE\xA4\x86 ";
constexpr auto icon_stop       = "\xEE\xA4\x87 ";
constexpr auto icon_next_frame = "\xEE\xA4\x88 ";

struct GuiConfiguration {
    bool show_file_load_binary    = false;
    bool show_debug_memory_editor = false;
    bool show_debug_memory_dump   = false;
    bool show_debug_sh2           = false;
    bool show_debug_smpc          = false;
    bool show_debug_vdp1          = false;
    bool show_debug_vdp2          = false;
    bool show_debug_textures      = false;
    bool show_demo                = false;
    bool show_log                 = true;
    bool show_benchmarks          = false;
};

// Displays the imgui demo window.
void showImguiDemoWindow(bool show_window);

// Displays the core window.
void showCoreWindow(GuiConfiguration& conf, core::EmulatorContext& state);

// Shows the main menu in the main window
void showMainMenu(GuiConfiguration& conf, core::EmulatorContext& state);

// Format ST-V player controls
void formatStvPlayerControls(const u8                                second_column_offset,
                             const std::vector<core::PeripheralKey>& keys,
                             core::StvPlayerControls&                controls,
                             const u8                                player_number);

// Displays the rendering window.
void showRenderingWindow(core::EmulatorContext& state);

// Displays the log window.
void showLogWindow(const core::EmulatorContext& state, bool* opened);

// Displays the debug window for both SH2.
void showDebugSh2Window(core::EmulatorContext& state, bool* opened);

// Displays the memory editor window from the debug menu.
void showDebugMemoryEditorWindow(core::EmulatorContext& state, bool* opened);

// Displays the memory dump window from the debug menu.
void showDebugMemoryDumpWindow(core::EmulatorContext& state, bool* opened);

// Displays the VDP1 window from the debug menu.
void showDebugVdp1Window(core::EmulatorContext& state, bool* opened);

// Displays the VDP2 window from the debug menu.
void showDebugVdp2Window(core::EmulatorContext& state, bool* opened);

// Displays the SMPC window from the debug menu.
void showDebugSmpcWindow(core::EmulatorContext& state, bool* opened);

// Displays the textures window from the debug menu.
void showDebugTexturesWindow(core::EmulatorContext& state, bool* opened);

// Displays load binary window from the file menu.
void showFileLoadBinaryWindow(GuiConfiguration& conf, core::EmulatorContext& state, bool* opened);

// Shows the benchmark window
void showBenchmarkWindow(const core::EmulatorContext& state, bool* opened);

// Builds a graphical user interface.
void buildGui(core::EmulatorContext& state);

// Adds the rendered texture to the draw list.
void addTextureToDrawList(s32 texture, u32 width, u32 height, u8 alpha);

// Returns mouse coordinates in the ImGui window
auto getMouseCoordinates(core::EmulatorContext& state) -> Coord;

} // namespace saturnin::gui
