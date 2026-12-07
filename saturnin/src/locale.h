//
// locale.h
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

// Declares everything related to localization.

#pragma once

#include <memory>
#include <string>

// Forward declaration
namespace spiritless_po {
class Catalog;
}
namespace saturnin::core {

// Handles localization.
class Locale {
  public:
    // Constructors / Destructors
    // Locale()              = default;
    Locale(const Locale&)                      = delete;
    Locale(Locale&&)                           = delete;
    auto operator=(const Locale&) & -> Locale& = delete;
    auto operator=(Locale&&) & -> Locale&      = delete;
    ~Locale()                                  = default;

    // Gets the singleton instance.
    static auto getInstance() -> Locale&;

    // Initializes the locales.
    auto initialize(const std::string& country) -> bool;

    // Gets the catalog
    auto catalog() -> spiritless_po::Catalog*;

  private:
    // Default constructor.
    Locale() = default;

    std::unique_ptr<spiritless_po::Catalog> cat_; // Catalog of translated strings

}; // class Locale

// Translates the given string.
auto tr(const std::string& str) -> std::string;

}; // namespace saturnin::core
