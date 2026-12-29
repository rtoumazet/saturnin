//
// smpc.h
// Saturnin
//
// Copyright (c) 2019 Renaud Toumazet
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

// Declares everything related to the System Manager & Peripheral Control (SMPC).

#pragma once

#include <array>        // array
#include <atomic>       // atomic
#include <bitset>       // bitset
#include <chrono>       // duration
#include <vector>       // vector
#include <windows.h>    // Removes C4005 warning
#include <GLFW/glfw3.h> // Keyboard handling
#include <saturnin/src/smpc_registers.h>
#include <saturnin/src/emulator_context.h>
#include <saturnin/src/emulator_modules.h>
#include <saturnin/src/eeprom.h>

namespace saturnin::core {

enum class AreaCode : u8 {
    japan                      = 0x1, // Japan
    asia_ntsc                  = 0x2, // Taiwan, Philippines
    north_america              = 0x4, // USA, Canada, Mexico
    central_south_america_ntsc = 0x5, // Brazil
    korea                      = 0x6, // South Korea
    asia_pal                   = 0xA, // East Asia, China, Middle East
    europe_pal                 = 0xC, // Europe, Australia, South Africa
    central_south_america_pal  = 0xD
};

// System clock values.
enum class SystemClock : u32 {
    not_set  = 0,        // not set
    ntsc_320 = 26842600, // NTSC 320 horizontal dot
    ntsc_352 = 28636400, // NTSC 352 horizontal dot
    pal_320  = 26656400, // PAL 320 horizontal dot
    pal_352  = 28437500  // PAL 352 horizontal dot
};

// Keys.
enum class PeripheralKey : u16 {
    key_unknown = 0,

    /* Printable keys */
    key_space         = GLFW_KEY_SPACE,
    key_apostrophe    = GLFW_KEY_APOSTROPHE,
    key_comma         = GLFW_KEY_COMMA,
    key_minus         = GLFW_KEY_MINUS,
    key_period        = GLFW_KEY_PERIOD,
    key_slash         = GLFW_KEY_SLASH,
    key_0             = GLFW_KEY_0,
    key_1             = GLFW_KEY_1,
    key_2             = GLFW_KEY_2,
    key_3             = GLFW_KEY_3,
    key_4             = GLFW_KEY_4,
    key_5             = GLFW_KEY_5,
    key_6             = GLFW_KEY_6,
    key_7             = GLFW_KEY_7,
    key_8             = GLFW_KEY_8,
    key_9             = GLFW_KEY_9,
    key_semicolon     = GLFW_KEY_SEMICOLON,
    key_equal         = GLFW_KEY_EQUAL,
    key_a             = GLFW_KEY_A,
    key_b             = GLFW_KEY_B,
    key_c             = GLFW_KEY_C,
    key_d             = GLFW_KEY_D,
    key_e             = GLFW_KEY_E,
    key_f             = GLFW_KEY_F,
    key_g             = GLFW_KEY_G,
    key_h             = GLFW_KEY_H,
    key_i             = GLFW_KEY_I,
    key_j             = GLFW_KEY_J,
    key_k             = GLFW_KEY_K,
    key_l             = GLFW_KEY_L,
    key_m             = GLFW_KEY_M,
    key_n             = GLFW_KEY_N,
    key_o             = GLFW_KEY_O,
    key_p             = GLFW_KEY_P,
    key_q             = GLFW_KEY_Q,
    key_r             = GLFW_KEY_R,
    key_s             = GLFW_KEY_S,
    key_t             = GLFW_KEY_T,
    key_u             = GLFW_KEY_U,
    key_v             = GLFW_KEY_V,
    key_w             = GLFW_KEY_W,
    key_x             = GLFW_KEY_X,
    key_y             = GLFW_KEY_Y,
    key_z             = GLFW_KEY_Z,
    key_left_bracket  = GLFW_KEY_LEFT_BRACKET,
    key_backslash     = GLFW_KEY_BACKSLASH,
    key_right_bracket = GLFW_KEY_RIGHT_BRACKET,
    key_grave_accent  = GLFW_KEY_GRAVE_ACCENT,

