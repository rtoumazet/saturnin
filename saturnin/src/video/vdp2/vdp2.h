//
// vdp2.h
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

// Declares the Vdp2 class and related functions.

#pragma once

#include <array>                           // array
#include <chrono>                          // duration
#include <saturnin/src/emulator_defs.h>    // u8, u16, u32
#include <saturnin/src/emulator_context.h> // EmulatorContext
#include <saturnin/src/emulator_modules.h> // EmulatorModules
#include <saturnin/src/locale.h>           // tr
#include <saturnin/src/log.h>              // Log
#include <saturnin/src/memory.h>
#include <saturnin/src/thread_pool.h> // ThreadPool
#include <saturnin/src/utilities.h>   // toUnderlying
#include <saturnin/src/video/vdp_common.h>
#include <saturnin/src/video/vdp2/vdp2_part.h> // ScrollScreenPos
#include <saturnin/src/video/vdp2/vdp2_registers.h>

namespace saturnin::video {

using saturnin::core::EmulatorContext;
using saturnin::core::EmulatorModules;
using saturnin::core::Log;
using saturnin::core::Logger;
using saturnin::core::ThreadPool;

using seconds = std::chrono::duration<double>;
using milli   = std::chrono::duration<double, std::milli>;
using micro   = std::chrono::duration<double, std::micro>;

// using AddressToPlaneData = std::unordered_map<u32, std::vector<Vdp2PartPosition>>;
using AddressToPlaneData = std::unordered_map<u32, Vdp2PlaneData>;

constexpr auto vram_banks_number  = u8{4};
constexpr auto vram_bank_a0_index = u8{0};
constexpr auto vram_bank_a1_index = u8{1};
constexpr auto vram_bank_b0_index = u8{2};
constexpr auto vram_bank_b1_index = u8{3};
constexpr auto vram_timing_size   = u8{8};
using VramTiming                  = std::array<Vdp2Regs::VramAccessCommand, vram_timing_size>;

constexpr auto saturn_framebuffer_width  = u16{2048};
constexpr auto saturn_framebuffer_height = u16{2048};

constexpr auto horizontal_res_320 = u16{320};
constexpr auto horizontal_res_352 = u16{352};
constexpr auto horizontal_res_640 = u16{640};
constexpr auto horizontal_res_704 = u16{704};
constexpr auto vertical_res_224   = u16{224};
constexpr auto vertical_res_240   = u16{240};
constexpr auto vertical_res_256   = u16{256};
constexpr auto vertical_res_448   = u16{448};
constexpr auto vertical_res_480   = u16{480};
constexpr auto vertical_res_512   = u16{512};

// Saturn video resolution
//  Horizontal resolution : 320 or 352 dots (PAL or NTSC)
//  Vertical resolution :
//  - PAL
//     - Total of 313 lines
//     - 224, 240 or 256 active lines
//     - 89, 73 or 57 lines corresponding blanking lines
//  - NTSC :
//     - Total of 262 lines
//     - 224 or 240 active lines
//     - 39 or 23 corresponding blanking lines

// Tv standard used.
enum class TvStandard : s8 {
    unknown = -1, // Unknown.
    pal     = 0,  // PAL.
    ntsc    = 1   // NTSC.
};

using DisabledScrollScreen = std::unordered_map<ScrollScreen, bool>;

// Number of colors.
enum class ColorCount {
    palette_16,    // 16 colors
    palette_256,   // 256 colors
    palette_2048,  // 2048 colors
    rgb_32k,       // 32768 colors
    rgb_16m,       // 16770000 colors
    not_allowed,   // An enum constant representing the not allowed option
    not_set,       // An enum constant representing the not set option
    cannot_display // An enum constant representing the cannot display option

};

// Scroll screen format values.
enum class ScrollScreenFormat { cell, bitmap };

// Bitmap size values.
enum class BitmapSize { size_512_by_256, size_512_by_512, size_1024_by_256, size_1024_by_512, not_set };

// TV screen mode values.
enum class ScreenMode {
    not_set,
    normal_320_224,
    normal_320_240,
    normal_320_256,
    normal_320_448,
    normal_320_480,
    normal_320_512,
    normal_352_224,
    normal_352_240,
    normal_352_256,
    normal_352_448,
    normal_352_480,
    normal_352_512,
    hi_res_640_224,
    hi_res_640_240,
    hi_res_640_256,
    hi_res_640_448,
    hi_res_640_480,
    hi_res_640_512,
    hi_res_704_224,
    hi_res_704_240,
    hi_res_704_256,
    hi_res_704_448,
    hi_res_704_480,
    hi_res_704_512,
    exclusive_320_480,
    exclusive_352_480,
    exclusive_640_480,
    exclusive_704_480,
};

// Values that represent TV screen mode types

enum class ScreenModeType { not_set, normal, hi_res, exclusive };

// Values that represent normal scroll screen reduction.

enum class ReductionSetting { none, up_to_one_half, up_to_one_quarter };

// Number of VRAM access.

enum class VramAccessNumber : u8 { none = 0, one = 1, two = 2, four = 4, eight = 8 };

// Values that represent the different pattern name data configurations.

enum class PatternNameDataEnum {
    two_words,
    one_word_1_cell_16_colors_10_bits,
    one_word_1_cell_16_colors_12_bits,
    one_word_1_cell_over_16_colors_10_bits,
    one_word_1_cell_over_16_colors_12_bits,
    one_word_4_cells_16_colors_10_bits,
    one_word_4_cells_16_colors_12_bits,
    one_word_4_cells_over_16_colors_10_bits,
    one_word_4_cells_over_16_colors_12_bits
};

// The TV screen status.

struct TvScreenStatus {
    bool                            is_picture_displayed{false};
    Vdp2Regs::Tvmd::BorderColorMode border_color_mode{Vdp2Regs::Tvmd::BorderColorMode::displays_black};
    Vdp2Regs::Tvmd::InterlaceMode   interlace_mode{Vdp2Regs::Tvmd::InterlaceMode::non_interlace};
    ScreenMode                      screen_mode{ScreenMode::not_set};
    ScreenModeType                  screen_mode_type{ScreenModeType::not_set};
    u16                             horizontal_res{};
    u16                             vertical_res{};
};

// The RAM status.

struct RamStatus {
    using Vrsize = Vdp2Regs::Vrsize;
    using Ramctl = Vdp2Regs::Ramctl;
    Vrsize::VramSize                vram_size{Vrsize::VramSize::size_4_mbits};
    Ramctl::VramMode                vram_a_mode{Ramctl::VramMode::no_partition};
    Ramctl::VramMode                vram_b_mode{Ramctl::VramMode::no_partition};
    Ramctl::ColorRamMode            color_ram_mode{Ramctl::ColorRamMode::not_set};
    Ramctl::CoefficientTableStorage coefficient_table_storage{Ramctl::CoefficientTableStorage::stored_in_vram};
    Ramctl::RotationDataBankSelect  vram_a0_rotation_bank_select{Ramctl::RotationDataBankSelect::not_used};
    Ramctl::RotationDataBankSelect  vram_a1_rotation_bank_select{Ramctl::RotationDataBankSelect::not_used};
    Ramctl::RotationDataBankSelect  vram_b0_rotation_bank_select{Ramctl::RotationDataBankSelect::not_used};
    Ramctl::RotationDataBankSelect  vram_b1_rotation_bank_select{Ramctl::RotationDataBankSelect::not_used};
};

// Status of a scroll screen, base for NBG and RBG.
struct ScrollScreenStatus {
    ScrollScreen scroll_screen{};                    // The scroll screen value
    bool         is_display_enabled{};               // True when displayed.
    bool         is_transparency_code_valid{};       // True when transparency code is valid.
    bool         is_transparency_code_valid_dirty{}; // True when transparency code was changed.

