//
// scu.h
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

// Declares everything related to the System Control Unit (SCU).

#pragma once

#include <array>  // array
#include <queue>  // priority_queue
#include <vector> // vector
#include <saturnin/src/emulator_defs.h>
#include <saturnin/src/interrupt_sources.h>
#include <saturnin/src/emulator_modules.h>

namespace is = saturnin::core::interrupt_source;

// Forward declarations
// namespace saturnin::sh2 {
// class Sh2;
// enum class Sh2Type;
//} // namespace saturnin::sh2
namespace saturnin::core {

// Forward declarations
// class Memory;
// class EmulatorContext;
constexpr auto indirect_dma_end_code = u32{0x80000000};
constexpr auto program_ram_size      = u16{256 * 32 * 4}; // 256 words of 32 bits.
constexpr auto data_ram_size         = u16{64 * 32 * 4};  // 64 words of 32 bits.
constexpr auto data_ram_number       = u8{4};             // Number of data RAM.

// DMA level.
enum class DmaLevel : uint8_t {
    level_0       = 0,  // Level 0 DMA.
    level_1       = 1,  // Level 1 DMA.
    level_2       = 2,  // Level 2 DMA.
    level_unknown = 255 // Unknown level.
};

// DMA status.
enum class DmaStatus : uint8_t { finished = 0, waiting_start_factor = 1, queued = 2, active = 3 };

// DMA bus.
enum class DmaBus { a_bus, b_bus, cpu_bus, dsp_bus, unknown_bus };

// Region of the SCU.
enum class ScuRegion {
    unknown,
    rom,
    smpc,
    backup_ram,
    work_ram_l,
    minit,
    sinit,
    a_bus_cs0,
    a_bus_cs1,
    a_bus_dummy,
    a_bus_cs2,
    sound,
    vdp1,
    vdp2,
    scu_register,
    work_ram_h
};

// Will hold configuration data for level 0-2 DMA transfers.
struct DmaConfiguration {
    DmaLevel                            dma_level;
    DmaStatus                           dma_status;
    u32                                 read_address;
    u32                                 write_address;
    u32                                 transfer_byte_number;
    ScuRegs::Dxad::ReadAddressAddValue  read_add_value;
    ScuRegs::Dxad::WriteAddressAddValue write_add_value;
    ScuRegs::Dxen::DmaEnable            dma_enable;
    ScuRegs::Dxen::DmaStarting          dma_starting;
    ScuRegs::Dxmd::DmaMode              dma_mode;
    ScuRegs::Dxmd::ReadAddressUpdate    read_address_update;
    ScuRegs::Dxmd::WriteAddressUpdate   write_address_update;
    ScuRegs::Dxmd::StartingFactorSelect starting_factor_select;
};

class Scu {
  public:
    // Constructors / Destructors
    Scu() = delete;
    explicit Scu(EmulatorContext* ec);
    Scu(const Scu&)                      = delete;
    Scu(Scu&&)                           = delete;
    auto operator=(const Scu&) & -> Scu& = delete;
    auto operator=(Scu&&) & -> Scu&      = delete;
    ~Scu()                               = default;

    // Resets the SCU registers and the DMA queue (power-on / reset button semantics).
    void reset();

    // Reads 32 bits of data from the specified address in the SCU memory space.
    [[nodiscard]] auto read32(u32 addr) const -> u32;

    // Writes 32 bits of data at the specified address in the SCU memory space.
    void write32(u32 addr, u32 data);

    // Executes the DMA operation.
    void executeDma(DmaConfiguration& dc);

    // Sets the interrupt in the Interrupt Status Register.
    void setInterruptStatusRegister(const Interrupt& i);

    // Resets the interrupt in the Interrupt Status Register.
    void resetInterruptStatusRegister(const Interrupt& i);

    // Generates an interrupt and sends it to the master SH2 if conditions are set.
    void generateInterrupt(const Interrupt& i);

    // Checks if the interrupt is masked in the SCU.
    auto isInterruptMasked(const Interrupt& i) -> bool;

    // Checks if the interrupt is currently executing.
    auto isInterruptExecuting(const Interrupt& i) -> bool;

    // Notifies the SCU that a DMA start factor has occured.
    void sendStartFactor(ScuRegs::Dxmd::StartingFactorSelect sfs);

    // Clears the interrupt flag in the Interrupt Status Register.
    void clearInterruptFlag(const Interrupt& i);

    // Gets timer 0 compare value
    auto getTimer0CompareValue() const -> u32;

    // Queries if Timer 1 is enabled.
    auto isTimer1Enabled() const -> bool;

    // Functions handling various interrupt events
    void onVblankIn();
    void onVblankOut();
    void onHblankIn();
    void onTimer0();

    void dmaTest();

    // Context objects accessors
    //[[nodiscard]] auto emulatorContext() const -> EmulatorContext*;
    //[[nodiscard]] auto memory() const -> Memory*;
  private:
    // Initializes the SCU registers.
    void initializeRegisters();

    // Configures the DMA transfer.
    auto configureDmaTransfer(DmaLevel level) -> DmaConfiguration;

    // Initializes the DMA transfer byte number part of DMA configuration.
    void initializeDmaTransferByteNumber(DmaConfiguration& dc) const;

    // Initializes the DMA mode part of DMA configuration.
    static void initializeDmaMode(DmaConfiguration& dc, const ScuRegs::DxmdType& reg);

    // Initializes the DMA enable part of DMA configuration.
    static void initializeDmaEnable(DmaConfiguration& dc, const ScuRegs::DxenType& reg);

    // Initializes the DMA address add part of DMA configuration.
    static void initializeDmaAddressAdd(DmaConfiguration& dc, const ScuRegs::DxadType& reg);

    // Initializes the DMA write address part of DMA configuration.
    static void initializeDmaWriteAddress(DmaConfiguration& dc, const ScuRegs::DxwType& reg);

    // Initializes the DMA read address part of DMA configuration.
    static void initializeDmaReadAddress(DmaConfiguration& dc, const ScuRegs::DxrType& reg);

    // Adds the DMA to the queue.
    void addDmaToQueue(const DmaConfiguration& dc);

    struct DmaCompare {
        auto operator()(const DmaConfiguration& dc1, const DmaConfiguration& dc2) const -> bool {
            return dc1.dma_status < dc2.dma_status;
        }
    };

    // Returns the DMA bus of the specified address.
    static auto getDmaBus(u32 address) -> DmaBus;

    // Returns the SCU region of the specified address.
    static auto getScuRegion(u32 address) -> ScuRegion;

    // Sends dma end interrupt of the current dma level.
    void sendDmaEndInterrupt(DmaLevel l);

    // Reset dma enable value for the current dma level.
    void resetDmaEnable(DmaConfiguration& dc) const;

    // Updates write address of the current dma level.
    void dmaUpdateWriteAddress(DmaLevel l, u32 data);

    // Sorts the DMA queue
    void dmaSort();

    // using DmaConfigurations = std::vector<DmaConfiguration>;
    // using DmaQueue          = std::priority_queue<DmaConfiguration, DmaConfigurations, DmaCompare>;
    using DmaQueue = std::vector<DmaConfiguration>;
    DmaQueue dma_queue_;

    void activateDma();

    EmulatorModules modules_;

    std::array<u8, program_ram_size>                           program_ram_; // DSP Program RAM.
    std::array<std::array<u8, data_ram_size>, data_ram_number> data_ram_;    // DSP Data RAM.

    ScuRegs regs_; // Scu memory registers.
};

} // namespace saturnin::core