    /* Function keys */
    key_escape        = GLFW_KEY_ESCAPE,
    key_enter         = GLFW_KEY_ENTER,
    key_tab           = GLFW_KEY_TAB,
    key_backspace     = GLFW_KEY_BACKSPACE,
    key_insert        = GLFW_KEY_INSERT,
    key_delete        = GLFW_KEY_DELETE,
    key_right         = GLFW_KEY_RIGHT,
    key_left          = GLFW_KEY_LEFT,
    key_down          = GLFW_KEY_DOWN,
    key_up            = GLFW_KEY_UP,
    key_page_up       = GLFW_KEY_PAGE_UP,
    key_page_down     = GLFW_KEY_PAGE_DOWN,
    key_home          = GLFW_KEY_HOME,
    key_end           = GLFW_KEY_END,
    key_caps_lock     = GLFW_KEY_CAPS_LOCK,
    key_scroll_lock   = GLFW_KEY_SCROLL_LOCK,
    key_num_lock      = GLFW_KEY_NUM_LOCK,
    key_print_screen  = GLFW_KEY_PRINT_SCREEN,
    key_pause         = GLFW_KEY_PAUSE,
    key_f1            = GLFW_KEY_F1,
    key_f2            = GLFW_KEY_F2,
    key_f3            = GLFW_KEY_F3,
    key_f4            = GLFW_KEY_F4,
    key_f5            = GLFW_KEY_F5,
    key_f6            = GLFW_KEY_F6,
    key_f7            = GLFW_KEY_F7,
    key_f8            = GLFW_KEY_F8,
    key_f9            = GLFW_KEY_F9,
    key_f10           = GLFW_KEY_F10,
    key_f11           = GLFW_KEY_F11,
    key_f12           = GLFW_KEY_F12,
    key_kp_0          = GLFW_KEY_KP_0,
    key_kp_1          = GLFW_KEY_KP_1,
    key_kp_2          = GLFW_KEY_KP_2,
    key_kp_3          = GLFW_KEY_KP_3,
    key_kp_4          = GLFW_KEY_KP_4,
    key_kp_5          = GLFW_KEY_KP_5,
    key_kp_6          = GLFW_KEY_KP_6,
    key_kp_7          = GLFW_KEY_KP_7,
    key_kp_8          = GLFW_KEY_KP_8,
    key_kp_9          = GLFW_KEY_KP_9,
    key_kp_decimal    = GLFW_KEY_KP_DECIMAL,
    key_kp_divide     = GLFW_KEY_KP_DIVIDE,
    key_kp_multiply   = GLFW_KEY_KP_MULTIPLY,
    key_kp_substract  = GLFW_KEY_KP_SUBTRACT,
    key_kp_add        = GLFW_KEY_KP_ADD,
    key_kp_enter      = GLFW_KEY_KP_ENTER,
    key_kp_equal      = GLFW_KEY_KP_EQUAL,
    key_left_shift    = GLFW_KEY_LEFT_SHIFT,
    key_left_control  = GLFW_KEY_LEFT_CONTROL,
    key_left_alt      = GLFW_KEY_LEFT_ALT,
    key_left_super    = GLFW_KEY_LEFT_SUPER,
    key_right_shift   = GLFW_KEY_RIGHT_SHIFT,
    key_right_control = GLFW_KEY_RIGHT_CONTROL,
    key_right_alt     = GLFW_KEY_RIGHT_ALT,
    key_right_super   = GLFW_KEY_RIGHT_SUPER,
    key_menu          = GLFW_KEY_MENU
};

// Peripheral layout values.
enum class PeripheralLayout {
    empty_layout,   // Empty layout, nothing is mapped
    default_layout, // Default layout
    current_layout  // Currently mapped layout
};

// Mapping between the Saturn Digital Pad and the host.
struct SaturnDigitalPad {
    PeripheralKey direction_left;
    PeripheralKey direction_right;
    PeripheralKey direction_up;
    PeripheralKey direction_down;
    PeripheralKey button_shoulder_left;
    PeripheralKey button_shoulder_right;
    PeripheralKey button_a;
    PeripheralKey button_b;
    PeripheralKey button_c;
    PeripheralKey button_x;
    PeripheralKey button_y;
    PeripheralKey button_z;
    PeripheralKey button_start;

    auto toConfig(PeripheralLayout layout) const -> std::vector<PeripheralKey>;
    void fromConfig(std::vector<PeripheralKey> config);
};

// Peripheral mapping for the Saturn.
struct SaturnPeripheralMapping {
    SaturnDigitalPad player_1;
    SaturnDigitalPad player_2;
};

// Mapping between the ST-V player I/O and the host.
struct StvPlayerControls {
    PeripheralKey direction_left;
    PeripheralKey direction_right;
    PeripheralKey direction_up;
    PeripheralKey direction_down;
    PeripheralKey button_1;
    PeripheralKey button_2;
    PeripheralKey button_3;
    PeripheralKey button_4;