    ScrollScreenFormat format{ScrollScreenFormat::cell};            // Cell or bitmap.
    ColorCount         character_color_number{ColorCount::not_set}; // Color number.
    u16                color_ram_address_offset{};                  // The color ram address offset.
    u8                 priority_number{};                           // The priority number.

    // Bitmap
    BitmapSize bitmap_size{BitmapSize::not_set};   // Size of the bitmap.
    u8         bitmap_palette_number{0};           // The bitmap palette number.
    u8         bitmap_special_priority{};          // Bitmap special priority bit
    u8         bitmap_special_color_calculation{}; // Bitmap special color calculation bit
    u32        bitmap_start_address{0};            // The bitmap start address.

    // Cell
    u8                        map_size{};                                     // Size of the map (2*2 for NBG / 4*4 for RBG)
    u8                        map_offset{};                                   // The map offset
    Vdp2Regs::Plsz::PlaneSize plane_size{Vdp2Regs::Plsz::PlaneSize::not_set}; // Size of the plane (1*1, 2*1 or 2*2 pages)
    u16                       page_size{};                                    // Size of the page / pattern name table
    u32                       cells_number{};                                 // Total number of cells
    Vdp2Regs::Pcnxx::PatternNameDataSize           pattern_name_data_size{};  // Size of the pattern name data (1 or 2 words)
    Vdp2Regs::Pcnxx::CharacterNumberSupplementMode character_number_supplement_mode{
        Vdp2Regs::Pcnxx::CharacterNumberSupplementMode::character_number_10_bits}; // 10 bits/12 bits
    u8                      special_priority{};                                    // Special priority bit
    u8                      special_color_calculation{};                           // Special color calculation bit
    u8                      supplementary_palette_number{};                        // Supplementary palette number bit
    u8                      supplementary_character_number{};                      // Supplementary character number bit
    Vdp2Regs::CharacterSize character_pattern_size{}; // Size of the character pattern (1*1 or 2*2 cells)
    u16                     cell_size{};              // Size of the cell (8*8 dots)

    // Positioning variables
    ScreenOffset plane_screen_offset{};             // Offset of one plane in cell units.
    ScreenOffset page_screen_offset{};              // Offset of one page in cell units.
    ScreenOffset character_pattern_screen_offset{}; // Offset of one character pattern in cell units.
    ScreenOffset cell_screen_offset{8, 8};          // Offset of one cell in cell units.

    u32 plane_a_start_address{}; // The plane A start address
    u32 plane_b_start_address{}; // The plane B start address
    u32 plane_c_start_address{}; // The plane C start address
    u32 plane_d_start_address{}; // The plane D start address

    // Rotation specifics
    u32 plane_e_start_address{}; // The plane E start address
    u32 plane_f_start_address{}; // The plane F start address
    u32 plane_g_start_address{}; // The plane G start address
    u32 plane_h_start_address{}; // The plane H start address
    u32 plane_i_start_address{}; // The plane I start address
    u32 plane_j_start_address{}; // The plane J start address
    u32 plane_k_start_address{}; // The plane K start address
    u32 plane_l_start_address{}; // The plane L start address
    u32 plane_m_start_address{}; // The plane M start address
    u32 plane_n_start_address{}; // The plane N start address
    u32 plane_o_start_address{}; // The plane O start address
    u32 plane_p_start_address{}; // The plane P start address

    // Srolling data
    u16 screen_scroll_horizontal_integer{};    // Horizontal screen scroll integer part.
    u8  screen_scroll_horizontal_fractional{}; // Horizontal screen scroll fractional part.
    u16 screen_scroll_vertical_integer{};      // Vertical screen scroll vertical integer part.
    u8  screen_scroll_vertical_fractional{};   // Vertical screen scroll fractional part.
    u16 scroll_offset_horizontal{};            // Horizontal scroll offset.
    u16 scroll_offset_vertical{};              // Vertical scroll offset.

    // Color offset data
    bool        is_color_offset_enabled{}; // True when color offset is enabled.
    ColorOffset color_offset;              // Color offset data.

    u16 total_screen_scroll_width{};  // Width of the screen scroll in pixels.
    u16 total_screen_scroll_height{}; // Height of the screen scroll in pixels.
};

// Pattern name data.

struct PatternNameData {
    u16  character_number;
    u16  palette_number;
    u8   special_priority;
    u8   special_color_calculation;
    bool is_vertically_flipped;
    bool is_horizontally_flipped;
};

// Stores cell data needed for parallel read.

struct CellData {
    PatternNameData pnd;
    u32             cell_address;
    ScreenOffset    screen_offset;
    size_t          key;
    CellData(const PatternNameData pnd, const u32 cell_address, const ScreenOffset screen_offset, const size_t key) :
        pnd(pnd),
        cell_address(cell_address),
        screen_offset(screen_offset),
        key(key) {};
};

// Stores details of a plane, used for rendering.

struct PlaneDetail {
    u32          start_address;
    ScreenOffset screen_offset;
    PlaneDetail(const u32 sa, const ScreenOffset so) : start_address(sa), screen_offset(so) {};
};

// Pattern Name Data - 2 words configuration.

struct PatternNameData2Words {
    GENERATE_USING(PatternNameData2Words, u32);

    GENERATE_BIT_WITHOUT_ENUM(vertical_flip, 31, 0x1);             // Defines the vertical flip bit.
    GENERATE_BIT_WITHOUT_ENUM(horizontal_flip, 30, 0x1);           // Defines the horizontal flip bit.
    GENERATE_BIT_WITHOUT_ENUM(special_priority, 29, 0x1);          // Defines the special priority bit.
    GENERATE_BIT_WITHOUT_ENUM(special_color_calculation, 28, 0x1); // Defines the special color calculation bit.
    GENERATE_BIT_WITHOUT_ENUM(palette_number, 16, 0x7F);           // Defines the palette number.
    GENERATE_BIT_WITHOUT_ENUM(character_number, 0, 0x7FFF);        // Defines the character number.
};
using PatternNameData2WordsType = Reg<u32, PatternNameData2Words>;

// Pattern Name Data - 1 word, 1 cell, 16 colors, 10 bits configuration.

struct PatternNameData1Word1Cell16Colors10Bits {
    GENERATE_USING(PatternNameData1Word1Cell16Colors10Bits, u32);

