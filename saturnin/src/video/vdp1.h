//
// vdp1.h
// Saturnin
//
// Copyright (c) 2020 Renaud Toumazet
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

// Declares the Vdp1 class and related functions.

#pragma once

#include <array>                        // array
#include <saturnin/src/emulator_defs.h> // u8, u16, u32
#include <saturnin/src/emulator_modules.h>
#include <saturnin/src/locale.h>           // tr
#include <saturnin/src/log.h>              // Log
#include <saturnin/src/memory_constants.h> // vdp1_ram_size, vdp1_ram_memory_mask
#include <saturnin/src/video/vdp1_registers.h>
#include <saturnin/src/video/vdp1_part.h> // Vdp1Part

namespace saturnin::video {

// Forward declaration
class Vdp2;

using saturnin::core::EmulatorContext;
using saturnin::core::EmulatorModules;

constexpr auto vdp1_ram_start_address = u32{0x25c00000};
constexpr auto table_size             = u8{0x20};

// Masks an address into VDP1 VRAM. The VDP1 address counter wraps inside its own 512 KB VRAM,
// so command and character fetches never leave it, even when the command list is garbage.
// Room for a whole table entry is kept, so a 0x20-byte entry fetch can't read past the end.
constexpr auto vdp1VramCommandAddress(const u32 addr) -> u32 {
    constexpr auto max_entry_offset = core::vdp1_vram_size - u32{table_size};
    auto           offset           = (addr - vdp1_ram_start_address) & core::vdp1_ram_memory_mask;
    if (offset > max_entry_offset) { offset = max_entry_offset; }
    return vdp1_ram_start_address + offset;
}

class Vdp1 {
  public:
    // Constructors / Destructors
    Vdp1() = delete;
    explicit Vdp1(EmulatorContext* ec) : modules_(ec) {};
    Vdp1(const Vdp1&)                      = delete;
    Vdp1(Vdp1&&)                           = delete;
    auto operator=(const Vdp1&) & -> Vdp1& = delete;
    auto operator=(Vdp1&&) & -> Vdp1&      = delete;
    ~Vdp1()                                = default;

    // Initializes the VDP1
    void initialize();

    // Handles everything that needs to be done on VBlankIn.
    void onVblankIn();

    template<typename T>
    void writeRegisters(const u32 addr, [[maybe_unused]] const T data) {
        core::Log::warning(Logger::vdp1, core::tr("{}bits register write {:#0x}"), sizeof(T) * 8, addr);
    }

    // 16 bits specialization
    template<>
    void writeRegisters<u16>(const u32 addr, const u16 data) {
        write16(addr, data);
    }

    template<typename T>
    auto readRegisters(const u32 addr) -> T {
        core::Log::warning(Logger::vdp1, core::tr("{}bits register read {:#0x}"), sizeof(T) * 8, addr);
        return 0;
    }
    // 16 bits specialization
    template<>
    auto readRegisters<u16>(const u32 addr) -> u16 {
        return read16(addr);
    }

    // Pointer to the VDP2 module, will be used by VDP1 parts.
    auto vdp2() const -> const Vdp2*;

    // Gets color ram address offset for the sprites.
    auto getColorRamAddressOffset() const -> u16 { return color_ram_address_offset_; }

    // Gets TV mode selection register
    auto getTvModeSelectionRegister() const -> Vdp1Regs::TvmrType { return regs_.tvmr; }

    // Returns the current VDP1 draw list.
    auto vdp1Parts() const -> std::vector<Vdp1Part>;

    // Returns the current VDP1 draw list for given priority.
    auto vdp1Parts(const u8 priority) const -> std::vector<Vdp1Part>;

    // Iterates over every part of the current draw list without copying it.
    template <typename Fn>
    void forEachPart(Fn&& fn) const {
        for (const auto& part : vdp1_parts_) { fn(part); }
    }

    // Iterates over the parts of the current draw list matching the given priority.
    template <typename Fn>
    void forEachPart(const u8 priority, Fn&& fn) const {
        for (const auto& part : vdp1_parts_) {
            if (part.common_vdp_data_.priority == priority) { fn(part); }
        }
    }

    // Returns the draw list to be used in the debugger.
    auto getDebugDrawList() const -> std::vector<std::string>;

  private:
    // Vdp1 registers accessors
    void               write16(u32 addr, u16 data);
    [[nodiscard]] auto read16(u32 addr) const -> u16;

    // Initializes the OpenGL framebuffer textures.
    auto intializeFramebuffer() -> bool;

    // Populates data from the VDP1 memory before backend rendering.
    void populateRenderData();

    // Walks the command list from the start of VDP1 VRAM and returns true if an end command was
    // fetched. Rendering parts are only built when build_parts is true, so the list can be probed
    // for its terminator without doing any drawing work.
    auto walkCommandList(bool build_parts) -> bool;

    // Updates VDP1 resolution by reading internal registers.
    void updateResolution();

    EmulatorModules modules_;

    // VDP1 registers
    Vdp1Regs regs_{};

    std::array<u32, 2> framebuffer_{}; // Framebuffers texture id.

    std::vector<Vdp1Part> vdp1_parts_;               // Storage of vdp1 rendering parts .
    u16                   color_ram_address_offset_{}; // The color ram address offset.

    bool command_list_has_end_command_{true}; // Whether the last walked command list had an end command.

    ColorOffset color_offset_{}; // Current color offset configuration for the sprite layer.
};

} // namespace saturnin::video