    auto toConfig(PeripheralLayout layout) const -> std::vector<PeripheralKey>;
    void fromConfig(std::vector<PeripheralKey> config);
};

// ST-V board controls.
struct StvBoardControls {
    PeripheralKey service_switch;
    PeripheralKey test_switch;
    PeripheralKey p1_coin_switch;
    PeripheralKey p2_coin_switch;
    PeripheralKey p1_start;
    PeripheralKey p2_start;

    auto toConfig(PeripheralLayout layout) const -> std::vector<PeripheralKey>;
    void fromConfig(std::vector<PeripheralKey> config);
};

// Peripheral mapping for the ST-V.
struct StvPeripheralMapping {
    StvBoardControls  board_controls;
    StvPlayerControls player_1;
    StvPlayerControls player_2;
};

enum class SaturnPeripheralId : u8 {
    unknown                = 0x00,
    megadrive_3_button_pad = 0xE1,
    megadrive_6_button_pad = 0xE2,
    saturn_mouse           = 0xE3,
    saturn_standard_pad    = 0x02,
    saturn_analog_joystick = 0x15,
    saturn_keyboard        = 0x34
};

// Peripheral Data structure.
struct PeripheralData {
    SaturnPeripheralId saturn_peripheral_id{SaturnPeripheralId::unknown};
    u8                 data_size{};
    u8                 extension_data_size{};
    std::vector<u8>    peripheral_data_table;
};

// [Multitap ID | Num. of connectors]
enum class PortStatus : u8 {
    unknown            = 0x00,
    not_connected      = 0xF0,
    direct_connection  = 0xF1,
    sega_tap           = 0x04,
    saturn_6p_multitap = 0x16

};

// Port Data structure.
struct PortData {
    PortStatus                  port_status{PortStatus::unknown};
    std::vector<PeripheralData> peripheral_data_table;
};

// RTC time struct.
struct RtcTime {
    std::bitset<4> year_1000_bcd;
    std::bitset<4> year_100_bcd;
    std::bitset<4> year_10_bcd;
    std::bitset<4> year_1_bcd;
    std::bitset<4> day_hex;   // (Hex) 0:Sun, 1:Mon, 2:Tue, 3:Wed, 4:Thur, 5:Fri, 6:Sat
    std::bitset<4> month_hex; // (Hex) 1:Jan, 2:Feb, 3:Mar, 4:Apr, 5:May, 6:Jun, 7:July, 8:Aug, 9:Sep, A:Oct, B:Nov, C:Dec
    std::bitset<4> day_10_bcd;
    std::bitset<4> day_1_bcd;
    std::bitset<4> hour_10_bcd;
    std::bitset<4> hour_1_bcd;
    std::bitset<4> minute_10_bcd;
    std::bitset<4> minute_1_bcd;
    std::bitset<4> second_10_bcd;
    std::bitset<4> second_1_bcd;

    auto getUpperYear() const -> u8 { return concat(year_1000_bcd, year_100_bcd); }
    auto getLowerYear() const -> u8 { return concat(year_10_bcd, year_1_bcd); }
    auto getDayMonth() const -> u8 { return concat(day_hex, month_hex); }
    auto getDays() const -> u8 { return concat(day_10_bcd, day_1_bcd); }
    auto getHours() const -> u8 { return concat(hour_10_bcd, hour_1_bcd); }
    auto getMinutes() const -> u8 { return concat(minute_10_bcd, minute_1_bcd); }
    auto getSeconds() const -> u8 { return concat(second_10_bcd, second_1_bcd); }

  private:
    static auto concat(std::bitset<4> upper, std::bitset<4> lower) -> u8 {
        std::bitset<8> left = upper.to_ulong();
        left <<= 4;
        std::bitset<8> right = lower.to_ulong();
        left |= right;
        return static_cast<u8>(left.to_ulong());
    }
};

class Smpc {
  public:
    // Constructors / Destructors
    Smpc() = delete;
    explicit Smpc(EmulatorContext* ec) : modules_(ec) {};
    Smpc(const Smpc&)                      = delete;
    Smpc(Smpc&&)                           = delete;
    auto operator=(const Smpc&) & -> Smpc& = delete;
    auto operator=(Smpc&&) & -> Smpc&      = delete;
    ~Smpc()                                = default;

    auto read(u32 addr) -> u8;
    auto rawRead(u32 addr) -> u8;
    void write(u32 addr, u8 data);