    GENERATE_BIT_WITHOUT_ENUM(palette_number, 12, 0b1111); // Defines the palette number.
    GENERATE_BIT_WITHOUT_ENUM(vertical_flip, 11, 0b1);     // Defines the vertical flip bit.
    GENERATE_BIT_WITHOUT_ENUM(horizontal_flip, 10, 0b1);   // Defines the horizontal flip bit.
    GENERATE_BIT_WITHOUT_ENUM(character_number, 0, 0x3FF); // Defines the character number.
};
using PatternNameData1Word1Cell16Colors10BitsType = Reg<u32, PatternNameData1Word1Cell16Colors10Bits>;

// Pattern Name Data - 1 word, 1 cell, 16 colors, 12 bits configuration.

struct PatternNameData1Word1Cell16Colors12Bits {
    GENERATE_USING(PatternNameData1Word1Cell16Colors12Bits, u32);

    GENERATE_BIT_WITHOUT_ENUM(palette_number, 12, 0b1111); // Defines the palette number.
    GENERATE_BIT_WITHOUT_ENUM(character_number, 0, 0xFFF); // Defines the character number.
};
using PatternNameData1Word1Cell16Colors12BitsType = Reg<u32, PatternNameData1Word1Cell16Colors12Bits>;

// Pattern Name Data - 1 word, 1 cell, over 16 colors, 10 bits configuration.

struct PatternNameData1Word1CellOver16Colors10Bits {
    GENERATE_USING(PatternNameData1Word1CellOver16Colors10Bits, u32);

    GENERATE_BIT_WITHOUT_ENUM(palette_number, 12, 0b111);  // Defines the palette number.
    GENERATE_BIT_WITHOUT_ENUM(vertical_flip, 11, 0b1);     // Defines the vertical flip bit.
    GENERATE_BIT_WITHOUT_ENUM(horizontal_flip, 10, 0b1);   // Defines the horizontal flip bit.
    GENERATE_BIT_WITHOUT_ENUM(character_number, 0, 0x3FF); // Defines the character number.
};
using PatternNameData1Word1CellOver16Colors10BitsType = Reg<u32, PatternNameData1Word1CellOver16Colors10Bits>;

// Pattern Name Data - 1 word, 1 cell, over 16 colors, 10 bits configuration.

struct PatternNameData1Word1CellOver16Colors12Bits {
    GENERATE_USING(PatternNameData1Word1CellOver16Colors12Bits, u32);

    GENERATE_BIT_WITHOUT_ENUM(palette_number, 12, 0b111);  // Defines the palette number.
    GENERATE_BIT_WITHOUT_ENUM(character_number, 0, 0xFFF); // Defines the character number.
};
using PatternNameData1Word1CellOver16Colors12BitsType = Reg<u32, PatternNameData1Word1CellOver16Colors12Bits>;

// Pattern Name Data - 1 word, 4 cells, 16 colors, 10 bits configuration.

struct PatternNameData1Word4Cells16Colors10Bits {
    GENERATE_USING(PatternNameData1Word4Cells16Colors10Bits, u32);

    GENERATE_BIT_WITHOUT_ENUM(palette_number, 12, 0b1111); // Defines the palette number.
    GENERATE_BIT_WITHOUT_ENUM(vertical_flip, 11, 0b1);     // Defines the vertical flip bit.
    GENERATE_BIT_WITHOUT_ENUM(horizontal_flip, 10, 0b1);   // Defines the horizontal flip bit.
    GENERATE_BIT_WITHOUT_ENUM(character_number, 0, 0x3FF); // Defines the character number.
};
using PatternNameData1Word4Cells16Colors10BitsType = Reg<u32, PatternNameData1Word4Cells16Colors10Bits>;

// Pattern Name Data - 1 word, 4 cells, 16 colors, 12 bits configuration.

struct PatternNameData1Word4Cells16Colors12Bits {
    GENERATE_USING(PatternNameData1Word4Cells16Colors12Bits, u32);

    GENERATE_BIT_WITHOUT_ENUM(palette_number, 12, 0b1111); // Defines the palette number.
    GENERATE_BIT_WITHOUT_ENUM(character_number, 0, 0xFFF); // Defines the character number.
};
using PatternNameData1Word4Cells16Colors12BitsType = Reg<u32, PatternNameData1Word4Cells16Colors12Bits>;

// Pattern Name Data - 1 word, 4 cells, over 16 colors, 10 bits configuration.

struct PatternNameData1Word4CellsOver16Colors10Bits {
    GENERATE_USING(PatternNameData1Word4CellsOver16Colors10Bits, u32);

    GENERATE_BIT_WITHOUT_ENUM(palette_number, 12, 0b111);  // Defines the palette number.
    GENERATE_BIT_WITHOUT_ENUM(vertical_flip, 11, 0b1);     // Defines the vertical flip bit.
    GENERATE_BIT_WITHOUT_ENUM(horizontal_flip, 10, 0b1);   // Defines the horizontal flip bit.
    GENERATE_BIT_WITHOUT_ENUM(character_number, 0, 0x3FF); // Defines the character number.
};
using PatternNameData1Word4CellsOver16Colors10BitsType = Reg<u32, PatternNameData1Word4CellsOver16Colors10Bits>;

// Pattern Name Data - 1 word, 4 cells, 16 colors, 12 bits configuration.

struct PatternNameData1Word4CellsOver16Colors12Bits {
    GENERATE_USING(PatternNameData1Word4CellsOver16Colors12Bits, u32);

    GENERATE_BIT_WITHOUT_ENUM(palette_number, 12, 0b111);  // Defines the palette number.
    GENERATE_BIT_WITHOUT_ENUM(character_number, 0, 0xFFF); // Defines the character number.
};
using PatternNameData1Word4CellsOver16Colors12BitsType = Reg<u32, PatternNameData1Word4CellsOver16Colors12Bits>;

class Vdp2 {
  public:
    // Constructors / Destructors
    Vdp2() = delete;
    explicit Vdp2(EmulatorContext* ec) : modules_(ec) {};
    Vdp2(const Vdp2&)                      = delete;
    Vdp2(Vdp2&&)                           = delete;
    auto operator=(const Vdp2&) & -> Vdp2& = delete;
    auto operator=(Vdp2&&) & -> Vdp2&      = delete;
    ~Vdp2()                                = default;

    // Initializes the VDP2

    void initialize();

    // Runs the VDP2 for the given number of SH2 cycles

    void run(u8 cycles);

    template<typename T>
    void writeRegisters(const u32 addr, const T data) {
        core::Log::warning(Logger::vdp2, core::tr("{}bits register write {:#0x}"), sizeof(T) * 8, addr);
    }

    // 8 bits specialization
    template<>
    void writeRegisters<u8>(const u32 addr, const u8 data) {
        write8(addr, data);
    }

    // 16 bits specialization
    template<>
    void writeRegisters<u16>(const u32 addr, const u16 data) {
        write16(addr, data);
    }
    // 32 bits specialization
    template<>
    void writeRegisters<u32>(const u32 addr, const u32 data) {
        write32(addr, data);
    }
    template<typename T>
    auto readRegisters(const u32 addr) -> T {
        core::Log::warning(Logger::vdp2, core::tr("{}bits register read {:#0x}"), sizeof(T) * 8, addr);
        return 0;
    }
    // 16 bits specialization
    template<>
    auto readRegisters<u16>(const u32 addr) -> u16 {
        return read16(addr);
    }

    // Gets registers content for debug purpose.

    [[nodiscard]] auto getRegisters() const -> const AddressToNameMap&;

    // Executes the actions needed after a system clock change.

