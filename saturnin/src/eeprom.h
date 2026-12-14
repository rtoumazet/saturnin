//
// eeprom.h
// Saturnin
//
// Copyright (c) 2026 Renaud Toumazet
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

// Declares the ST-V serial EEPROM (AK93C45F) used to store board and game settings.

#pragma once

#include <array> // array
#include <saturnin/src/emulator_defs.h>

namespace saturnin::core {

// Emulates the AK93C45F serial EEPROM of the ST-V board : a 1 Kbit device organized as 64 words of
// 16 bits. It is wired to the SMPC peripheral ports (PDR1 drives its chip select, serial clock and
// data input lines, PDR2 returns its data output line), implements the 2-bit instruction set of the
// 93C45 family (READ, WRITE, ERASE and the EWEN / EWDS / WRAL / ERAL special instructions), and
// keeps its content in a file so that operator and game settings survive a restart.
class Eeprom {
  public:
    // Device characteristics.
    static constexpr u8  word_count{64};             // Number of words.
    static constexpr u8  word_bits{16};              // Number of bits per word.
    static constexpr u8  instruction_bits{2};        // Number of bits of an instruction.
    static constexpr u8  address_bits{6};            // Number of bits of an address.
    static constexpr u16 blank_word{0xFFFF};         // Content of an erased word.
    static constexpr u32 byte_size{word_count * 2U}; // Size in bytes of the whole content.

    // File holding the content of the chip, in the directory the emulator is run from.
    static constexpr auto file_name{"eeprom.bin"};

    // Line positions in the SMPC PDR1 register. Its bits 0 and 1 select the game of a multi-game
    // cartridge, the EEPROM data output line being read back on bit 0 of PDR2.
    static constexpr u8 chip_select_position{2};  // Chip select line.
    static constexpr u8 serial_clock_position{3}; // Serial clock line.
    static constexpr u8 data_in_position{4};      // Data input line.

    // Constructors / Destructors.
    Eeprom();
    Eeprom(const Eeprom&)                      = delete;
    Eeprom(Eeprom&&)                           = delete;
    auto operator=(const Eeprom&) & -> Eeprom& = delete;
    auto operator=(Eeprom&&) & -> Eeprom&      = delete;
    ~Eeprom()                                  = default;

    // Resets the serial interface, the content of the chip being kept.
    void reset();

    // Loads the content of the chip from its file, returns false if the file cannot be read.
    auto load() -> bool;

    // Writes the content of the chip to its file.
    auto save() const -> bool;

    // Applies a PDR1 value to the chip lines, returns true if the content of the chip has changed.
    auto writePort(u8 value) -> bool;

    // State of the data output line, high when the chip is deselected or not shifting out a word.
    [[nodiscard]] auto dataOut() const -> bool;

  private:
    // Values of the 2-bit instruction field.
    enum class Instruction : u8 {
        special = 0b00, // EWEN, EWDS, WRAL or ERAL depending on the following 2 bits.
        write   = 0b01, // WRITE
        read    = 0b10, // READ
        erase   = 0b11  // ERASE
    };

    // States of the serial interface.
    enum class State : u8 {
        idle,        // Waiting for a start bit.
        instruction, // Shifting in the instruction.
        address,     // Shifting in the address.
        data,        // Shifting in the data of a WRITE or WRAL instruction.
        read         // Shifting out the content of a word.
    };

    void shiftInBit();
    void onRisingEdge();
    void onFallingEdge();
    void onAddressComplete();
    void decodeSpecialInstruction();
    void endTransaction();
    void advanceRead();
    void eraseWord();
    void eraseAll();
    void resetInterface();

    std::array<u16, word_count> words_{}; // Content of the chip.

    bool chip_select_{false};  // State of the chip select line.
    bool serial_clock_{false}; // State of the serial clock line.
    bool data_in_{false};      // State of the data input line.

    State       state_{State::idle};                // State of the serial interface.
    Instruction instruction_{Instruction::special}; // Instruction being processed.
    u16         shift_register_{};                  // Bits shifted in, or word shifted out.
    u8          bit_count_{};                       // Number of bits processed in the current field.
    u8          address_{};                         // Word accessed by the current instruction.
    bool        write_enable_{false};               // True between EWEN and EWDS instructions.
    bool        is_write_all_{false};               // True when the data has to be written to every word.
    bool        is_dummy_bit_pending_{false};       // True until the leading 0 bit of a READ is output.
    bool        is_content_modified_{false};        // True if the content changed since the last port write.
};

} // namespace saturnin::core
