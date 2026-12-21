//
// memory.h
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

// Declares the memory class and the memory handlers.

#pragma once

#include <array>     // array
#include <atomic>    // atomic
#include <map>       // map
#include <optional>  // optional
#include <string>    // string
#include <tuple>     //tuple
#include <vector>    // vector
#include <Windows.h> // VK constants
#define GLFW_INCLUDE_NONE
#include <saturnin/src/emulator_context.h>
#include <saturnin/src/emulator_modules.h> // EmulatorModules
#include <saturnin/src/cdrom/cdrom.h>
#include <saturnin/src/video/vdp1.h>
#include <saturnin/src/emulator_defs.h>
#include <saturnin/src/emulator_enums.h>
#include <saturnin/src/log.h> // Log, Logger
#include <saturnin/src/memory_constants.h>
#include <saturnin/src/scu.h>
#include <saturnin/src/sound/scsp.h>
#include <saturnin/src/smpc.h>
#include <saturnin/src/utilities.h> // toUnderlying

namespace util = saturnin::utilities;

namespace saturnin::core {

using AreaMask = std::optional<std::tuple<u8*, u32>>; // pointer to area data, data mask

static auto stv_protection_offset = u32{};

// Values of the ST-V IO port for players.
enum class StvIOPort {
    button_1 = 0x01,
    button_2 = 0x02,
    button_3 = 0x04,
    button_4 = 0x08,
    down     = 0x10,
    up       = 0x20,
    right    = 0x40,
    left     = 0x80,

    coin_switch_player1 = 0x01,
    coin_switch_player2 = 0x02,
    test_switch         = 0x04,
    service_switch      = 0x08,
    start_player1       = 0x10,
    start_player2       = 0x20,

    port_d = 0x3
};

// ROM type.
enum class RomType {
    program, // Program ROM.
    graphic, // Graphic ROM.
    bios     // Bios.
};

// Way ROM data is loaded.
enum class RomLoad {
    not_interleaved, // Data loaded sequentially.
    odd_interleaved, // Data loaded on odd bytes.
    even_interleaved // Data loaded on even bytes.
};

enum class MemoryMapArea {
    rom,                 // ROM
    smpc,                // SMPC
    backup_ram,          // Backup RAM
    workram_low,         // Workram low
    stv_io,              // ST-V IO ports
    cart,                // Cartridge
    cd_block,            // Cd block
    scsp,                // SCSP
    vdp1_ram,            // VDP1 RAM
    vdp1_framebuffer,    // VDP1 framebuffer
    vdp1_registers,      // VDP1 registers
    vdp2_video_ram,      // VDP2 video RAM
    vdp2_color_ram,      // VDP2 color RAM
    vdp2_registers,      // VDP2 registers
    scu,                 // SCU
    workram_high,        // Workram high
    master_frt,          // Master FRT
    slave_frt,           // Slave FRT
    sh2_registers,       // SH2 registers
    sh2_cache_addresses, // SH2 cache addresses
    sh2_cache_data       // SH2 cache data
};

constexpr auto dummy_area         = AddressRange{0x00000000, 0xFFFFFFFF};
constexpr auto rom_area           = AddressRange{0x00000000, 0x000FFFFF};
constexpr auto smpc_area          = AddressRange{0x00100000, 0x0017FFFF};
constexpr auto backup_ram_area    = AddressRange{0x00180000, 0x001FFFFF};
constexpr auto workram_low_area   = AddressRange{0x00200000, 0x002FFFFF};
constexpr auto stv_io_area        = AddressRange{0x00400000, 0x004FFFFF};
constexpr auto cart_area          = AddressRange{0x02000000, 0x04FFFFFF};
constexpr auto cd_block_area      = AddressRange{0x05800000, 0x058FFFFF};
constexpr auto scsp_area          = AddressRange{0x05A00000, 0x05BFFFFF};
constexpr auto vdp1_ram_area      = AddressRange{0x05C00000, 0x05C7FFFF};
constexpr auto vdp1_fb_area       = AddressRange{0x05C80000, 0x05CBFFFF};
constexpr auto vdp1_regs_area     = AddressRange{0x05D00000, 0x05D7FFFF};
constexpr auto vdp2_vram_area     = AddressRange{0x05E00000, 0x05EFFFFF};
constexpr auto vdp2_cram_area     = AddressRange{0x05F00000, 0x05F7FFFF};
constexpr auto vdp2_regs_area     = AddressRange{0x05F80000, 0x05FBFFFF};
constexpr auto scu_area           = AddressRange{0x05FE0000, 0x05FEFFFF};
constexpr auto workram_high_area  = AddressRange{0x06000000, 0x07FFFFFF};
constexpr auto master_frt_area    = AddressRange{0x01800000, 0x01FFFFFF};
constexpr auto slave_frt_area     = AddressRange{0x01000000, 0x017FFFFF};
constexpr auto sh2_regs_area      = AddressRange{0xFFFFFE00, 0xFFFFFFFF};
constexpr auto cache_purge_area   = AddressRange{0x40000000, 0x4FFFFFFF};
constexpr auto cache_address_area = AddressRange{0x60000000, 0x6FFFFFFF};
// constexpr auto cache_data_1_address = AddressRange{0x80000000, 0x8FFFFFFF};
constexpr auto cache_data_area = AddressRange{0xC0000000, 0xCFFFFFFF};

// JAMMA i/o board port, in the sound board address space, holding the switch matrix status byte.
constexpr auto stv_jamma_io_address = u32{0x00600000};

// ST-V rom file description
struct StvRomFile {
    std::string rom_name;
    u32         load_address;
    u32         load_size;
    RomLoad     rom_load;
    u32         times_mirrored;
    RomType     rom_type;
};

// ST-V game configuration
struct StvGameConfiguration {
    std::string             game_name;
    std::string             zip_name;
    std::string             parent_set;
    std::string             version;
    std::string             release_date;
    std::string             region;
    std::vector<StvRomFile> files;
    bool                    rom_present = false; // true if the rom zip file exists in the roms directory
};

struct BinaryFileConfiguration {
    std::string full_path;
    u32         load_address;
    u32         start_address;
    bool        is_auto_started;
};

// namespace

// Encapsulates Saturn memory map and related methods.
class Memory {
  public:
    using MapArea = std::map<const MemoryMapArea, const std::string>; // MapArea alias definition.
    MapArea memory_map_; // Link between MemoryMapArea enumerators and string values.