    void onSystemClockUpdate();

    // Calculates everything related to the display duration (frame, vblank, hblank length ...)

    void calculateDisplayDuration();

    // Handles everything that needs to be done on VBlankIn.

    void onVblankIn();

    // Returns the VDP2 parts of a scroll screen based on the type.

    auto vdp2Parts(const ScrollScreen s, const VdpType t) const -> std::vector<video::Vdp2Part>;

    // Returns the VDP2 parts of a scroll screen based on priority.

    auto vdp2Parts(const ScrollScreen s, const u32 p) const -> std::vector<video::Vdp2Part>;

    // Iterates over the parts of a scroll screen matching the given type, without copying them.

    template <typename Fn>
    void forEachPart(const ScrollScreen s, const VdpType t, Fn&& fn) const {
        for (const auto& part : vdp2_parts_[utilities::toUnderlying(s)]) {
            if (part.common_vdp_data_.vdp_type == t) { fn(part); }
        }
    }

    // Iterates over the parts of a scroll screen matching the given priority, without copying them.

    template <typename Fn>
    void forEachPart(const ScrollScreen s, const u32 p, Fn&& fn) const {
        for (const auto& part : vdp2_parts_[utilities::toUnderlying(s)]) {
            if (part.common_vdp_data_.priority == p) { fn(part); }
        }
    }

    // Gets the color address offset of sprites.

    auto getSpriteColorAddressOffset() -> u16;

    // Gets current color RAM mode.

    auto getColorRamMode() const -> Vdp2Regs::Ramctl::ColorRamMode { return ram_status_.color_ram_mode; }

    // Gets the Sprite Control register.

    auto getSpriteControlRegister() const -> Vdp2Regs::SpctlType { return regs_.spctl; }

    // Gets sprite priority from the register number.

    auto getSpritePriority(const u8 register_number) const -> u8;

    // Returns the color offset for the specified layer.

    auto getColorOffset(const VdpLayer layer) -> ColorOffset;

    // Refresh registers from memory, useful after a SCU DMA transfer.

    void refreshRegisters();

    // Reads a color

    template<typename T>
    auto readColor(const u32 color_address) -> Color {
        return Color(modules_.memory()->read<T>(color_address));
    };

    template<typename T>
    auto readColor(const u32 color_address, std::span<const u8> cram) -> Color {
        return Color(static_cast<u32>(0));
    };
    template<>
    auto readColor<u16>(const u32 color_address, std::span<const u8> cram) -> Color {
        return Color(utilities::readAs16(cram.subspan(color_address & core::vdp2_cram_memory_mask, 2)));
    };
    template<>
    auto readColor<u32>(const u32 color_address, std::span<const u8> cram) -> Color {
        return Color(utilities::readAs32(cram.subspan(color_address & core::vdp2_cram_memory_mask, 4)));
    };

    // Clears data from the VDP2 memory for the selected scroll screen.

    void clearRenderData(const ScrollScreen s);

    // Gets the calculated FPS.

    auto fps() -> std::string;

    //--------------------------------------------------------------------------------------------------------------
    // DEBUG methods, defined in vdp2_debug.cpp
    //--------------------------------------------------------------------------------------------------------------

    // Various Vdp2 debug functions
    auto        getDebugGlobalMainData() const -> std::vector<LabelValue>;
    auto        getDebugRamMainData() const -> std::vector<LabelValue>;
    auto        getDebugVramAccessMainData() const -> std::vector<LabelValue>;
    auto        getDebugVramAccessBanks() const -> std::vector<VramTiming>;
    auto        getDebugVramAccessBanksUsed() const -> std::array<bool, vram_banks_number>;
    auto        getDebugVramAccessBanksName() const -> std::vector<std::string>;
    static auto getDebugVramAccessCommandDescription(const Vdp2Regs::VramAccessCommand command) -> LabelValue;
    auto        getDebugScrollScreenData(const ScrollScreen s) -> std::optional<std::vector<LabelValue>>;
    auto        screenInDebug() const -> ScrollScreen;
    void        screenInDebug(const ScrollScreen s);
    auto        isLayerDisabled(const ScrollScreen s) -> bool;
    void        disableLayer(const ScrollScreen s, const bool is_disabled);

  private:
    //--------------------------------------------------------------------------------------------------------------
    // MEMORY ACCESS methods
    //--------------------------------------------------------------------------------------------------------------

    // Vdp2 registers accessors
    [[nodiscard]] auto read16(u32 addr) const -> u16;
    void               write8(u32 addr, u8 data);
    void               write16(u32 addr, u16 data);
    void               write32(u32 addr, u32 data);

    //--------------------------------------------------------------------------------------------------------------
    // MISC methods
    //--------------------------------------------------------------------------------------------------------------

    // Adds an entry to the RegisterName map.

    void addToRegisterNameMap(u32 addr, const std::string& name);

    // Initializes the map that links the register address to its name.

    void initializeRegisterNameMap();

    // Computes the precalculated data

    void computePrecalculatedData();

    // Calculates the number of cycles per line.

    void calculateLineDuration(const micro& total_line_duration, const micro& hblank_duration);

    // Updates VDP2 resolution by reading internal registers.

    void updateResolution();

    // Updates the RAM status

    void updateRamStatus();

    //--------------------------------------------------------------------------------------------------------------
    // VRAM CYCLES methods
    //--------------------------------------------------------------------------------------------------------------

    // Query if scroll screen 's' is displayed.

    auto isScreenDisplayed(ScrollScreen s) -> bool;

    // Query if reduction setting prevents scroll screen 's' to be displayed

    auto isScreenDisplayLimitedByReduction(ScrollScreen s) const -> bool;

    // Gets VRAM access corresponding to the command taking into account limitations.

    auto getVramAccessByCommand(const Vdp2Regs::VramAccessCommand command, const ReductionSetting reduction) const -> u8;

    // Gets VRAM bitmap reads

    auto getVramBitmapReads(const VramTiming&                 bank_a0,
                            const VramTiming&                 bank_a1,
                            const VramTiming&                 bank_b0,
                            const VramTiming&                 bank_b1,
                            const Vdp2Regs::VramAccessCommand command) const -> u8;

    // Gets VRAM pattern name data reads

    auto getVramPatternNameDataReads(const VramTiming&                 bank_a0,
                                     const VramTiming&                 bank_a1,
                                     const VramTiming&                 bank_b0,
                                     const VramTiming&                 bank_b1,
                                     const Vdp2Regs::VramAccessCommand command) const -> u8;

    // Returns the reduction setting for the specified parameters

    static auto getReductionSetting(Vdp2Regs::Zmctl::ZoomQuarter zq, Vdp2Regs::Zmctl::ZoomHalf zh) -> ReductionSetting;

    // Functions to get the VRAM access number needed for each color type.
    static auto getVramAccessNumberForPalette16(ReductionSetting r);
    static auto getVramAccessNumberForPalette256(ReductionSetting r);
    static auto getVramAccessNumberForPalette2048(ReductionSetting r);
    static auto getVramAccessNumberForRgb32k(ReductionSetting r);
    static auto getVramAccessNumberForRgb16m(ReductionSetting r);

    // Calculates the required VRAM character/bitmap pattern reads to display a screen.

