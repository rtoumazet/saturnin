//
// aspi.h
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
//
// Declares the aspi class.

#pragma once

#include <Windows.h>
#include <string>
#include <vector>
#include <saturnin/src/emulator_defs.h>

namespace saturnin::cdrom {

// Forward declarations.
struct ScsiDriveInfo;
struct ScsiToc;

// Used to load "SendASPI32Command".
// typedef uint32_t(WINAPI* func)(LPSRB);

// Aspi class.
class Aspi {
  public:
    // Initialises this object.
    static auto initialize() -> bool;

    // Releases everything related to this object.
    static void shutdown();

    // Scans the bus.
    static auto scanBus() -> std::vector<ScsiDriveInfo>;

    // Reads sector(s).
    static auto readSector(const u32& fad, const s32& nb) -> std::string;

    // Reads the CD TOC.
    static auto readToc(const ScsiToc& toc_data) -> bool;

  private:
    static HINSTANCE hWnAspi32; // Handle to the wnaspi32 dll.

    // Inquiries the parameter drive.
    static void inquiry(ScsiDriveInfo& di);

    // Sets the time out.
    static void setTimeOut();

    // Resets the bus.
    static void resetBus();

    // Function pointer to GetAspi32SupportInfo.
    // static std::function<uint32_t(void)> pfGetAspi32SupportInfo;

    // Function pointer to SendAspi32Command.
    // static std::function<uint32_t(LPSRB)> pfSendAspi32Command;
};
} // namespace saturnin::cdrom
