//
// emulator_context.h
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

// Emulator context struct.
// Class used to handle the emulator state

#pragma once

#include <atomic> // atomic
#include <memory> // unique_ptr
#include <string> // string
#include <thread> // jthread
#include <saturnin/src/emulator_enums.h>
#include <saturnin/src/stv_definitions.h>

struct GLFWwindow;

namespace saturnin::sh2 {
class Sh2;
enum class Sh2Type;
} // namespace saturnin::sh2

namespace saturnin::sound {
class Scsp;
}

namespace saturnin::cdrom {
class Cdrom;
}

namespace saturnin::video {
class Vdp1;
class Vdp2;
class Opengl;
} // namespace saturnin::video

namespace saturnin::core {

// Forward declarations
class Config;
class Memory;
class Scu;
class Smpc;

static const std::string saturnin_version{"0.5.0"};

enum class DebugPosition {
    on_subroutine_call,
    on_subroutine_return,
    on_status_change,
    after_intruction_exec,
    before_intruction_exec
};

using DebugPositionName = std::map<const DebugPosition, const std::string>; // (Immutable) name of the debug position

const DebugPositionName debug_position_name = {
    {DebugPosition::on_subroutine_call,     "On subroutine call"     },
    {DebugPosition::on_subroutine_return,   "On subroutine return"   },
    {DebugPosition::on_status_change,       "On status change"       },
    {DebugPosition::after_intruction_exec,  "After instruction exec" },
    {DebugPosition::before_intruction_exec, "Before instruction exec"}
};

// Regroups everything related to the emulator state.
class EmulatorContext {
  public:
    // Constructors / Destructors
    EmulatorContext();
    EmulatorContext(const EmulatorContext&)                      = delete;
    EmulatorContext(EmulatorContext&&)                           = delete;
    auto operator=(const EmulatorContext&) & -> EmulatorContext& = delete;
    auto operator=(EmulatorContext&&) & -> EmulatorContext&      = delete;
    ~EmulatorContext();

    // Initializes the emulator
    auto initialize(int argc, char* argv[]) -> bool;

    // Resets this object
    void reset() const;

    // Starts the emulation.
    void startEmulation(bool soft_setup = false);

    // Stops the emulation.
    void stopEmulation();

    // Pauses the emulation.
    void pauseEmulation();

    // Soft reset (console reset button semantics): stops the emulation, resets
    // the chips but preserves RAM arrays, ROM/cart content, backup RAM and
    // EEPROM, then restarts with the soft setup path. Saturn mode only.
    void softReset();

    // Starts the emulator GUI.
    void startInterface();

    // Functions returning pointers to the various systems of the emulator
    auto config() -> Config*;
    auto memory() -> Memory*;
    auto masterSh2() -> sh2::Sh2*;
    auto slaveSh2() -> sh2::Sh2*;
    auto scu() -> Scu*;
    auto smpc() -> Smpc*;
    auto scsp() -> sound::Scsp*;
    auto cdrom() -> cdrom::Cdrom*;
    auto vdp1() -> video::Vdp1*;
    auto vdp2() -> video::Vdp2*;
    auto opengl() -> video::Opengl*;

    // Current hardware mode of the emulator.
    [[nodiscard]] auto hardwareMode() const -> HardwareMode { return hardware_mode_; };

    // Updates the hardware mode of the emulator.
    void hardwareMode(const HardwareMode hm) { hardware_mode_ = hm; };

    // Sets the emulation status of the emulator.
    void emulationStatus(const EmulationStatus status) { emulation_status_.store(status); };

    // Gets the current emulation status
    auto emulationStatus() const -> EmulationStatus { return emulation_status_.load(); };
    // Sets the rendering status of the emulator.
    void renderingStatus(const RenderingStatus status) { rendering_status_.store(status); };

    // Gets the current rendering status.
    [[nodiscard]] auto renderingStatus() const -> RenderingStatus { return rendering_status_.load(); };

    // Sets the debug status of the emulator.
    void debugStatus(const DebugStatus status);

    // Gets the current debug status.
    [[nodiscard]] auto debugStatus() const -> DebugStatus { return debug_status_.load(); };

    // Updates the debug status
    void updateDebugStatus(const DebugPosition pos, const sh2::Sh2Type type);

    // Sets the Opengl window pointer.
    void openglWindow(GLFWwindow* window);

    // Returns the Opengl window pointer.
    [[nodiscard]] auto openglWindow() const -> GLFWwindow*;

    void addToTrace(const u32 pc);
    void dumpTrace() const;

  private:
    // Sets up the various emulator modules (hard setup: memory is initialized).
    void emulationSetup();

    // Soft setup (reset button): chips are reset but memory content is preserved.
    void emulationSetupSoft();

    // Emulation main thread.
    void emulationMainThread(bool soft_setup);

    std::unique_ptr<Config>        config_;     // Configuration object
    std::unique_ptr<Memory>        memory_;     // Memory object
    std::unique_ptr<sh2::Sh2>      master_sh2_; // Master SH2 object
    std::unique_ptr<sh2::Sh2>      slave_sh2_;  // Slave SH2 object
    std::unique_ptr<Scu>           scu_;        // SCU object
    std::unique_ptr<Smpc>          smpc_;       // SMPC object
    std::unique_ptr<sound::Scsp>   scsp_;       // SCSP object
    std::unique_ptr<cdrom::Cdrom>  cdrom_;      // CDROM object
    std::unique_ptr<video::Vdp1>   vdp1_;       // Vdp1 object
    std::unique_ptr<video::Vdp2>   vdp2_;       // Vdp2 object
    std::unique_ptr<video::Opengl> opengl_;     // Opengl object

    HardwareMode                 hardware_mode_{HardwareMode::saturn};        // Hardware mode
    std::atomic<EmulationStatus> emulation_status_{EmulationStatus::stopped}; // Emulation status
    std::atomic<RenderingStatus> rendering_status_{RenderingStatus::running}; // Rendering status.
    std::atomic<DebugStatus>     debug_status_{DebugStatus::disabled};        // Debug status.

    // Command line variables
    std::string command_line_{};         // Command line content
    bool        binary_autoload_{false}; // True when the binary has to be automatically loaded.
    uint32_t    binary_address_{0};      // The PC will be set to this address after loading the binary.

    Rom_stv stv_rom_{Rom_stv::none}; // Current ST-V ROM loaded.

    std::jthread emulation_main_thread_; // The emulation main thread.

    GLFWwindow* opengl_window_; // The OpenGL window.

    std::vector<u32> trace_;
};

} // namespace saturnin::core