    static auto calculateRequiredVramCharacterPatternReads(ReductionSetting r, Vdp2Regs::CharacterColorNumber3Bits ccn)
        -> VramAccessNumber;

    // Calculates the required VRAM character/bitmap pattern reads to display a screen.

    static auto calculateRequiredVramCharacterPatternReads(ReductionSetting r, Vdp2Regs::CharacterColorNumber2Bits ccn)
        -> VramAccessNumber;

    // Calculates the required VRAM character/bitmap pattern reads to display a screen.

    static auto calculateRequiredVramCharacterPatternReads(ReductionSetting r, Vdp2Regs::CharacterColorNumber1Bit ccn)
        -> VramAccessNumber;

    // Calculates the required VRAM pattern name reads to display a screen.

    static auto calculateRequiredVramPatternNameReads(ReductionSetting r) -> VramAccessNumber;

    // Gets the Pattern Name command corresponding to the Character Pattern command

    static auto getPatternNameFromCharacterPattern(const Vdp2Regs::VramAccessCommand character_pattern)
        -> Vdp2Regs::VramAccessCommand;

    // Sets the pattern name accesses for the given bank.

    static void setPatternNameAccess(const VramTiming&                   bank,
                                     const Vdp2Regs::VramAccessCommand   pattern,
                                     std::array<bool, vram_timing_size>& pnd_access);

    // Sets character pattern limitations.

    static void setCharacterPatternLimitations(const bool                                is_screen_mode_normal,
                                               const bool                                is_character_pattern_2_by_2,
                                               const std::array<bool, vram_timing_size>& pnd_access,
                                               std::array<bool, vram_timing_size>&       allowed_cpd_timing);

    // Gets VRAM character pattern data reads

    static auto getVramCharacterPatternDataReads(const VramTiming&                 bank_a0,
                                                 const VramTiming&                 bank_a1,
                                                 const VramTiming&                 bank_b0,
                                                 const VramTiming&                 bank_b1,
                                                 const Vdp2Regs::VramAccessCommand command,
                                                 const ReductionSetting            reduction,
                                                 const bool                        is_screen_mode_normal,
                                                 const bool                        is_using_2_by_2_cp) -> u8;

    //--------------------------------------------------------------------------------------------------------------
    // DISPLAY methods
    //--------------------------------------------------------------------------------------------------------------

    // Populates data from the VDP2 memory before backend rendering.
    void populateRenderData();

    // Populates data from rotating background screens (RBG)
    void populateRbgScreens();

    // Populates data from normal background screens (NBG)
    void populateNbgScreens();

    // Determines if scroll screen is displayable, based on others scroll screens configuration
    auto isScrollScreenDisplayable(const ScrollScreen s) const -> bool;

    // Updates the scroll screen data.

    void updateScrollScreenStatus(const ScrollScreen s);

    // Calculates the plane start address

    auto calculatePlaneStartAddress(const ScrollScreen s, const u32 map_addr) -> u32;

    // Gets the screen status of the screen.

    auto getScreen(const ScrollScreen s) -> ScrollScreenStatus&;
    auto getScreen(const ScrollScreen s) const -> const ScrollScreenStatus&;

    // Reads scroll screen data in VRAM

    void readScrollScreenData(const ScrollScreen s);

    // Reads bitmap data in VRAM

    void readBitmapData(const ScrollScreenStatus& screen);

    // Reads plane data.

    void readPlaneData(const ScrollScreenStatus& screen, const u32 plane_address, const ScreenOffset& plane_offset);

    // Reads page data.

    void readPageData(const ScrollScreenStatus& screen, const u32 page_address, const ScreenOffset& page_offset);

    // Reads a character pattern

    void readCharacterPattern(const ScrollScreenStatus& screen, const PatternNameData& pnd, const ScreenOffset& cp_offset);

    // Reads a cell

    void readCellDispatch(const ScrollScreenStatus& screen,
                          const PatternNameData&    pnd,
                          const u32                 cell_address,
                          const ScreenOffset&       cell_offset);

    void readCell(const ScrollScreenStatus& screen, const PatternNameData& pnd, const u32 cell_address, const size_t key);

    void readCellMT(const ScrollScreenStatus& screen,
                    const u16                 palette_number,
                    const u32                 cell_address,
                    const size_t              key,
                    const std::span<const u8> vram,
                    const std::span<const u8> cram);

    // Saves a cell to the parts vector

    void saveCell(const ScrollScreenStatus& screen,
                  const PatternNameData&    pnd,
                  const u32                 cell_address,
                  const ScreenOffset&       cell_offset,
                  const size_t              key);

    // Reads one dot in 16 colors palette format.

    template<typename T>
    void readPalette16Dot(std::vector<u8>&          texture_data,
                          const ScrollScreenStatus& screen,
                          const u16                 palette_number,
                          const u8                  dot) {
        const auto local_palette = palette_number << 4;
        const auto color_address = u32{cram_start_address + screen.color_ram_address_offset | (local_palette | dot) * sizeof(T)};
        auto       color         = readColor<T>(color_address);
        if (!dot && screen.is_transparency_code_valid) color.a = 0;

        texture_data.insert(texture_data.end(), {color.r, color.g, color.b, color.a});
    };

    template<typename T>
    void readPalette256Dot(std::vector<u8>&          texture_data,
                           const ScrollScreenStatus& screen,
                           const u16                 palette_number,
                           const u8                  dot) {
        const auto local_palette = (palette_number & 0xf0) << 4;
        const auto color_address = u32{cram_start_address + screen.color_ram_address_offset | (local_palette | dot) * sizeof(T)};
        auto       color         = readColor<T>(color_address);

        if (!dot && screen.is_transparency_code_valid) color.a = 0;

        texture_data.insert(texture_data.end(), {color.r, color.g, color.b, color.a});
    };

    template<typename T>
    void readPalette256Dot(std::vector<u8>&          texture_data,
                           const ScrollScreenStatus& screen,
                           const u16                 palette_number,
                           const u8                  dot,
                           const std::span<const u8> cram) {
        const auto local_palette = (palette_number & 0xf0) << 4;
        const auto color_address = u32{cram_start_address + screen.color_ram_address_offset | (local_palette | dot) * sizeof(T)};
        auto       color         = readColor<T>(color_address, cram);

        if (!dot && screen.is_transparency_code_valid) color.a = 0;

        texture_data.insert(texture_data.end(), {color.r, color.g, color.b, color.a});
    };

    template<typename T>
    void readPalette256DotBitmap(std::vector<u8>&          texture_data,
                                 const ScrollScreenStatus& screen,
                                 const u16                 palette_number,
                                 const u8                  dot) {
        const auto color_address = u32{cram_start_address + screen.color_ram_address_offset | (palette_number + dot) * sizeof(T)};
        auto       color         = readColor<T>(color_address);
        if (!dot && screen.is_transparency_code_valid) color.a = 0;

        texture_data.insert(texture_data.end(), {color.r, color.g, color.b, color.a});
    };

    template<typename T>
    void readPalette2048Dot(std::vector<u8>& texture_data, const ScrollScreenStatus& screen, const u8 dot) {
        const auto color_address = u32{cram_start_address + screen.color_ram_address_offset | dot * sizeof(T)};
        auto       color         = readColor<T>(color_address);

        if (!dot && screen.is_transparency_code_valid) color.a = 0;

        texture_data.insert(texture_data.end(), {color.r, color.g, color.b, color.a});
    };

