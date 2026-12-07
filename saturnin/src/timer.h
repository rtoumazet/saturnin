//
// timer.h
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

// Declares the timer class used to measure execution time.

#pragma once

#include <chrono>

namespace saturnin::core {

class Timer {
  public:
    // Starts the internal counter.
    void start();

    // Stops the internal counter and save the elapsed time.
    void stop();

    // Returns elapsed time in micros.
    [[nodiscard]] auto micros() const -> std::chrono::microseconds::rep;

    // Returns elapsed time in ms.
    [[nodiscard]] auto ms() const -> std::chrono::milliseconds::rep;

  private:
    std::chrono::time_point<std::chrono::steady_clock> start_time_{};
    std::chrono::duration<double>                      elapsed_time_{};
};
} // namespace saturnin::core