    // Constructors / Destructors
    Memory() = delete;
    explicit Memory(EmulatorContext* ec) : modules_(ec) {};
    Memory(const Memory&)                      = delete;
    Memory(Memory&&)                           = delete;
    auto operator=(const Memory&) & -> Memory& = delete;
    auto operator=(Memory&&) & -> Memory&      = delete;
    ~Memory()                                  = default;

    // Memory handlers functions typedefs
    // std::function is not used here, as it implies a huge performance hit during execution
    template<typename R, typename... ARGS>
    using function = R (*)(ARGS...);
    template<typename T>
    using ReadType = function<T, const Memory&, const u32>;
    template<typename T>
    using WriteType = function<void, Memory&, const u32, const T>;
    template<class ReadType>
    using ReadHandlerType = std::array<ReadType, memory_handler_size>;
    template<class WriteType>
    using WriteHandlerType = std::array<WriteType, memory_handler_size>;
    template<typename T>
    using ReadHandler = ReadHandlerType<ReadType<T>>;
    template<typename T>
    using WriteHandler = WriteHandlerType<WriteType<T>>;

    // Saturn memory map definition.
    std::array<u8, workram_low_size>      workram_low_;      // low workram (1MB).
    std::array<u8, workram_high_size>     workram_high_;     // high workram (1MB).
    std::array<u8, rom_size>              rom_;              // ROM (512KB).
    std::array<u8, smpc_size>             smpc_;             // SMPC (128B).
    std::array<u8, backup_ram_size>       backup_ram_;       // Backup RAM (64KB).
    std::array<u8, scu_size>              scu_;              // SCU (208B)
    std::array<u8, vdp2_vram_size>        vdp2_vram_;        // VDP2 video RAM (512KB)
    std::array<u8, vdp2_cram_size>        vdp2_cram_;        // VDP2 color RAM (4KB).
    std::array<u8, vdp2_registers_size>   vdp2_registers_;   // VDP2 registers (512B).
    std::array<u8, vdp1_vram_size>        vdp1_vram_;        // VDP1 video RAM (512KB).
    std::array<u8, vdp1_framebuffer_size> vdp1_framebuffer_; // VDP1 framebuffer (256KB).
    std::array<u8, vdp1_registers_size>   vdp1_registers_;   // VDP1 registers (24B).
    std::array<u8, sound_ram_size>        sound_ram_;        // Sound RAM (1MB).
    std::array<u8, stv_io_size>           stv_io_;           // STV I/O (256B).
    std::array<u8, cart_size>             cart_;             // Cart (50MB).
    // std::array <u8, 0x400>     cache_addresses_;  // Cache addresses (1KB).
    // std::array <u8, 0x1000>    cache_data_;       // Cache data (4KB).
    HardwareMode HardwareMode_{HardwareMode::saturn}; // Current hardware mode

    bool was_vdp2_cram_accessed_{false}; // true when VDP2 color ram was accessed
    std::array<bool, vdp2_vram_size / vdp2_minimum_page_size>
        was_vdp2_page_accessed_; // True when a specific VDP2 page was accessed.
    std::array<bool, vdp2_vram_size / vdp2_minimum_bitmap_size>
        was_vdp2_bitmap_accessed_; // True when a specific VDP2 bitmap was accessed.

    // Dirty tracking for VDP1 VRAM writes: one bit per 8-byte block (VDP1 character addresses are
    // 8-byte aligned). Set by every write path (CPU, DMA, burst copy) and consumed by
    // Vdp1::populateRenderData to invalidate cached textures built from rewritten data.
    std::array<std::atomic<u64>, vdp1_vram_size / 8 / 64> vdp1_vram_dirty_blocks_{};
    // True when color RAM was written since the last VDP1 draw. VDP1 textures bake palette colors
    // at load time, so any CRAM write invalidates every cached VDP1 texture.
    std::atomic<bool> vdp1_cram_dirty_{false};

    sh2::Sh2Type sh2_in_operation_; // Which SH2 is in operation
    // bool interrupt_signal_is_sent_from_master_sh2_{ false }; // InterruptCapture signal sent to the slave SH2 (minit)
    // bool interrupt_signal_is_sent_from_slave_sh2_{ false }; // InterruptCapture signal sent to the master SH2 (sinit)

    // Accessors / Mutators
    void selectedStvGame(const StvGameConfiguration game) { selected_stv_game_ = game; };
    auto selectedStvGame() const -> StvGameConfiguration { return selected_stv_game_; };
    void selectedBinaryFile(const BinaryFileConfiguration& file) { selected_binary_file_ = file; }
    auto selectedBinaryFile() const -> BinaryFileConfiguration { return selected_binary_file_; }

