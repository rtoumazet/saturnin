//
// eeprom.cpp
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

#include <saturnin/src/pch.h>
#include <saturnin/src/eeprom.h>

namespace saturnin::core {

Eeprom::Eeprom() {
    words_.fill(blank_word);
    reset();
}

void Eeprom::reset() {
    chip_select_         = false;
    serial_clock_        = false;
    data_in_             = false;
    write_enable_        = false;
    is_content_modified_ = false;
    resetInterface();
}

auto Eeprom::load() -> bool {
    auto input_file = std::ifstream{file_name, std::ios::binary};
    if (!input_file) { return false; }

    // The content is stored as 16 bits words, least significant byte first.
    auto buffer = std::array<u8, byte_size>{};
    input_file.read(reinterpret_cast<char*>(buffer.data()), static_cast<std::streamsize>(buffer.size()));
    const auto is_complete = input_file.gcount() == static_cast<std::streamsize>(buffer.size());
    input_file.close();
    if (!is_complete) { return false; }

    for (auto i = 0U; i < word_count; ++i) {
        words_[i] = static_cast<u16>(buffer[2 * i] | (buffer[2 * i + 1] << 8));
    }

    return true;
}

auto Eeprom::save() const -> bool {
    auto buffer = std::array<u8, byte_size>{};
    for (auto i = 0U; i < word_count; ++i) {
        buffer[2 * i]     = static_cast<u8>(words_[i] & 0xFF);
        buffer[2 * i + 1] = static_cast<u8>(words_[i] >> 8);
    }

    auto output_file = std::ofstream{file_name, std::ios::binary | std::ios::trunc};
    if (!output_file) { return false; }

    output_file.write(reinterpret_cast<const char*>(buffer.data()), static_cast<std::streamsize>(buffer.size()));
    output_file.close();
    return output_file.good();
}

auto Eeprom::writePort(const u8 value) -> bool {
    const auto chip_select  = ((value >> chip_select_position) & 0x01) != 0;
    const auto serial_clock = ((value >> serial_clock_position) & 0x01) != 0;

    // The data line has to be stable before the clock edge it belongs to is processed.
    data_in_ = ((value >> data_in_position) & 0x01) != 0;

    if (chip_select != chip_select_) {
        chip_select_ = chip_select;
        if (!chip_select_) { endTransaction(); }
    }

    if (chip_select_) {
        // Input data is sampled on the rising edge, output data is shifted out on the falling edge
        // so that it is stable when the host samples it.
        if (serial_clock_ && !serial_clock) {
            onFallingEdge();
        } else if (!serial_clock_ && serial_clock) {
            onRisingEdge();
        }
    }

    serial_clock_ = serial_clock;

    const auto has_content_been_modified = is_content_modified_;
    is_content_modified_                 = false;
    return has_content_been_modified;
}

auto Eeprom::dataOut() const -> bool {
    if (!chip_select_ || (state_ != State::read)) { return true; }

    // A READ starts with a dummy 0 bit, the word content follows on the next clock cycles.
    if (is_dummy_bit_pending_) { return false; }

    return ((shift_register_ >> (word_bits - 1 - bit_count_)) & 0x01) != 0;
}

void Eeprom::shiftInBit() { shift_register_ = static_cast<u16>((shift_register_ << 1) | (data_in_ ? 1 : 0)); }

void Eeprom::onRisingEdge() {
    switch (state_) {
        case State::idle: {
            // The start bit of any transaction is a 1.
            if (!data_in_) { return; }
            shift_register_ = 0;
            bit_count_      = 0;
            state_          = State::instruction;
            return;
        }
        case State::instruction: {
            shiftInBit();
            if (++bit_count_ < instruction_bits) { return; }
            instruction_    = static_cast<Instruction>(shift_register_ & 0x03);
            shift_register_ = 0;
            bit_count_      = 0;
            state_          = State::address;
            return;
        }
        case State::address: {
            shiftInBit();
            if (++bit_count_ < address_bits) { return; }
            address_        = static_cast<u8>(shift_register_ & (word_count - 1));
            shift_register_ = 0;
            bit_count_      = 0;
            onAddressComplete();
            return;
        }
        case State::data: {
            // Clocks received once the word is complete are ignored, the data is written when the
            // chip select line goes low.
            if (bit_count_ == word_bits) { return; }
            shiftInBit();
            ++bit_count_;
            return;
        }
        case State::read: {
            // The data has already been shifted out on the falling edge.
            return;
        }
    }
}

void Eeprom::onAddressComplete() {
    switch (instruction_) {
        case Instruction::read: {
            shift_register_       = words_[address_];
            bit_count_            = 0;
            is_dummy_bit_pending_ = true;
            state_                = State::read;
            return;
        }
        case Instruction::write: {
            is_write_all_ = false;
            state_        = State::data;
            return;
        }
        case Instruction::erase: {
            eraseWord();
            state_ = State::idle;
            return;
        }
        case Instruction::special: {
            decodeSpecialInstruction();
            return;
        }
    }
}

void Eeprom::decodeSpecialInstruction() {
    // The 6 bits following a special instruction split in a 2-bit code and an unused field.
    switch (static_cast<u8>(address_ >> (address_bits - 2))) {
        case 0b00: {
            write_enable_ = false; // EWDS
            state_        = State::idle;
            return;
        }
        case 0b01: {
            // WRAL: the next 16 bits are written to every word.
            is_write_all_ = true;
            state_        = State::data;
            return;
        }
        case 0b10: {
            eraseAll();
            state_ = State::idle;
            return;
        }
        case 0b11: {
            write_enable_ = true; // EWEN
            state_        = State::idle;
            return;
        }
    }
}

void Eeprom::endTransaction() {
    if ((state_ == State::data) && (bit_count_ == word_bits) && write_enable_) {
        if (is_write_all_) {
            words_.fill(shift_register_);
        } else {
            words_[address_] = shift_register_;
        }
        is_content_modified_ = true;
    }

    resetInterface();
}

void Eeprom::onFallingEdge() {
    if (state_ == State::read) { advanceRead(); }
}

void Eeprom::advanceRead() {
    if (is_dummy_bit_pending_) {
        is_dummy_bit_pending_ = false;
        return;
    }

    if (bit_count_ == word_bits - 1) {
        // Reading continues with the next word, wrapping around at the end of the chip.
        address_        = static_cast<u8>((address_ + 1) % word_count);
        shift_register_ = words_[address_];
        bit_count_      = 0;
        return;
    }

    ++bit_count_;
}

void Eeprom::eraseWord() {
    if (!write_enable_) { return; }

    words_[address_]     = blank_word;
    is_content_modified_ = true;
}

void Eeprom::eraseAll() {
    if (!write_enable_) { return; }

    words_.fill(blank_word);
    is_content_modified_ = true;
}

void Eeprom::resetInterface() {
    state_                = State::idle;
    shift_register_       = 0;
    bit_count_            = 0;
    is_write_all_         = false;
    is_dummy_bit_pending_ = false;
}

} // namespace saturnin::core
