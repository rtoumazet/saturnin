//
// sh2.h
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

// Declares the sh2 class.

#pragma once

#include <array>      // array
#include <functional> // function
#include <mutex>      // mutex
#include <vector>     // vector
#include <saturnin/src/emulator_defs.h>
#include <saturnin/src/emulator_modules.h>
#include <saturnin/src/log.h>
#include <saturnin/src/memory.h>
#include <saturnin/src/sh2/sh2_registers.h>
#include <saturnin/src/sh2/fast_interpreter/sh2_opcodes.h>
#include <saturnin/src/sh2/basic_interpreter/sh2_instructions.h>
#include <saturnin/src/sh2/sh2_disasm_link.h>

// Forward declarations
// namespace saturnin::core {
// class Config;
// class EmulatorContext;
// class EmulatorModules;
// class Scu;
// struct Interrupt;
//} // namespace saturnin::core
namespace saturnin::sh2 {

using ExecuteFunc = void(Sh2&);

using saturnin::core::EmulatorContext;
using saturnin::core::EmulatorModules;
using saturnin::core::Interrupt;
using saturnin::core::Log;
using saturnin::core::Logger;
// using saturnin::core::Memory;
using saturnin::core::Scu;

using saturnin::core::rawRead;
using saturnin::core::rawWrite;

constexpr auto max_interrupt_number     = u8{10};
constexpr auto max_interrupt_level      = u8{16};
constexpr auto general_registers_number = u8{16};
constexpr auto sp_register_index        = u8{0xF};
constexpr auto cache_address_size       = u16{0x400};
constexpr auto cache_data_size          = u16{0x1000};
constexpr auto io_registers_size        = u16{0x200};

constexpr auto sh2_memory_mask    = u32{0x1FF};
constexpr auto cache_lines_number = u8{32};

constexpr auto frt_clock_divisor_8        = u8{8};
constexpr auto frt_clock_divisor_32       = u8{32};
constexpr auto frt_clock_divisor_128      = u8{128};
constexpr auto frt_clock_divisor_mask_8   = u8{0b00000111};
constexpr auto frt_clock_divisor_mask_32  = u8{0b00011111};
constexpr auto frt_clock_divisor_mask_128 = u8{0b01111111};

constexpr auto breakpoints_number = u8{5};

constexpr auto ignored_delay_slot_address = u32{0x20000202};

enum class Sh2Core { basic_interpreter, fast_interpreter };

// Type of SH2 CPU.
enum class Sh2Type {
    unknown, // Unknown SH2 type.
    master,  // Master SH2.
    slave    // Slave SH2.
};

// Values that represent SH2 internal registers.
enum class Sh2Register { pc, pr, macl, mach, vbr, gbr, sr, r0, r1, r2, r3, r4, r5, r6, r7, r8, r9, r10, r11, r12, r13, r14, r15 };

// DMA channel.
enum class DmaChannel {
    channel_unknown, // Unknown channel DMA.
    channel_0,       // Channel 0 DMA.
    channel_1,       // Channel 1 DMA.
};

// Indicates the priority order for the next DMA transfer.
enum class DmaNextTransferPriority {
    channel_0_first, // Channel 0 will come first, then channel 1.
    channel_1_first  // Channel 1 will come first, then channel 0.

};

// SH2 DMA Configuration.
struct Sh2DmaConfiguration {
    DmaChannel              channel;
    u32                     counter;
    u32                     source;
    u32                     destination;
    Sh2Regs::Dmac::ChcrType chcr;
    Sh2Regs::Dmac::DrcrType drcr;
    Interrupt               interrupt{is::undefined};
};

// A callstack item.
struct CallstackItem {
    u32 call_address;
    u32 return_address;

    CallstackItem(u32 c, u32 r) : call_address(c), return_address(r) {}
};

// Encapsulates Sh2 processor and related methods.
class Sh2 {
  public:
    // Constructors / Destructors
    Sh2() = delete;
    Sh2(Sh2Type st, EmulatorContext* ec);
    Sh2(const Sh2&)                      = delete;
    Sh2(Sh2&&)                           = delete;
    auto operator=(const Sh2&) & -> Sh2& = delete;
    auto operator=(Sh2&&) & -> Sh2&      = delete;
    ~Sh2()                               = default;

    // Read interface for the registers area.
    template<typename T>
    auto readRegisters(const u32 addr) -> T {
        return rawRead<T>(this->io_registers_, addr & sh2_memory_mask);
    }
    // 8 bits specialization
    template<>
    auto readRegisters<u8>(const u32 addr) -> u8 {
        return readRegisters8(addr);
    }
    // 16 bits specialization
    template<>
    auto readRegisters<u16>(const u32 addr) -> u16 {
        return readRegisters16(addr);
    }
    // 32 bits specialization
    template<>
    auto readRegisters<u32>(const u32 addr) -> u32 {
        return readRegisters32(addr);
    }