    // Loads the specified Saturn binary file.
    auto loadBinaryFile(const BinaryFileConfiguration& file) -> bool;

    // Loads the BIOS into memory.
    void loadBios(saturnin::core::HardwareMode mode);

    // Loads a ST-V rom from a zip file in memory (cart area).
    auto loadRom(const std::string& zip_name,
                 const std::string& file_name,
                 u8*                destination,
                 u32                size,
                 RomLoad            RomLoad,
                 u8                 times_mirrored,
                 RomType            RomType) -> bool;

    // Loads a ST-V game into the cart area.
    auto loadStvGame(const StvGameConfiguration& game) -> bool;

    // Swaps data in the cart area if needed.
    void swapCartArea();

    [[nodiscard]] auto readStvProtection(u32 addr, u32 data) const -> u32;

    void writeStvProtection(u32 addr, u32 data);

    [[nodiscard]] auto isStvProtectionEnabled() const -> bool;

    // Saturn memory global read method.
    template<typename T>
    auto read(const u32 addr) -> T {
        auto& handler = std::get<ReadHandler<T>&>(std::tie(read_8_handler_, read_16_handler_, read_32_handler_));
        return handler[addr >> 16](*this, addr);
    }
    // Saturn memory global write method.
    template<typename T>
    void write(const u32 addr, const T data) {
        // if (addr == 0x6000248) DebugBreak();
        auto& handler = std::get<WriteHandler<T>&>(std::tie(write_8_handler_, write_16_handler_, write_32_handler_));
        handler[addr >> 16](*this, addr, data);
    }

    // Reads a chunk of data from a memory area.

    // auto read(const u32 start_addr, const u32 size) -> std::vector<u8>;
    auto read(const u32 start_addr, const u32 size) -> std::span<u8>;

    // Sends a FRT interrupt to the master SH2.
    void sendFrtInterruptToMaster() const;

    // Sends a FRT interrupt to the slave SH2.
    void sendFrtInterruptToSlave() const;

    // Initializes the Memory object.
    void initialize(saturnin::core::HardwareMode mode);

    // Gets data related to the memory memory map area.
    [[nodiscard]] auto getMemoryMapAreaData(MemoryMapArea area) -> std::tuple<u8*, size_t, u32> const;

    // Gets memory area data for the specified address.
    auto getAreaData(u32 addr) -> AreaMask;

    // Burst copy from one memory area to another.
    void burstCopy(const u32 source_address, const u32 destination_address, const u32 amount);

    // Marks a VDP1 VRAM range as written since the last VDP1 draw, so cached textures built from
    // this data can be invalidated. addr is a Saturn address (it is masked into VDP1 VRAM).
    void markVdp1VramDirty(u32 addr, u32 size);

    // Returns the VDP1 VRAM ranges written since the last call and clears the dirty state.
    auto consumeVdp1VramDirtyRanges() -> std::vector<Vdp1VramRange>;

    // template<typename T, typename U, size_t N>
    // static auto rawRead(const std::array<U, N>& arr, u32 addr) -> T {
    //     T return_value{arr[addr]};
    //     for (u8 i = 1; i < sizeof(T); ++i) {
    //         return_value <<= 8;
    //         return_value |= arr[addr + i];
    //     }
    //     return return_value;
    // }

    // template<typename T, typename U, size_t N>
    // static void rawWrite(std::array<U, N>& arr, const u32 addr, const T value) {
    //     constexpr u8 bits_by_byte{std::numeric_limits<u8>::digits};
    //     constexpr u8 offset{std::numeric_limits<T>::digits};
    //     for (u8 i = 0; i <= sizeof(T) - 1; ++i) {
    //         arr[addr + i] = (value >> (offset - (bits_by_byte * i + bits_by_byte))) & 0xFF;
    //     }
    // }
    EmulatorModules modules_;

  private:
    // Initializes all the memory handlers of the memory map.
    void initializeHandlers();

    // Initializes the memory map
    void initializeMemoryMap();

    // Alters ST-V bios data boot faster.
    void installStvBiosBypass();

    // Initializes the BIOS routines by directly copying them in memory.
    void installMinimumBiosRoutines();

    // Binds the read function to a memory range in the Saturn memory.
    template<typename T>
    void initializeHandler(AddressRange ar, ReadType<T> func) {
        ar.start >>= 16;
        ar.end >>= 16;

        auto t = std::tie(read_8_handler_, read_16_handler_, read_32_handler_);
        for (u32 current = ar.start; current <= ar.end; ++current) {
            auto& handler             = std::get<ReadHandler<T>&>(t);
            handler[current & 0xFFFF] = func;
        }
    }

    // Binds the write function to a memory range in the Saturn memory.
    template<typename T>
    void initializeHandler(AddressRange ar, WriteType<T> func) {
        ar.start >>= 16;
        ar.end >>= 16;

        auto t = std::tie(write_8_handler_, write_16_handler_, write_32_handler_);
        for (u32 current = ar.start; current <= ar.end; ++current) {
            auto& handler             = std::get<WriteHandler<T>&>(t);
            handler[current & 0xFFFF] = func;
        }
    }

    // Initializes a group of handlers.
    template<template<class> class OpType, class... T>
    auto initializeHandlers(const AddressRange& ar) {
        (initializeHandler<T>(ar, OpType<T>{}), ...);
    }

