//
// emulator_enums.h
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

// Emulator enumerations.
// Regroups enumerations related to the emulator context

#pragma once

namespace saturnin::core {

// Hardware mode used.
enum class HardwareMode {
    saturn = 0, // Saturn.
    stv    = 1  // ST-V.
};

// State of the emulation.
enum class EmulationStatus {
    running, // Emulator is running
    stopped, // Emulator is stopped
    reset    // Emulator is reset
};

// Rendering status. Needed to reset display when modifying rendering type in the options.
enum class RenderingStatus { running, reset, stopped };

// Debug status, used when debugging.
enum class DebugStatus { disabled, step_over, step_into, step_out, wait_end_of_routine, paused, next_frame };

} // namespace saturnin::core