    void read32KDot(std::vector<u8>& texture_data, const ScrollScreenStatus& screen, const u16 dot) const {
        auto color = Color(dot);
        if (!(dot & 0x8000) && screen.is_transparency_code_valid) color.a = 0;

        texture_data.insert(texture_data.end(), {color.r, color.g, color.b, color.a});
    };

    void read16MDot(std::vector<u8>& texture_data, const ScrollScreenStatus& screen, const u32 dot) const {
        auto color = Color(dot);
        if (!(dot & 0x80000000) && screen.is_transparency_code_valid) color.a = 0;

        texture_data.insert(texture_data.end(), {color.r, color.g, color.b, color.a});
    };

    // Reads one cell data in 16 colors palette format.

    template<typename T>
    void read16ColorsCellData(std::vector<u8>&          texture_data,
                              const ScrollScreenStatus& screen,
                              const u16                 palette_number,
                              const u32                 cell_address) {
        constexpr auto row_offset      = u8{4};
        auto           current_address = vram_start_address + cell_address;
        auto           row             = DataExtraction{};
        for (u32 i = 0; i < 8; ++i) {
            row.as_4bits = modules_.memory()->read<u32>(current_address);
            readPalette16Dot<T>(texture_data, screen, palette_number, row.as_4bits >> DataExtraction::As4Bits::dot0_shift);
            readPalette16Dot<T>(texture_data, screen, palette_number, row.as_4bits >> DataExtraction::As4Bits::dot1_shift);
            readPalette16Dot<T>(texture_data, screen, palette_number, row.as_4bits >> DataExtraction::As4Bits::dot2_shift);
            readPalette16Dot<T>(texture_data, screen, palette_number, row.as_4bits >> DataExtraction::As4Bits::dot3_shift);
            readPalette16Dot<T>(texture_data, screen, palette_number, row.as_4bits >> DataExtraction::As4Bits::dot4_shift);
            readPalette16Dot<T>(texture_data, screen, palette_number, row.as_4bits >> DataExtraction::As4Bits::dot5_shift);
            readPalette16Dot<T>(texture_data, screen, palette_number, row.as_4bits >> DataExtraction::As4Bits::dot6_shift);
            readPalette16Dot<T>(texture_data, screen, palette_number, row.as_4bits >> DataExtraction::As4Bits::dot7_shift);
            current_address += row_offset;
        }
    }

    template<typename T>
    void read256ColorsCellData(std::vector<u8>&          texture_data,
                               const ScrollScreenStatus& screen,
                               const u16                 palette_number,
                               const u32                 cell_address) {
        constexpr auto row_offset      = u8{4};
        auto           current_address = vram_start_address + cell_address;
        auto           row             = DataExtraction{};
        for (u32 i = 0; i < 8; ++i) {
            row.as_8bits = modules_.memory()->read<u32>(current_address);
            readPalette256Dot<T>(texture_data, screen, palette_number, row.as_8bits >> DataExtraction::As8Bits::dot0_shift);
            readPalette256Dot<T>(texture_data, screen, palette_number, row.as_8bits >> DataExtraction::As8Bits::dot1_shift);
            readPalette256Dot<T>(texture_data, screen, palette_number, row.as_8bits >> DataExtraction::As8Bits::dot2_shift);
            readPalette256Dot<T>(texture_data, screen, palette_number, row.as_8bits >> DataExtraction::As8Bits::dot3_shift);
            current_address += row_offset;
            row.as_8bits = modules_.memory()->read<u32>(current_address);
            readPalette256Dot<T>(texture_data, screen, palette_number, row.as_8bits >> DataExtraction::As8Bits::dot0_shift);
            readPalette256Dot<T>(texture_data, screen, palette_number, row.as_8bits >> DataExtraction::As8Bits::dot1_shift);
            readPalette256Dot<T>(texture_data, screen, palette_number, row.as_8bits >> DataExtraction::As8Bits::dot2_shift);
            readPalette256Dot<T>(texture_data, screen, palette_number, row.as_8bits >> DataExtraction::As8Bits::dot3_shift);
            current_address += row_offset;
        }
    }

    template<typename T>
    void read256ColorsCellDataMT(std::vector<u8>&          texture_data,
                                 const ScrollScreenStatus& screen,
                                 const u16                 palette_number,
                                 const u32                 cell_address,
                                 const std::span<const u8> vram,
                                 const std::span<const u8> cram) {
        constexpr auto row_offset      = u8{4};
        auto           current_address = vram_start_address + cell_address;
        auto           row             = DataExtraction{};
        for (u32 i = 0; i < 8; ++i) {
            row.as_8bits = utilities::readAs32(vram.subspan(current_address & core::vdp2_vram_memory_mask, 4));
            readPalette256Dot<T>(texture_data, screen, palette_number, row.as_8bits >> DataExtraction::As8Bits::dot0_shift, cram);
            readPalette256Dot<T>(texture_data, screen, palette_number, row.as_8bits >> DataExtraction::As8Bits::dot1_shift, cram);
            readPalette256Dot<T>(texture_data, screen, palette_number, row.as_8bits >> DataExtraction::As8Bits::dot2_shift, cram);
            readPalette256Dot<T>(texture_data, screen, palette_number, row.as_8bits >> DataExtraction::As8Bits::dot3_shift, cram);
            current_address += row_offset;
            row.as_8bits = utilities::readAs32(vram.subspan(current_address & core::vdp2_vram_memory_mask, 4));
            readPalette256Dot<T>(texture_data, screen, palette_number, row.as_8bits >> DataExtraction::As8Bits::dot0_shift, cram);
            readPalette256Dot<T>(texture_data, screen, palette_number, row.as_8bits >> DataExtraction::As8Bits::dot1_shift, cram);
            readPalette256Dot<T>(texture_data, screen, palette_number, row.as_8bits >> DataExtraction::As8Bits::dot2_shift, cram);
            readPalette256Dot<T>(texture_data, screen, palette_number, row.as_8bits >> DataExtraction::As8Bits::dot3_shift, cram);
            current_address += row_offset;
        }
    }

    template<typename T>
    void read2048ColorsCellData(std::vector<u8>& texture_data, const ScrollScreenStatus& screen, const u32 cell_address) {
        constexpr auto row_offset      = u8{4};
        auto           current_address = vram_start_address + cell_address;
        auto           row             = DataExtraction{};

        auto readDot = [&]() {
            row.as_11bits = modules_.memory()->read<u32>(current_address);
            readPalette2048Dot<T>(texture_data, screen, row.as_11bits >> DataExtraction::As11Bits::dot0_shift);
            readPalette2048Dot<T>(texture_data, screen, row.as_11bits >> DataExtraction::As11Bits::dot1_shift);
        };
        for (u32 i = 0; i < 8; ++i) {
            readDot();
            current_address += row_offset;
            readDot();
            current_address += row_offset;
            readDot();
            current_address += row_offset;
            readDot();
            current_address += row_offset;
        }
    }

