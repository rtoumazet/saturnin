//
// renderer.cpp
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

#include <saturnin/src/pch.h>
#include <saturnin/src/video/renderer.h>
#include <saturnin/src/locale.h> // tr

namespace saturnin::video {

auto rendererTypeName(const RendererType type) -> std::string {
    switch (type) {
        using enum RendererType;
        case renderer_opengl_modern:         return core::tr("Modern OpenGL");
        case renderer_opengl_compute_shader: return core::tr("OpenGL compute shader");
        case renderer_vulkan:                return core::tr("Vulkan");
        default:                             return {};
    }
}

} // namespace saturnin::video