    // Write interface for the registers area.
    template<typename T>
    void writeRegisters(const u32 addr, const T data) {
        rawWrite<T>(io_registers_, addr & sh2_memory_mask, data);
    }

    // 8 bits specialization
    template<>
    void writeRegisters<u8>(const u32 addr, const u8 data) {
        writeRegisters8(addr, data);
    }

    // 16 bits specialization
    template<>
    void writeRegisters<u16>(const u32 addr, const u16 data) {
        writeRegisters16(addr, data);
    }

    // 32 bits specialization
    template<>
    void writeRegisters<u32>(const u32 addr, const u32 data) {
        writeRegisters32(addr, data);
    }

    // Cache purge area generic write.
    template<typename T>
    void writeCachePurgeArea([[maybe_unused]] const u32 addr, [[maybe_unused]] const T data) {
        constexpr auto bits_number = u8{8};
        Log::warning(Logger::sh2, core::tr("{}bits write to the cache purge area !"), sizeof(T) * bits_number);
    }

    // 32 bits specialization
    template<>
    void writeCachePurgeArea<u32>(const u32 addr, [[maybe_unused]] const u32 data) {
        write32CachePurgeArea(addr, data);
    }

    // Cache purge area write
    void write32CachePurgeArea(const u32 addr, const u32 data) const;

    // Read interface for cache addresses.
    template<typename T>
    [[nodiscard]] auto readCacheAddresses(const u32 addr) const -> T {
        return rawRead<T>(cache_addresses_, addr & 0x3FF);
    }

    // Write  interface for cache addresses.
    template<typename T>
    void writeCacheAddresses(const u32 addr, const T data) {
        rawWrite<T>(cache_addresses_, addr & 0x3FF, data);
    }

    // Read interface for cache data.
    template<typename T>
    [[nodiscard]] auto readCacheData(const u32 addr) const -> T {
        return rawRead<T>(cache_data_, addr & 0xFFF);
    }

    // Write interface for cache data.
    template<typename T>
    void writeCacheData(const u32 addr, const T data) {
        rawWrite<T>(cache_data_, addr & 0xFFF, data);
    }

    // Sends an interrupt to the sh2.
    void sendInterrupt(const core::Interrupt& i);

    // Sends the interrupt capture signal.
    void sendInterruptCaptureSignal();

    // Runs the SH2.
    auto run() -> u8;

    // Initializes the values of general registers.
    void powerOnReset();

    // Gets the register
    [[nodiscard]] auto getRegister(Sh2Register reg) const -> u32;

    // Unmapped access.
    template<typename T>
    static void unmappedAccess(const u32 addr, const T data) {
        Log::warning(Logger::sh2, "Unmapped write access : address :{:#0x} data:{:#0x}", addr, data);
    }

    static void unmappedAccess(const u32 addr) { Log::warning(Logger::sh2, "Unmapped read access : address :{:#0x}", addr); }

    // Adds an item to the callstack.
    void addToCallstack(u32 call_addr, u32 return_addr);

    // Pops the last added item from callstack.
    void popFromCallstack();

    // Returns the callstack of the CPU
    [[nodiscard]] auto callstack() -> std::vector<CallstackItem>;

    // Accessors
    void               breakpoint(const u8 index, const u32 addr) { breakpoints_[index] = addr; };
    [[nodiscard]] auto breakpoint(const u8 index) const -> u32 { return breakpoints_[index]; };
    void               debugReturnAddress(const u32 addr) { debug_return_address_ = addr; };
    [[nodiscard]] auto debugReturnAddress() const -> u32 { return debug_return_address_; };
    [[nodiscard]] auto sh2Type() const -> Sh2Type { return sh2_type_; };
    void               isCurrentOpcodeSubroutineCall(bool is_call) { is_current_opcode_subroutine_call_ = is_call; };
    [[nodiscard]] auto isCurrentOpcodeSubroutineCall() const -> bool { return is_current_opcode_subroutine_call_; };

    // Sets the start address of the binary file.
    void setBinaryFileStartAddress(const u32 val);

    static void initializeDisasmLut();

    static auto disasm(u32 pc, u16 opcode) -> std::string;

    inline static std::function<ExecuteFunc> execute{};

    EmulatorModules modules_; // Modules of the emulator

  private:
    // Reads from the registers area.
    auto readRegisters8(u32 addr) const -> u8;

    // Reads from the registers area.
    auto readRegisters16(u32 addr) const -> u16;

    // Reads from the registers area.
    auto readRegisters32(u32 addr) const -> u32;

    // Writes to the registers area.
    void writeRegisters8(u32 addr, u8 data);

    // Writes to the registers area.
    void writeRegisters16(u32 addr, u16 data);

    // Writes to the registers area.
    void writeRegisters32(u32 addr, u32 data);

    // cache purge : all the cache address valid bits and LRU information are initialized to 0 (in 2 ways and 4 ways
    // mode)
    void purgeCache();

