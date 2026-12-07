//
// opcodes_generator.h
// Saturnin
//
// Copyright (c) 2023 Renaud Toumazet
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

// Functions to generate a file containing generated SH2 opcodes.

#pragma once

#include <string_view>
#include <initializer_list>

namespace saturnin::sh2 {

using GeneratedArray = std::array<std::array<std::array<std::array<bool, 0x10>, 0x10>, 0x10>, 0x10>;

// Values that represent function types.
// F: fixed data.
// R: M or N register.
// X: displacement or immediate data.
enum class FunctionType { ffff, ffxx, ffrx, fxxx, frxx, frff, frrx, frrf };

// Generates the SH2 opcodes to a file in order to be added to the compilation at a later
// time.
auto generateOpcodes() -> bool;

// Generates all the possible calls for the function of the specified type using template specialization.
template<FunctionType Type>
auto generateFunctions(std::string_view func_name, GeneratedArray& arr, const std::vector<int>& args) -> std::string;

// Generates the calls for functions identified as invalid opcodes.
auto generateBadOpcodes(GeneratedArray& arr) -> std::string;

}; // namespace saturnin::sh2
