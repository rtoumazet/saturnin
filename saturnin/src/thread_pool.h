//
// thread_pool.h
// Saturnin
//
// Copyright (c) 2022 Renaud Toumazet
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

// Declares the static ThreadPool class.

#pragma once
#include <BS_thread_pool.hpp> // thread_pool

namespace saturnin::core {

// Handles a pool of general purpose threads in the emulator. BS_thread_pool wrapper.
class ThreadPool {
  public:
    template<typename T>
    using multi_future = BS::multi_future<T>;

    // Constructors / Destructors
    ThreadPool()                                       = delete;
    ThreadPool(const ThreadPool&)                      = delete;
    ThreadPool(ThreadPool&&)                           = delete;
    auto operator=(const ThreadPool&) & -> ThreadPool& = delete;
    auto operator=(ThreadPool&&) & -> ThreadPool&      = delete;
    ~ThreadPool()                                      = delete;

    // Initializes a pool of thread for future usage in Saturnin.
    static auto initialize() -> bool;

    // Shuts down this and frees any resources it is using
    static void shutdown();

    // static BS::thread_pool pool_; // Pool of threads
    static BS::light_thread_pool pool_; // Pool of threads
};
}; // namespace saturnin::core
