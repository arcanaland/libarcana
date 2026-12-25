// SPDX-FileCopyrightText: 2026 Adam Fidel
// SPDX-License-Identifier: MIT

#include "oklab.hpp"

#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <cstdint>

namespace arcana::palette
{

namespace
{

// The sRGB transfer function IEC 61966-2-1
constexpr double max_code = 255.0;
constexpr double encoded_threshold = 0.04045;
constexpr double linear_threshold = 0.0031308;
constexpr double toe_slope = 12.92;
constexpr double offset = 0.055;
constexpr double gamma = 2.4;

using vec3 = std::array<double, 3>;
using mat3 = std::array<vec3, 3>;

// https://en.wikipedia.org/wiki/Oklab_color_space#Conversion_from_sRGB
constexpr mat3 linear_to_lms{{
    {0.4122214708, 0.5363325363, 0.0514459929},
    {0.2119034982, 0.6806995451, 0.1073969566},
    {0.0883024619, 0.2817188376, 0.6299787005},
}};

// https://en.wikipedia.org/wiki/Oklab_color_space#Conversion_from_CIE_XYZ
constexpr mat3 lms_to_lab{{
    {0.2104542553, 0.7936177850, -0.0040720468},
    {1.9779984951, -2.4285922050, 0.4505937099},
    {0.0259040371, 0.7827717662, -0.8086757660},
}};

constexpr mat3 lab_to_lms{{
    {1.0, 0.3963377774, 0.2158037573},
    {1.0, -0.1055613458, -0.0638541728},
    {1.0, -0.0894841775, -1.2914855480},
}};

constexpr mat3 lms_to_linear{{
    {4.0767416621, -3.3077115913, 0.2309699292},
    {-1.2684380046, 2.6097574011, -0.3413193965},
    {-0.0041960863, -0.7034186147, 1.7076147010},
}};

vec3 times(mat3 const& matrix, vec3 const& vector) noexcept
{
    vec3 result{};
    for (std::size_t row = 0; row < 3; ++row)
        result[row] = (matrix[row][0] * vector[0]) + (matrix[row][1] * vector[1]) +
                      (matrix[row][2] * vector[2]);

    return result;
}

// sRGB code to linear light in [0, 1]
double srgb_to_linear(std::uint8_t code) noexcept
{
    double const encoded = code / max_code;
    if (encoded <= encoded_threshold)
        return encoded / toe_slope;

    return std::pow((encoded + offset) / (1.0 + offset), gamma);
}

// Nearest sRGB code to a linear value
std::uint8_t linear_to_srgb(double linear) noexcept
{
    linear = std::clamp(linear, 0.0, 1.0);
    double const encoded = linear <= linear_threshold
                               ? linear * toe_slope
                               : ((1.0 + offset) * std::pow(linear, 1.0 / gamma)) - offset;

    return static_cast<std::uint8_t>(std::lround(encoded * max_code));
}

}  // namespace

oklab oklab::from_rgb8(rgb8 color) noexcept
{
    vec3 lms = times(
        linear_to_lms, {srgb_to_linear(color.r), srgb_to_linear(color.g), srgb_to_linear(color.b)}
    );

    for (auto& channel : lms)
        channel = std::cbrt(channel);

    auto const lab = times(lms_to_lab, lms);
    return oklab{.l = lab[0], .a = lab[1], .b = lab[2]};
}

rgb8 oklab::to_rgb8() const noexcept
{
    auto lms = times(lab_to_lms, {l, a, b});
    for (auto& channel : lms)
        channel = channel * channel * channel;

    auto const linear = times(lms_to_linear, lms);
    return rgb8{
        .r = linear_to_srgb(linear[0]),
        .g = linear_to_srgb(linear[1]),
        .b = linear_to_srgb(linear[2]),
    };
}

}  // namespace arcana::palette