    // Initializes the values of onchip registers.
    void initializeOnChipRegisters();

    // Starts the execution of the 32 bits by 32bits division operation.
    void start32bitsDivision();

    // Starts the execution of the 64bits by 32 bits division operation.
    void start64bitsDivision();

    // Executes the DMA operation.
    void executeDma();

    // Checks if the DMA channel start conditions are satisfied.
    auto dmaStartConditionsAreSatisfied(DmaChannel dc) const -> bool;

    // Returns a struct configured for the DMA channel passed as parameter.
    auto configureDmaTransfer(DmaChannel dc) const -> Sh2DmaConfiguration;

    // Executes the DMA on the channel specified by the configuration.
    void executeDmaOnChannel(Sh2DmaConfiguration& conf);

    // Resets the SH2 and enters in the reset state.
    void reset();

    // Runs the interrupt controller.
    void runInterruptController();

    // Executes the division unit for the specified number of cycles.
    void runDivisionUnit(u8 cycles_to_run);

    // Executes the free running timer for the specified number of cycles.
    void runFreeRunningTimer(u8 cycles_to_run);

    friend struct basic_interpreter::BasicInterpreter;
    friend struct fast_interpreter::FastInterpreter;

    std::array<u8, cache_address_size>   cache_addresses_; // Cache addresses (1KB).
    std::array<u8, cache_data_size>      cache_data_;      // Cache data (4KB).
    std::array<u8, io_registers_size>    io_registers_;    // I/O registers (512B).
    Sh2Type                              sh2_type_;        // Type of the SH2.
    std::map<const Sh2Type, const char*> sh2_type_name_ = {
        {Sh2Type::master, "Master"},
        {Sh2Type::slave,  "Slave" }
    }; // Name of the SH2 type, used for logging.

    // Processor registers
    Sh2Regs                                   regs_;
    u32                                       pc_;   // Program Counter
    u32                                       pr_;   // Procedure Register
    u32                                       macl_; // Multiply and ACummulate register Low (0x48)
    u32                                       mach_; // Multiply and ACummulate register High (0x4C)
    u32                                       vbr_;  // Vector Base Register (0x50)
    u32                                       gbr_;  // Global Base Register (0x54)
    std::array<u32, general_registers_number> r_;    // General registers, last one is the stack pointer (SP) (0x5C)

    u8   cycles_elapsed_;                    // CPU cycles used by the last instruction.
    u16  current_opcode_;                    // Opcode to be executed.
    bool is_current_opcode_subroutine_call_; // True if is current opcode is asubroutine call, false if not.

    bool is_binary_file_loaded_{false}; // True if a binary file has been loaded.
    u32  binary_file_start_address_{};  // Start address of the binary file if any.

    std::mutex sh2_mutex_; // Handles class data when accessed from another thread.

    // Interrupt management
    std::list<Interrupt>                  pending_interrupts_ = {}; // List of pending interrupts.
    bool                                  is_interrupted_{};        // True if this sh2 is interrupted.
    std::array<bool, max_interrupt_level> is_level_interrupted_{};  // Determines if any given level is already interrupted.
    Interrupt                             current_interrupt_{is::undefined}; // Interrupt in execution
    std::vector<Interrupt>                interrupt_stack_ = {};    // Stack of nested interrupts in execution.

    // DMAC (Direct Memory Access Controller)
    DmaNextTransferPriority dmac_next_transfer_priority_{DmaNextTransferPriority::channel_0_first};

    // DIVU (Division unit)
    bool divu_is_running_{};        // True when division unit is in operation
    bool divu_opcode_is_stalled_{}; // True when a division unit register is accessed while the division unit is running ... in
                                    // < that case the access postponed until the needed cycles to complete the operation are
                                    // < spent.
    u8  divu_remaining_cycles_{};   // Remaining cycles to end current division
    s32 divu_quot_{};               // Quotient of the division
    s32 divu_rem_{};                // Remainder of the division

    // FRT (Free Running Timer)
    u32  frt_elapsed_cycles_{}; // Elapsed FRT cycles.
    u8   frt_clock_divisor_{};  // FRT clock divisor.
    u8   frt_mask_{};           // FRT mask.
    bool frt_current_ocr_{};    // Current Output Compare Register.

    std::vector<CallstackItem>          callstack_;            // Callstack of the processor
    u32                                 debug_return_address_; // The debug return address used with step_over / step_out.
    std::array<u32, breakpoints_number> breakpoints_;          // Breakpoints on current CPU program counter.

    bool is_nmi_registered_{false}; // True if a Non Maskable Interrupt is registered

    inline static std::array<DisasmType, opcodes_lut_size>
        opcodes_disasm_lut_; // The opcodes disasm LUT, used for instruction fast fetching
};

// Sets up data needed by the current Sh2 core.
bool sh2CoreSetup(core::Config* config);

// clang-format on
} // namespace saturnin::sh2
