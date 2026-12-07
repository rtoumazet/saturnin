//
// scsi.cpp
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
// Declares the Scsi class and various related structs.

#pragma once

#include <array>      // array
#include <functional> // function
#include <string>     // string
#include <Windows.h>
#include <saturnin/src/emulator_defs.h>

namespace saturnin::cdrom {

constexpr auto scsi_max_drives     = u8{10};  // Maximum number of drives checked on the host system.
constexpr auto scsi_max_toc_tracks = u8{100}; // Maximum number of tracks saved in the TOC

// SCSI COMMANDS
constexpr auto scsi_inquiry = u8{0x12}; // Inquiry (MANDATORY)

// SCSI drive infos.
struct ScsiDriveInfo {
    s8          path;
    s8          target;
    s8          lun;
    std::string name;   // Name of the current device after an inquiry.
    std::string letter; // filled with a drive letter in SPTI (ex: E:\), and a SCSI address in ASPI (ex: 0:2:0).
};

// SCSI structs

// Data from the track stored in the TOC.
struct ScsiTocTrack {
    u8                reserved;
    u8                adr_ctrl;
    u8                trackno;
    u8                reserved1;
    std::array<u8, 4> addr;
};

// TOC struct.
struct ScsiToc {
    std::array<u8, 2>                             size;
    u8                                            first;
    u8                                            last;
    std::array<ScsiTocTrack, scsi_max_toc_tracks> track;
};

// Scsi class.
class Scsi {
  public:
    // Returns a handle to the drive passed as parameter.
    static auto openDrive(wchar_t letter) -> HANDLE;

    // Fills the function pointers with Aspi functions.
    static void settingUpAspiFunctions();

    // Fills the function pointers with Spti functions.
    static void settingUpSptiFunctions();

    // Function pointers
    // Will hold the pointer to the Spti or Aspi functions
    static std::function<bool(void)>                            initialize;
    static std::function<std::vector<ScsiDriveInfo>(void)>      scanBus;
    static std::function<::std::string(const u32&, const s32&)> readSector;
    static std::function<void(void)>                            shutdown;
    static std::function<bool(ScsiToc& toc_data)>               readToc;
};

} // namespace saturnin::cdrom