    // Returns the keyboard keys available.
    static auto listAvailableKeys() -> std::vector<PeripheralKey>;

    // Initializes the peripheral mappings for both Saturn and ST-V.
    void initializePeripheralMappings();

    // Returns the current Saturn peripheral mapping.
    auto getSaturnPeripheralMapping() const -> SaturnPeripheralMapping;

    // Returns the current ST-V peripheral mapping.
    auto getStvPeripheralMapping() const -> StvPeripheralMapping;

    // Initializes the SMPC module.
    void initialize();

    // Resets the SMPC. Full reset (soft = false, default): clears the
    // SH2-visible registers, EEPROM and SMEM, and reloads clock/port config.
    // Soft reset (soft = true, console reset button semantics): clears only
    // the SH2-visible registers and a pending command, preserving clock, SMEM,
    // mappings, EEPROM content and the reset enable flag (the SMPC drives the
    // reset line but is not itself reset).
    void reset(bool soft = false);

    // SMPC status accessors
    auto isSlaveSh2On() const -> bool { return is_slave_sh2_on_; };
    auto isSoundOn() const -> bool { return is_sound_on_; };
    auto isSoftResetAllowed() const -> bool { return is_soft_reset_allowed_.load(); };

    // Runs the SMPC module for the given cycles.
    void run(s8 cycles);

    [[nodiscard]] auto openglWindow() const -> GLFWwindow*;

    // Calculates the number of cycles needed for the duration specified.
    auto calculateCyclesNumber(const std::chrono::duration<double>& d) const -> u32;

    // Gets current system clock.
    auto getSystemClock() const -> u32;

    // Gets registers content for debug purpose.
    [[nodiscard]] auto getRegisters() const -> const AddressToNameMap&;

  private:
    static constexpr u8 input_registers_number{7};
    static constexpr u8 output_registers_number{32};

    // Sets the SMPC command duration.
    void setCommandDuration();

    // Executes the current SMPC command.
    void executeCommand();

    // Gets the SMPC status.
    void getStatus();

    // Gets peripheral data.
    void getPeripheralData();

    // Generates the peripheral data for a Saturn peripheral
    auto generatePeripheralData(SaturnPeripheralId id) -> PeripheralData;

    // Executes Intback command.
    void executeIntback();

    // Adds an entry to the RegisterName map.
    void addToRegisterNameMap(u32 addr, const std::string& name);

    // Initializes the map that links the register address to its name.
    void initializeRegisterNameMap();

    // Initializes the ST-V EEPROM and loads its content.
    void initializeEeprom();

    // Applies the current PDR1 value to the ST-V EEPROM lines, saving its content if it changed.
    void updateEeprom();

    EmulatorModules modules_;

    SmpcRegs regs_{}; // Internal registers

    SystemClock clock_{SystemClock::not_set}; // The system clock.

    SaturnPeripheralMapping saturn_mapping_{}; // Saturn paripheral mapping
    StvPeripheralMapping    stv_mapping_{};    // ST-V peripheral mapping

    s32 command_remaining_cycles_{}; // The command remaining cycles

    bool              is_master_sh2_on_{false};      // Master SH2 status
    bool              is_slave_sh2_on_{false};       // Slave SH2 status
    bool              is_sound_on_{false};           // Sound status
    std::atomic<bool> is_soft_reset_allowed_{false}; // NMI generation from reset button status (also read by the GUI thread)
    bool              is_horizontal_res_352{false};  // Horizontal resolution (320/352)
    bool              is_cd_on_{false};              // CD status

    bool            is_intback_processing_{false};             // Intback status
    PortStatus      port_1_status_{PortStatus::not_connected}; // The port 1 status
    PortStatus      port_2_status_{PortStatus::not_connected}; // The port 2 status
    std::vector<u8> full_peripheral_data_table_;               // The full peripheral data table

    std::array<u8, 0x4> smem_{}; // SMPC battery backupable memory (4B).

    Eeprom eeprom_; // ST-V serial EEPROM, wired to the peripheral ports.

    AddressToNameMap address_to_name_; // Link between a register address and its name.
};

// Gets printable name of the key.
auto getKeyName(PeripheralKey pk) -> std::string;

// Returns current time in SMPC RTC format (BCD).
auto getRtcTime() -> RtcTime;

// Query if a key is pressed.
auto isKeyPressed(PeripheralKey pk, GLFWwindow* window) -> bool;

} // namespace saturnin::core
