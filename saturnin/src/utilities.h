//
// utilities.h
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

// Regroups various free functions utilities.

#pragma once

#include <algorithm>                    // count
#include <functional>                   // hash
#include <span>                         // span
#include <string>                       // string
#include <type_traits>                  // underlying_type_t
#include <vector>                       // vector
#include <saturnin/src/emulator_defs.h> // u8, u16, u32
#include <fmt/format.h>

namespace saturnin::utilities {

// String to vector.
auto stringToVector(const std::string& source, u32 reserved_size) -> std::vector<char>;

// Returns a std::string corresponding to GetLastError() value.
auto getLastErrorMessage() -> std::string;

// Converts an enumeration to the underlying value.
template<typename E>
constexpr auto toUnderlying(E e) noexcept {
    return static_cast<std::underlying_type_t<E>>(e);
}

template<typename E, class T>
constexpr auto toEnum(T t) noexcept {
    return static_cast<E>(static_cast<std::underlying_type_t<E>>(t));
}

// Gets the key from its value in a 1<->1 map.
template<typename M, typename V>
auto getKeyFromValue(const M& map, const V find_value) {
    return std::ranges::find_if(map, [find_value](const typename M::value_type& p) { return p.second == find_value; });
}

// Explodes the string based on the delimiter.
auto explode(std::string const& s, char delim) -> std::vector<std::string>;

// Converts a number to BCD.
auto dec2bcd(u16 dec) -> u32;

// Hash combine
// Usage :
// std::size_t h=0;
// hashCombine(h, obj1, obj2, obj3);
template<typename T, typename... Rest>
void hashCombine(std::size_t& seed, const T& v, Rest... rest) {
    std::hash<T> hasher;
    seed ^= hasher(v) + 0x9e3779b9 + (seed << 6) + (seed >> 2);
    (hashCombine(seed, rest), ...);
};

// Swap endianness
template<typename T>
inline auto swapEndianness(T value) -> T;

// Swaps endianness, 16 bits specialization.
template<>
inline auto swapEndianness<u16>(u16 value) -> u16 {
    return static_cast<u16>((value >> 8) | (value << 8));
}

// Swaps endianness, 32 bits specialization.
template<>
inline u32 swapEndianness<u32>(u32 value) {
    return static_cast<u32>(swapEndianness<u16>(static_cast<u16>(value)) << 16) | swapEndianness<u16>(value >> 16);
}

// Swaps words in a long.
inline u32 swapWords(const u32 param) { return (param & 0xFFFF0000) >> 16 | (param & 0x0000FFFF) << 16; }

// Formats args according to specifications in str and returns the result as a string.
// Raw wrapper over fmt::format.
template<typename... T>
auto format(std::string_view str, T&&... args) -> std::string {
    return fmt::format(fmt::runtime(str), std::forward<T>(args)...);
}

// Checks if a value is inside a range.
// Ex: if (range<0x10000, 0x1FFFFF>::contains(age)) { ... }
template<AddressRange addr>
struct Range {
    static bool contains(u32 i) { return addr.start <= i && i <= addr.end; }
};

// Reads 4 contiguous u8 array elements as 32 bits data.
inline auto readAs32(const std::span<const u8> span) -> u32 { return span[0] << 24 | span[1] << 16 | span[2] << 8 | span[3]; };

// Reads 2 contiguous u8 array elements as 16 bits data.
inline auto readAs16(const std::span<const u8> span) -> u16 { return span[0] << 8 | span[1]; };

// Generic sign extension.
// int r = signExtend<signed int,9>(x);  // sign extend 9 bit number x to r
template<typename T, unsigned B>
inline T signExtend(const T x) {
    struct {
        T x : B;
    } s;
    return s.x = x;
}

} // namespace saturnin::utilities
