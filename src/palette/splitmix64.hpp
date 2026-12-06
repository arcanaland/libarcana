// SPDX-FileCopyrightText: 2026 Adam Fidel
// SPDX-License-Identifier: MIT

#pragma once

#include <cstdint>

namespace arcana::palette
{

// Specified exactly so every platform draws the same numbers, which <random>'s
// distributions do not promise
class splitmix64
{
  public:
    explicit constexpr splitmix64(std::uint64_t state) noexcept : state_{state} {}

    constexpr std::uint64_t next() noexcept
    {
        constexpr std::uint64_t increment = 0x9e37'79b9'7f4a'7c15;
        constexpr std::uint64_t first_multiplier = 0xbf58'476d'1ce4'e5b9;
        constexpr std::uint64_t second_multiplier = 0x94d0'49bb'1331'11eb;
        constexpr unsigned first_shift = 30;
        constexpr unsigned second_shift = 27;
        constexpr unsigned third_shift = 31;

        state_ += increment;
        auto bits = state_;
        bits = (bits ^ (bits >> first_shift)) * first_multiplier;
        bits = (bits ^ (bits >> second_shift)) * second_multiplier;
        return bits ^ (bits >> third_shift);
    }

    // In [0, 1), from the top 53 bits
    constexpr double next_unit() noexcept
    {
        constexpr unsigned mantissa_shift = 11;
        constexpr double mantissa_scale = 0x1.0p-53;

        return static_cast<double>(next() >> mantissa_shift) * mantissa_scale;
    }

  private:
    std::uint64_t state_;
};

}  // namespace arcana::palette