    void read32KColorsCellData(std::vector<u8>& texture_data, const ScrollScreenStatus& screen, const u32 cell_address) {
        constexpr auto row_offset      = u8{4};
        auto           current_address = vram_start_address + cell_address;
        auto           row             = DataExtraction{};

        auto readDot = [&]() {
            row.as_16bits = modules_.memory()->read<u32>(current_address);
            read32KDot(texture_data, screen, row.as_16bits >> DataExtraction::As16Bits::dot0_shift);
            read32KDot(texture_data, screen, row.as_16bits >> DataExtraction::As16Bits::dot1_shift);
        };
        for (u32 i = 0; i < 8; ++i) {
            readDot();
            current_address += row_offset;
            readDot();
            current_address += row_offset;
            readDot();
            current_address += row_offset;
            readDot();
            current_address += row_offset;
        }
    }
    void read16MColorsCellData(std::vector<u8>& texture_data, const ScrollScreenStatus& screen, const u32 cell_address) {
        constexpr auto row_offset      = u8{4};
        auto           current_address = vram_start_address + cell_address;
        for (u32 i = 0; i < 8; ++i) {
            for (u32 j = 0; j < 8; ++j) {
                read16MDot(texture_data, screen, modules_.memory()->read<u32>(current_address));
                current_address += row_offset;
            }
        }
    }

    template<typename T>
    void read16ColorsBitmapData(std::vector<u8>& texture_data, const ScrollScreenStatus& screen) {
        constexpr auto offset          = u8{4};
        auto           current_address = screen.bitmap_start_address;
        const auto     end_address     = current_address + static_cast<u32>(texture_data.capacity()) / 4;
        constexpr auto palette_disp    = u8{4};
        const auto     palette         = screen.bitmap_palette_number << palette_disp;
        auto           row             = DataExtraction{};
        for (u32 i = screen.bitmap_start_address; i < end_address; i += offset) {
            row.as_4bits = modules_.memory()->read<u32>(current_address);
            readPalette16Dot<T>(texture_data, screen, palette, row.as_4bits >> DataExtraction::As4Bits::dot0_shift);
            readPalette16Dot<T>(texture_data, screen, palette, row.as_4bits >> DataExtraction::As4Bits::dot1_shift);
            readPalette16Dot<T>(texture_data, screen, palette, row.as_4bits >> DataExtraction::As4Bits::dot2_shift);
            readPalette16Dot<T>(texture_data, screen, palette, row.as_4bits >> DataExtraction::As4Bits::dot3_shift);
            readPalette16Dot<T>(texture_data, screen, palette, row.as_4bits >> DataExtraction::As4Bits::dot4_shift);
            readPalette16Dot<T>(texture_data, screen, palette, row.as_4bits >> DataExtraction::As4Bits::dot5_shift);
            readPalette16Dot<T>(texture_data, screen, palette, row.as_4bits >> DataExtraction::As4Bits::dot6_shift);
            readPalette16Dot<T>(texture_data, screen, palette, row.as_4bits >> DataExtraction::As4Bits::dot7_shift);
            current_address += offset;
        }
    }

    template<typename T>
    void read256ColorsBitmapData(std::vector<u8>& texture_data, const ScrollScreenStatus& screen) {
        constexpr auto offset          = u8{4};
        auto           current_address = screen.bitmap_start_address;
        const auto     end_address     = current_address + static_cast<u32>(texture_data.capacity()) / 4;
        constexpr auto palette_disp    = u8{8};
        const auto     palette         = screen.bitmap_palette_number << palette_disp;

        // for (u32 i = screen.bitmap_start_address; i < end_address; i += (offset * 2)) {
        //     auto row     = DataExtraction{};
        //     row.as_8bits = modules_.memory()->read<u32>(current_address);
        //     readPalette256Dot<T>(texture_data, screen, palette, row.as_8bits >> DataExtraction::As8Bits::dot0_shift);
        //     readPalette256Dot<T>(texture_data, screen, palette, row.as_8bits >> DataExtraction::As8Bits::dot1_shift);
        //     readPalette256Dot<T>(texture_data, screen, palette, row.as_8bits >> DataExtraction::As8Bits::dot2_shift);
        //     readPalette256Dot<T>(texture_data, screen, palette, row.as_8bits >> DataExtraction::As8Bits::dot3_shift);
        //     current_address += offset;
        //     row.as_8bits = modules_.memory()->read<u32>(current_address);
        //     readPalette256Dot<T>(texture_data, screen, palette, row.as_8bits >> DataExtraction::As8Bits::dot0_shift);
        //     readPalette256Dot<T>(texture_data, screen, palette, row.as_8bits >> DataExtraction::As8Bits::dot1_shift);
        //     readPalette256Dot<T>(texture_data, screen, palette, row.as_8bits >> DataExtraction::As8Bits::dot2_shift);
        //     readPalette256Dot<T>(texture_data, screen, palette, row.as_8bits >> DataExtraction::As8Bits::dot3_shift);
        //     current_address += offset;
        // }

        //---------------------------------------------------------//

        // Data to read is divided in chucks to facilitate parallelization
        // At first data is read from memory to a local vector, then this local vector is copied to the main vector.
        // The main vector can be updated by the various threads concurrently without synchronisation as the data don't
        // overlap.
        texture_data.assign(texture_data.capacity(), 0);
        constexpr auto chunk_size     = u32{0x1000};
        auto           texture_offset = u32{};

        for (u32 i = screen.bitmap_start_address; i < end_address; i += chunk_size) {
            ThreadPool::pool_.detach_task([this, current_address, texture_offset, &texture_data, &screen, &palette] {
                auto       local_texture      = std::vector<u8>{};
                const auto local_texture_size = chunk_size / offset * 0x10;
                local_texture.reserve(local_texture_size);
                auto local_offset = texture_offset;
                auto row          = DataExtraction{};
                for (u32 i = current_address; i < (current_address + chunk_size); i += offset) {
                    row.as_8bits = modules_.memory()->read<u32>(i);
                    readPalette256DotBitmap<T>(local_texture,
                                               screen,
                                               palette,
                                               row.as_8bits >> DataExtraction::As8Bits::dot0_shift);
                    local_offset += 4;
                    readPalette256DotBitmap<T>(local_texture,
                                               screen,
                                               palette,
                                               row.as_8bits >> DataExtraction::As8Bits::dot1_shift);
                    local_offset += 4;
                    readPalette256DotBitmap<T>(local_texture,
                                               screen,
                                               palette,
                                               row.as_8bits >> DataExtraction::As8Bits::dot2_shift);
                    local_offset += 4;
                    readPalette256DotBitmap<T>(local_texture,
                                               screen,
                                               palette,
                                               row.as_8bits >> DataExtraction::As8Bits::dot3_shift);
                    local_offset += 4;
                }
                std::ranges::copy(local_texture, &texture_data[0] + texture_offset * 4);
            });

            current_address += chunk_size;
            texture_offset += chunk_size;
        }
        ThreadPool::pool_.wait();
    }