    // Memory handlers
    ReadHandler<u8>   read_8_handler_;
    ReadHandler<u16>  read_16_handler_;
    ReadHandler<u32>  read_32_handler_;
    WriteHandler<u8>  write_8_handler_;
    WriteHandler<u16> write_16_handler_;
    WriteHandler<u32> write_32_handler_;

    u32 stv_protection_offset_{};

    StvGameConfiguration selected_stv_game_{}; // Currently selected ST-V set.

    BinaryFileConfiguration selected_binary_file_{}; // Currently selected binary file.
};

// Mirrors data in memory. Data between 0 and size-1 will mirrored times_mirrored times.
void mirrorData(u8* data, u32 size, u8 times_mirrored, RomLoad RomLoad);

// Returns a vector with valid ST-V games configuration data from the ST-V directory.
// roms_path is used to check if each game's rom zip file exists.
auto listAvailableStvGames(const std::string& roms_path) -> std::vector<StvGameConfiguration>;

// Returns the default ST-V game configuration.
auto defaultStvGame() -> StvGameConfiguration;

// Returns the default binary file configuration.
auto defaultBinaryFile() -> BinaryFileConfiguration;

// Reads a value from an array. Usage : auto val = read<&lt;u32&gt;(memory, 0);
// Don't forget to use the related mask against the address value not to be off bounds ...
template<typename T, typename U, size_t N>
auto rawRead(const std::array<U, N>& arr, u32 addr) -> T {
    T return_value{arr[addr]};
    for (u8 i = 1; i < sizeof(T); ++i) {
        return_value <<= 8;
        return_value |= arr[addr + i];
    }
    return return_value;
}

// Writes a value to an array. Maps 8, 16 and 32 to u8, uint16_t and u32, respectively.
// Usage : write<u32>(memory, 0, 0x12345678);
// Don't forget to use the related mask against the address value not to be off bounds ...
template<typename T, typename U, size_t N>
void rawWrite(std::array<U, N>& arr, const u32 addr, const T value) {
    constexpr u8 bits_by_byte{std::numeric_limits<u8>::digits};
    constexpr u8 offset{std::numeric_limits<T>::digits};
    for (u8 i = 0; i <= sizeof(T) - 1; ++i) {
        arr[addr + i] = (value >> (offset - (bits_by_byte * i + bits_by_byte))) & 0xFF;
    }
}

// Handlers

// Write dummy handler. T is the type of data to write (u8, u16 or u32).
template<typename T>
struct writeDummy {
    operator Memory::WriteType<T>() const {
        return [](Memory& m, const u32 addr, const T data) {
            Log::warning(Logger::memory,
                         utilities::format(core::tr("Write ({}) to unmapped area {:#0x} : {:#x}"), sizeof(T), addr, data));
            // assert(false);
        };
    }
};

// Read dummy handler. T is the type of data to read (u8, u16 or u32).
template<typename T>
struct readDummy {
    operator Memory::ReadType<T>() const {
        return [](const Memory& m, const u32 addr) -> T {
            Log::warning(Logger::memory, utilities::format(core::tr("Read ({}) from unmapped area {:#0x}"), sizeof(T), addr));
            // assert(false);
            return T{};
        };
    }
};

// ROM read handler. T is the type of data to read (u8, u16 or u32).
template<typename T>
struct readRom {
    operator Memory::ReadType<T>() const {
        return [](const Memory& m, const u32 addr) -> T { return rawRead<T>(m.rom_, addr & rom_memory_mask); };
    }
};

// SMPC read handler. T is the type of data to read (u8, u16 or u32).
template<typename T>
struct readSmpc {
    operator Memory::ReadType<T>() const {
        return [](const Memory& m, const u32 addr) -> T {
            Log::warning(Logger::memory, core::tr("SMPC read ({}) access {:#0x}"), sizeof(T) * 8, addr);
            return rawRead<T>(m.smpc_, addr & smpc_memory_mask);
        };
    }
};

// Specialization for 8 bits data.
template<>
struct readSmpc<uint8_t> {
    operator Memory::ReadType<u8>() const {
        return [](const Memory& m, const u32 addr) -> u8 {
            // Log::warning(Logger::memory, core::tr("Read ({}) needs to be handled through SMPC {:#0x}"), 8, addr);
            // return 0;
            return m.modules_.smpc()->read(addr);
        };
    }
};

// SMPC write handler. T is the type of data to write (u8, u16 or u32).
template<typename T>
struct writeSmpc {
    operator Memory::WriteType<T>() const {
        return [](Memory& m, const u32 addr, const T data) {
            Log::warning(Logger::memory, core::tr("SMPC write ({}) access {:#0x} : {:#x}"), sizeof(T) * 8, addr, data);
            // rawWrite<T>(m.smpc_, addr & smpc_memory_mask, data);
        };
    }
};

// Specialization for 8 bits data.
template<>
struct writeSmpc<uint8_t> {
    operator Memory::WriteType<u8>() const {
        return [](Memory& m, const u32 addr, const u8 data) { m.modules_.smpc()->write(addr, data); };
    }
};

// Backup RAM read handler.
template<typename T>
struct readBackupRam {
    operator Memory::ReadType<T>() const {
        return [](const Memory& m, const u32 addr) -> T { return rawRead<T>(m.backup_ram_, addr & backup_ram_memory_mask); };
    }
};

// Backup RAM write handler.
template<typename T>
struct writeBackupRam {
    operator Memory::WriteType<T>() const {
        return [](Memory& m, const u32 addr, const T data) { rawWrite<T>(m.backup_ram_, addr & backup_ram_memory_mask, data); };
    }
};

// Low workram read handler.
template<typename T>
struct readWorkramLow {
    operator Memory::ReadType<T>() const {
        return [](const Memory& m, const u32 addr) -> T { return rawRead<T>(m.workram_low_, addr & workram_low_memory_mask); };
    }
};

// Low workram write handler.
template<typename T>
struct writeWorkramLow {
    operator Memory::WriteType<T>() const {
        return [](Memory& m, const u32 addr, const T data) { rawWrite<T>(m.workram_low_, addr & workram_low_memory_mask, data); };
    }
};

// Reads a byte of the Stv i/o board, the input ports being sampled from the input system.
inline auto readStvIoByte(const Memory& m, const u32 addr) -> u8 {
    auto data = u8{};
    switch (addr & 0xFFFFFF) {
        case stv_io_port_a: {
            const auto p1 = m.modules_.smpc()->getStvPeripheralMapping().player_1;
            if (isKeyPressed(p1.button_1, m.modules_.context()->openglWindow())) {
                data |= util::toUnderlying(StvIOPort::button_1);
            }
            if (isKeyPressed(p1.button_2, m.modules_.context()->openglWindow())) {
                data |= util::toUnderlying(StvIOPort::button_2);
            }
            if (isKeyPressed(p1.button_3, m.modules_.context()->openglWindow())) {
                data |= util::toUnderlying(StvIOPort::button_3);
            }
            if (isKeyPressed(p1.button_4, m.modules_.context()->openglWindow())) {
                data |= util::toUnderlying(StvIOPort::button_4);
            }
            if (isKeyPressed(p1.direction_down, m.modules_.context()->openglWindow())) {
                data |= util::toUnderlying(StvIOPort::down);
            }
            if (isKeyPressed(p1.direction_up, m.modules_.context()->openglWindow())) {
                data |= util::toUnderlying(StvIOPort::up);
            }
            if (isKeyPressed(p1.direction_right, m.modules_.context()->openglWindow())) {
                data |= util::toUnderlying(StvIOPort::right);
            }
            if (isKeyPressed(p1.direction_left, m.modules_.context()->openglWindow())) {
                data |= util::toUnderlying(StvIOPort::left);
            }
            break;
        }
        case stv_io_port_b: {
            const auto p2 = m.modules_.smpc()->getStvPeripheralMapping().player_2;
            if (isKeyPressed(p2.button_1, m.modules_.context()->openglWindow())) {
                data |= util::toUnderlying(StvIOPort::button_1);
            }
            if (isKeyPressed(p2.button_2, m.modules_.context()->openglWindow())) {
                data |= util::toUnderlying(StvIOPort::button_2);
            }
            if (isKeyPressed(p2.button_3, m.modules_.context()->openglWindow())) {
                data |= util::toUnderlying(StvIOPort::button_3);
            }
            if (isKeyPressed(p2.button_4, m.modules_.context()->openglWindow())) {
                data |= util::toUnderlying(StvIOPort::button_4);
            }
            if (isKeyPressed(p2.direction_down, m.modules_.context()->openglWindow())) {
                data |= util::toUnderlying(StvIOPort::down);
            }
            if (isKeyPressed(p2.direction_up, m.modules_.context()->openglWindow())) {
                data |= util::toUnderlying(StvIOPort::up);
            }
            if (isKeyPressed(p2.direction_right, m.modules_.context()->openglWindow())) {
                data |= util::toUnderlying(StvIOPort::right);
            }
            if (isKeyPressed(p2.direction_left, m.modules_.context()->openglWindow())) {
                data |= util::toUnderlying(StvIOPort::left);
            }
            break;
        }
        case stv_io_port_c: {
            // Coin chutes on bits 0 and 1, test and service switches on bits 2 and 3, start buttons
            // on bits 4 and 5.
            const auto board = m.modules_.smpc()->getStvPeripheralMapping().board_controls;
            if (isKeyPressed(board.p1_coin_switch, m.modules_.context()->openglWindow())) {
                data |= util::toUnderlying(StvIOPort::coin_switch_player1);
            }
            if (isKeyPressed(board.p2_coin_switch, m.modules_.context()->openglWindow())) {
                data |= util::toUnderlying(StvIOPort::coin_switch_player2);
            }
            if (isKeyPressed(board.test_switch, m.modules_.context()->openglWindow())) {
                data |= util::toUnderlying(StvIOPort::test_switch);
            }
            if (isKeyPressed(board.service_switch, m.modules_.context()->openglWindow())) {
                data |= util::toUnderlying(StvIOPort::service_switch);
            }
            if (isKeyPressed(board.p1_start, m.modules_.context()->openglWindow())) {
                data |= util::toUnderlying(StvIOPort::start_player1);
            }
            if (isKeyPressed(board.p2_start, m.modules_.context()->openglWindow())) {
                data |= util::toUnderlying(StvIOPort::start_player2);
            }
            break;
        }
        case stv_io_port_d: {
            // The system output port is an output port : it reads back the value written by the SH2,
            // it is not an active low input port.
            return rawRead<u8>(m.stv_io_, addr & stv_io_memory_mask);
        }
        default: data = rawRead<u8>(m.stv_io_, addr & stv_io_memory_mask);
    }

    return ~data;
}

// JAMMA coin byte of the i/o board, mirrored in the shared sound ram block : coin chutes on bits 0
// and 1. Active low.
//
// Only the coin chutes belong here : the bios polls this byte to account the credits, so putting
// the test and service switches in it would add a credit for each poll while they are held. Those
// two switches are read by the i/o board port c, which is the path the bios uses for the test menu.
inline auto readStvJammaByte(const Memory& m) -> u8 {
    const auto board = m.modules_.smpc()->getStvPeripheralMapping().board_controls;
    auto       data  = u8{};

    if (isKeyPressed(board.p1_coin_switch, m.modules_.context()->openglWindow())) {
        data |= util::toUnderlying(StvIOPort::coin_switch_player1);
    }
    if (isKeyPressed(board.p2_coin_switch, m.modules_.context()->openglWindow())) {
        data |= util::toUnderlying(StvIOPort::coin_switch_player2);
    }

    return static_cast<u8>(~data);
}

// Stv i/o read handler.
template<typename T>
struct readStvIo {
    operator Memory::ReadType<T>() const {
        // The i/o board is byte wide : wider accesses are composed from the byte accesses, in the
        // byte order of the SH2 (big endian).
        return [](const Memory& m, const u32 addr) -> T {
            auto value = T{};
            for (auto i = u32{}; i < sizeof(T); ++i) {
                value = static_cast<T>((value << 8) | static_cast<T>(readStvIoByte(m, addr + i)));
            }
            return value;
        };
    }
};

// Specialization for 8 bits data.
template<>
struct readStvIo<u8> {
    operator Memory::ReadType<u8>() const { return readStvIoByte; }
};

// Stv i/o write handler.
template<typename T>
struct writeStvIo {
    operator Memory::WriteType<T>() const {
        return [](Memory& m, const u32 addr, const T data) { rawWrite<T>(m.stv_io_, addr & stv_io_memory_mask, data); };
    }
};

// Calculates the relative cart address from a real address.
inline auto calculateRelativeCartAddress(const u32 addr) -> u32 {
    const auto temp = u32{(addr >> 1) & cart_absolute_address};
    return (addr & cart_memory_mask) | temp;
}

// Cart read handler.
template<typename T>
struct readCart {
    operator Memory::ReadType<T>() const {
        return [](const Memory& m, const u32 addr) -> T {
            const auto relative_addr = calculateRelativeCartAddress(addr);
            return rawRead<T>(m.cart_, relative_addr);
        };
    }
};

// Specialization for 32 bits data.
template<>
struct readCart<u32> {
    operator Memory::ReadType<u32>() const {
        return [](const Memory& m, const u32 addr) -> u32 {
            const auto relative_addr = calculateRelativeCartAddress(addr);
            auto       data          = u32{rawRead<u32>(m.cart_, relative_addr)};

            if ((addr & 0xFFFFFFF) == stv_protection_register_address) {
                if (m.HardwareMode_ == HardwareMode::stv) { data = m.readStvProtection(addr, data); }
            }
            return data;
        };
    }
};

// Cart write handler.
template<typename T>
struct writeCart {
    operator Memory::WriteType<T>() const {
        return [](Memory& m, const u32 addr, const T data) {
            u32 relative_addr = calculateRelativeCartAddress(addr);
            rawWrite<T>(m.cart_, relative_addr, data);
        };
    }
};

// Specialization for 8 bits data.
template<>
struct writeCart<u8> {
    operator Memory::WriteType<u8>() const {
        return [](Memory& m, const u32 addr, const u8 data) {
            if (m.HardwareMode_ == HardwareMode::stv) {
                if ((addr & 0xFFFFFFF) == stv_protection_enabled) {
                    if (data == 0x1) { // Is the protection enabled ?
                        m.writeStvProtection(addr, data);
                    }
                }
            }
        };
    }
};

// template<typename T>
// struct readCdBlock {
//    operator Memory::ReadType<T>() const {
//        return [](const Memory& m, const u32 addr) -> T { return m.modules_.cdrom()->readRegisters<T>(addr); };
//    }
//};

// CD block read handler. T is the type of data to read (u8, u16 or u32).
template<typename T>
struct readCdBlock {
    operator Memory::ReadType<T>() const;
};

// CD block write handler.

// template<typename T>
// struct writeCdBlock {
//     operator Memory::WriteType<T>() const {
//         return [](Memory& m, const u32 addr, const T data) { m.modules_.cdrom()->writeRegisters<T>(addr, data); };
//     }
// };

// CD block write handler.
template<typename T>
struct writeCdBlock {
    operator Memory::WriteType<T>() const;
};

// SCSP read handler.

// template<typename T>
// struct readScsp {
//     operator Memory::ReadType<T>() const {
//         return [](const Memory& m, const u32 addr) -> T { return m.modules_.scsp()->read<T>(addr); };
//     }
// };

// SCSP read handler.
template<typename T>
struct readScsp {
    operator Memory::ReadType<T>() const;
};

// SCSP write handler.

// template<typename T>
// struct writeScsp {
//     operator Memory::WriteType<T>() const {
//         return [](Memory& m, const u32 addr, const T data) { m.modules_.scsp()->write<T>(addr, data); };
//     }
// };
//  SCSP write handler.
template<typename T>
struct writeScsp {
    operator Memory::WriteType<T>() const;
};

// VDP1 RAM read handler.
template<typename T>
struct readVdp1Ram {
    operator Memory::ReadType<T>() const {
        return [](const Memory& m, const u32 addr) -> T { return rawRead<T>(m.vdp1_vram_, addr & vdp1_ram_memory_mask); };
    }
};

// VDP1 RAM write handler.
template<typename T>
struct writeVdp1Ram {
    operator Memory::WriteType<T>() const {
        return [](Memory& m, const u32 addr, const T data) {
            rawWrite<T>(m.vdp1_vram_, addr & vdp1_ram_memory_mask, data);
            // Track the write so cached textures built from this data are invalidated at the next
            // VDP1 draw (VDP1 character data is cached by source address in the texture storage).
            m.markVdp1VramDirty(addr, sizeof(T));
        };
    }
};

// VDP1 framebuffer read handler.
template<typename T>
struct readVdp1Framebuffer {
    operator Memory::ReadType<T>() const {
        return [](const Memory& m, const u32 addr) -> T {
            return rawRead<T>(m.vdp1_framebuffer_, addr & vdp1_framebuffer_memory_mask);
        };
    }
};

// VDP1 framebuffer write handler.
template<typename T>
struct writeVdp1Framebuffer {
    operator Memory::WriteType<T>() const {
        return [](Memory& m, const u32 addr, const T data) {
            rawWrite<T>(m.vdp1_framebuffer_, addr & vdp1_framebuffer_memory_mask, data);
        };
    }
};

// VDP1 registers read handler.

// template<typename T>
// struct readVdp1Registers {
//     operator Memory::ReadType<T>() const {
//         return [](const Memory& m, const u32 addr) -> T { return m.modules_.vdp1()->readRegisters<T>(addr); };
//     }
// };
template<typename T>
struct readVdp1Registers {
    operator Memory::ReadType<T>() const;
};

// VDP1 registers write handler.

// template<typename T>
// struct writeVdp1Registers {
//     operator Memory::WriteType<T>() const {
//         return [](Memory& m, const u32 addr, const T data) { m.modules_.vdp1()->writeRegisters<T>(addr, data); };
//     }
// };
template<typename T>
struct writeVdp1Registers {
    operator Memory::WriteType<T>() const;
};

// VDP2 VRAM read handler.
template<typename T>
struct readVdp2Vram {
    operator Memory::ReadType<T>() const {
        return [](const Memory& m, const u32 addr) -> T { return rawRead<T>(m.vdp2_vram_, addr & vdp2_vram_memory_mask); };
    }
};

// VDP2 VRAM write handler.
template<typename T>
struct writeVdp2Vram {
    operator Memory::WriteType<T>() const {
        return [](Memory& m, const u32 addr, const T data) {
            rawWrite<T>(m.vdp2_vram_, addr & vdp2_vram_memory_mask, data);
            m.was_vdp2_page_accessed_[addr & vdp2_vram_memory_mask >> vdp2_page_disp]     = true;
            m.was_vdp2_bitmap_accessed_[addr & vdp2_vram_memory_mask >> vdp2_bitmap_disp] = true;
        };
    }
};

// VDP2 CRAM read handler.
template<typename T>
struct readVdp2Cram {
    operator Memory::ReadType<T>() const {
        return [](const Memory& m, const u32 addr) -> T { return rawRead<T>(m.vdp2_cram_, addr & vdp2_cram_memory_mask); };
    }
};

// VDP2 CRAM write handler.
template<typename T>
struct writeVdp2Cram {
    operator Memory::WriteType<T>() const {
        return [](Memory& m, const u32 addr, const T data) {
            rawWrite<T>(m.vdp2_cram_, addr & vdp2_cram_memory_mask, data);
            m.was_vdp2_cram_accessed_ = true;
            // VDP1 textures bake palette colors at load time: any CRAM write invalidates them.
            m.vdp1_cram_dirty_ = true;
        };
    }
};

// VDP2 registers read handler.

// template<typename T>
// struct readVdp2Registers {
//     operator Memory::ReadType<T>() const {
//         return [](const Memory& m, const u32 addr) -> T { return m.modules_.vdp2()->readRegisters<T>(addr); };
//     }
// };
template<typename T>
struct readVdp2Registers {
    operator Memory::ReadType<T>() const;
};

// VDP2 registers read handler.

// template<typename T>
// struct writeVdp2Registers {
//     operator Memory::WriteType<T>() const {
//         return [](Memory& m, const u32 addr, const T data) {
//             m.modules_.vdp2()->writeRegisters(addr, data);
//             // :TODO: handle bitmap update
//         };
//     }
// };
template<typename T>
struct writeVdp2Registers {
    operator Memory::WriteType<T>() const;
};

// SCU read handler.
template<typename T>
struct readScu {
    operator Memory::ReadType<T>() const {
        return [](const Memory& m, const u32 addr) -> T { return rawRead<T>(m.scu_, addr & scu_memory_mask); };
    }
};

// Specialization for 32 bits data.
template<>
struct readScu<u32> {
    operator Memory::ReadType<u32>() const {
        return [](const Memory& m, const u32 addr) -> u32 { return m.modules_.scu()->read32(addr); };
    }
};

// SCU write handler.
template<typename T>
struct writeScu {
    operator Memory::WriteType<T>() const {
        return [](Memory& m, const u32 addr, const T data) { rawWrite<T>(m.scu_, addr & scu_memory_mask, data); };
    }
};

// Specialization for 32 bits data.
template<>
struct writeScu<u32> {
    operator Memory::WriteType<u32>() const {
        return [](Memory& m, const u32 addr, const u32 data) { return m.modules_.scu()->write32(addr, data); };
    }
};

// High workram read handler.
template<typename T>
struct readWorkramHigh {
    operator Memory::ReadType<T>() const {
        return [](const Memory& m, const u32 addr) -> T { return rawRead<T>(m.workram_high_, addr & workram_high_memory_mask); };
    }
};

// High workram write handler.
template<typename T>
struct writeWorkramHigh {
    operator Memory::WriteType<T>() const {
        return
            [](Memory& m, const u32 addr, const T data) { rawWrite<T>(m.workram_high_, addr & workram_high_memory_mask, data); };
    }
};

// Checks which SH2 is in operation. Returns true if master SH2 is in operation, false if slave SH2 is in operation.
auto isMasterSh2InOperation(const Memory& m) -> bool;

// SH2 registers read handler.

// template<typename T>
// struct readSh2Registers {
//     operator Memory::ReadType<T>() const {
//         return []<typename T>(const Memory& m, const u32 addr) -> T {
//             if (isMasterSh2InOperation(m)) { return m.modules_.masterSh2()->readRegisters<T>(addr); }
//             return m.modules_.slaveSh2()->readRegisters<T>(addr);
//         };
//     }
// };
template<typename T>
struct readSh2Registers {
    operator Memory::ReadType<T>() const;
};

// SH2 registers write handler.

// template<typename T>
// struct writeSh2Registers {
//     operator Memory::WriteType<T>() const {
//         return []<typename T>(Memory& m, const u32 addr, const T data) {
//             if (isMasterSh2InOperation(m)) { return m.modules_.masterSh2()->writeRegisters<T>(addr, data); }
//             return m.modules_.slaveSh2()->writeRegisters<T>(addr, data);
//         };
//     }
// };
template<typename T>
struct writeSh2Registers {
    operator Memory::WriteType<T>() const;
};

// Master SH2 FRT write handler.
template<typename T>
struct writeMasterSh2Frt {
    operator Memory::WriteType<T>() const {
        return [](Memory& m, const u32 addr, const T data) {
            // m.interrupt_signal_is_sent_from_master_sh2_ = true;
            Log::warning(Logger::memory, core::tr("{}bits write to the master SH2 FRT memory area !"), sizeof(T) * 8);
        };
    }
};

// Specialization for 16 bits data.
template<>
struct writeMasterSh2Frt<u16> {
    operator Memory::WriteType<u16>() const {
        return [](Memory& m, const u32 addr, const u16 data) { m.sendFrtInterruptToMaster(); };
    }
};

// Slave SH2 FRT write handler.
template<typename T>
struct writeSlaveSh2Frt {
    operator Memory::WriteType<T>() const {
        return [](Memory& m, const u32 addr, const T data) {
            // m.interrupt_signal_is_sent_from_slave_sh2_ = true;
            Log::warning(Logger::memory, core::tr("{}bits write to the slave SH2 FRT memory area !"), sizeof(T) * 8);
        };
    }
};

// Specialization for 16 bits data.
template<>
struct writeSlaveSh2Frt<u16> {
    operator Memory::WriteType<u16>() const {
        return [](Memory& m, const u32 addr, const u16 data) { m.sendFrtInterruptToSlave(); };
    }
};

// Write to the cache purge area.

// template<typename T>
// struct writeCachePurgeArea {
//     operator Memory::WriteType<T>() const {
//         return [](Memory& m, const u32 addr, const T data) {
//             if (isMasterSh2InOperation(m)) { return m.modules_.masterSh2()->writeCachePurgeArea<T>(addr, data); }
//             return m.modules_.slaveSh2()->writeCachePurgeArea<T>(addr, data);
//         };
//     }
// };
template<typename T>
struct writeCachePurgeArea {
    operator Memory::WriteType<T>() const;
};

// Cache adresses read handler.

// template<typename T>
// struct readCacheAddresses {
//     operator Memory::ReadType<T>() const {
//         return []<typename T>(const Memory& m, const u32 addr) -> T {
//             if (isMasterSh2InOperation(m)) { return m.modules_.masterSh2()->readCacheAddresses<T>(addr); }
//             return m.modules_.slaveSh2()->readCacheAddresses<T>(addr);
//         };
//     }
// };
template<typename T>
struct readCacheAddresses {
    operator Memory::ReadType<T>() const;
};

// Cache addresses write handler.

// template<typename T>
// struct writeCacheAddresses {
//     operator Memory::WriteType<T>() const {
//         return [](Memory& m, const u32 addr, const T data) {
//             if (isMasterSh2InOperation(m)) { return m.modules_.masterSh2()->writeCacheAddresses<T>(addr, data); }
//             return m.modules_.slaveSh2()->writeCacheAddresses<T>(addr, data);
//         };
//     }
// };
template<typename T>
struct writeCacheAddresses {
    operator Memory::WriteType<T>() const;
};

// Cache data read handler.

// template<typename T>
// struct readCacheData {
//     operator Memory::ReadType<T>() const {
//         return []<typename T>(const Memory& m, const u32 addr) -> T {
//             if (isMasterSh2InOperation(m)) { return m.modules_.masterSh2()->readCacheData<T>(addr); }
//             return m.modules_.slaveSh2()->readCacheData<T>(addr);
//         };
//     }
// };
template<typename T>
struct readCacheData {
    operator Memory::ReadType<T>() const;
};

// Cache data write handler.

// template<typename T>
// struct writeCacheData {
//     operator Memory::WriteType<T>() const {
//         return [](Memory& m, const u32 addr, const T data) {
//             if (isMasterSh2InOperation(m)) { return m.modules_.masterSh2()->writeCacheData<T>(addr, data); }
//             return m.modules_.slaveSh2()->writeCacheData<T>(addr, data);
//         };
//     }
// };
template<typename T>
struct writeCacheData {
    operator Memory::WriteType<T>() const;
};

// Returns the direct address of the address range.
inline auto getDirectAddress(AddressRange ar) -> AddressRange;

} // namespace saturnin::core
