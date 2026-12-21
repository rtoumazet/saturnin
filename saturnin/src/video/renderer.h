//
// renderer.h
// Saturnin
//
// Copyright (c) 2025 Renaud Toumazet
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

#pragma once

#include <string>

namespace saturnin::video {
enum class RendererType { renderer_opengl_modern, renderer_opengl_compute_shader, renderer_vulkan };

// Returns the translatable display name of a renderer type.
[[nodiscard]] auto rendererTypeName(RendererType type) -> std::string;

class Renderer {
  public:
    Renderer()                           = default;
    ~Renderer()                          = default;
    Renderer(const Renderer&)            = delete;
    Renderer(Renderer&&)                 = delete;
    Renderer& operator=(const Renderer&) = delete;
    Renderer& operator=(Renderer&&)      = delete;

  private:
};
} // namespace saturnin::video