    template<typename T>
    void read2048ColorsBitmapData(std::vector<u8>& texture_data, const ScrollScreenStatus& screen) {
        constexpr auto offset          = u8{4};
        auto           current_address = screen.bitmap_start_address;
        const auto     end_address     = current_address + static_cast<u32>(texture_data.capacity()) / 4;
        auto           row             = DataExtraction{};
        for (u32 i = screen.bitmap_start_address; i < end_address; i += offset) {
            row.as_11bits = modules_.memory()->read<u32>(current_address);
            readPalette2048Dot<T>(texture_data, screen, row.as_11bits >> DataExtraction::As11Bits::dot0_shift);
            readPalette2048Dot<T>(texture_data, screen, row.as_11bits >> DataExtraction::As11Bits::dot1_shift);
            current_address += offset;
        }
    }

    void read32KColorsBitmapData(std::vector<u8>& texture_data, const ScrollScreenStatus& screen) const {
        constexpr auto offset          = u8{4};
        auto           current_address = screen.bitmap_start_address;
        const auto     end_address     = current_address + static_cast<u32>(texture_data.capacity()) / 4;
        auto           row             = DataExtraction{};
        for (u32 i = screen.bitmap_start_address; i < end_address; i += (offset * 2)) {
            // auto row = Dots16Bits{modules_.memory()->read<u32>(current_address)};
            row.as_16bits = modules_.memory()->read<u32>(current_address);
            read32KDot(texture_data, screen, static_cast<u16>(row.as_16bits >> DataExtraction::As16Bits::dot0_shift));
            read32KDot(texture_data, screen, static_cast<u16>(row.as_16bits >> DataExtraction::As16Bits::dot1_shift));
            current_address += offset;
            // row = Dots16Bits{modules_.memory()->read<u32>(current_address)};
            row.as_16bits = modules_.memory()->read<u32>(current_address);
            read32KDot(texture_data, screen, static_cast<u16>(row.as_16bits >> DataExtraction::As16Bits::dot0_shift));
            read32KDot(texture_data, screen, static_cast<u16>(row.as_16bits >> DataExtraction::As16Bits::dot1_shift));
            current_address += offset;
        }
    }

    void read16MColorsBitmapData(std::vector<u8>& texture_data, const ScrollScreenStatus& screen) const {
        constexpr auto offset          = u8{4};
        auto           current_address = screen.bitmap_start_address;
        const auto     end_address     = current_address + static_cast<u32>(texture_data.capacity()) / 4;

        for (u32 i = screen.bitmap_start_address; i < end_address; i += offset) {
            auto dot = modules_.memory()->read<u32>(i);
            read16MDot(texture_data, screen, dot);
        }
    }

    // Saves a bitmap to the parts vector.

    void saveBitmap(const ScrollScreenStatus& screen, const u16 width, const u16 height, const size_t key);

    // Gets color ram address offset

    auto getColorRamAddressOffset(const u8 register_offset) const -> u16;

    // Resets the cache state.

    void resetCacheState() const;

    // Checks if a scroll screen has to be reloaded.

    auto isCacheDirty(const ScrollScreen screen) -> bool;

    // Discards cache data for the scroll screen.

    void discardCache(const ScrollScreen screen) const;

    void calculateFps();

    auto getVram() const -> std::span<const u8> { return std::span<const u8>{modules_.memory()->vdp2_vram_}; };
    auto getCram() const -> std::span<const u8> { return std::span<const u8>{modules_.memory()->vdp2_cram_}; };

    EmulatorModules modules_;

    AddressToNameMap address_to_name_; // Link between a register address and its name.

    u32 elapsed_frame_cycles_{}; // Elapsed cycles for the current frame.
    u32 elapsed_line_cycles_{};  // Elapsed cycles for the current line.

    u32 cycles_per_frame_{};   // Number of SH2 cycles needed to display one frame (active + blanking).
    u32 cycles_per_vblank_{};  // Number of SH2 cycles needed for VBlank duration.
    u32 cycles_per_vactive_{}; // Number of SH2 cycles needed to display the visible part of the frame

    u32 cycles_per_line_{};    // Number of SH2 cycles needed to display one line (active + blanking).
    u32 cycles_per_hblank_{};  // Number of SH2 cycles needed for HBlank duration.
    u32 cycles_per_hactive_{}; // Number of SH2 cycles needed to display the visible part of a line.

    bool is_vblank_current_{}; // True if VBlank is current.
    bool is_hblank_current_{}; // True if HBlank is current.

    u16 timer_0_counter_{}; // Timer 0 counter.
    u16 timer_1_counter_{}; // Timer 1 counter.

    TvScreenStatus tv_screen_status_{}; // The TV screen status.
    RamStatus      ram_status_{};       // The RAM status

    std::array<ScrollScreenStatus, 6> bg_{};       // The backgrounds status.
    std::array<ScrollScreenStatus, 6> saved_bg_{}; // The backgrounds status from the previous frame.

    // Pre calculated modulo values used for character patterns positionning
    std::vector<u32> pre_calculated_modulo_64_{}; // The pre calculated modulo 64
    std::vector<u32> pre_calculated_modulo_32_{}; // The pre calculated modulo 32

    std::array<std::vector<Vdp2Part>, 6> vdp2_parts_;           // Storage of rendering parts for each scroll cell.
    std::vector<CellData>                cell_data_to_process_; // Will store cell data before parallelized read for one scroll.
    u32                                  current_plane_address_{}; // The current plane address.
                                                                 // < times in the same NBG / RBG.
    std::array<std::vector<PlaneDetail>, 6> plane_details_;      // Stores planes details for every scroll.

    ScrollScreen         screen_in_debug_{ScrollScreen::none}; // Scroll screen currently viewed in debug.
    DisabledScrollScreen disabled_scroll_screens_{};             // Disabling state of scroll screens.

    std::mutex  fps_mutex_; // Mutex protecting fps_.
    std::string fps_;       // The FPS

    Vdp2Regs regs_{}; // VDP2 registers
};

// Pattern Name Data access functions.
auto getPatternNameData2Words(const u32 data, [[maybe_unused]] const ScrollScreenStatus& screen) -> PatternNameData;
auto getPatternNameData1Word1Cell16Colors10Bits(const u32 data, const ScrollScreenStatus& screen) -> PatternNameData;
auto getPatternNameData1Word1Cell16Colors12Bits(const u32 data, const ScrollScreenStatus& screen) -> PatternNameData;
auto getPatternNameData1Word1CellOver16Colors10Bits(const u32 data, const ScrollScreenStatus& screen) -> PatternNameData;
auto getPatternNameData1Word1CellOver16Colors12Bits(const u32 data, const ScrollScreenStatus& screen) -> PatternNameData;
auto getPatternNameData1Word4Cells16Colors10Bits(const u32 data, const ScrollScreenStatus& screen) -> PatternNameData;
auto getPatternNameData1Word4Cells16Colors12Bits(const u32 data, const ScrollScreenStatus& screen) -> PatternNameData;
auto getPatternNameData1Word4CellsOver16Colors10Bits(const u32 data, const ScrollScreenStatus& screen) -> PatternNameData;
auto getPatternNameData1Word4CellsOver16Colors12Bits(const u32 data, const ScrollScreenStatus& screen) -> PatternNameData;

// Gets the name of a ScrollScreen as a string.

auto screenName(const ScrollScreen& ss) -> std::string;

// Gets the layer linked to the ScrollScreen.

auto scrollScreenToLayer(const ScrollScreen& ss) -> VdpLayer;
} // namespace saturnin::video
