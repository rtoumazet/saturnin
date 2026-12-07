//
// spti.h
// Saturnin
//
// Copyright (c) 2003 Renaud Toumazet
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
// Declares the spti class.

#pragma once

#include <string>
#include <vector>
#include <Windows.h>
#include <saturnin/src/emulator_defs.h>

namespace saturnin::cdrom {

// Forward declarations.
struct ScsiDriveInfo;
struct ScsiToc;

constexpr auto spti_timeout = u8{5}; // in seconds

// Spti class.
class Spti {
  public:
    // Initialises the SPTI context.
    static auto initialize() -> bool;

    // Releases the SPTI context.
    static void shutdown();

    // Scans the bus to get cdrom drives information.
    static auto scanBus() -> std::vector<ScsiDriveInfo>;

    // Reads sector(s).
    static auto readSector(const u32& fad, const s32& nb) -> std::string;

    // Reads one sector.
    static auto readOneSector(const u32& fad) -> std::string;

    // Inquiries the parameter drive.
    static void inquiry(const HANDLE& h, ScsiDriveInfo& di);

    // Fills the SCSI_Drive structure with the drive address.
    static void getAdapterAddress(const HANDLE& h, ScsiDriveInfo& di);

    // Reads the CD TOC.
    static auto readToc(ScsiToc& toc_data) -> bool;
};
} // namespace saturnin::cdrom
