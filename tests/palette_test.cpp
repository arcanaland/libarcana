// SPDX-FileCopyrightText: 2026 Adam Fidel
// SPDX-License-Identifier: MIT

// Color quantization: OKLab, the histogram, k-means

#include "histogram.hpp"
#include "kmeans.hpp"
#include "oklab.hpp"
#include "splitmix64.hpp"

#include <arcana/color.hpp>

#include <catch2/catch_test_macros.hpp>

#include <bit>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <limits>
#include <span>
#include <vector>

using arcana::rgb8;
using arcana::palette::cube_root;
using arcana::palette::histogram;
using arcana::palette::kmeans;
using arcana::palette::merge_by_color;
using arcana::palette::oklab;
using arcana::palette::rgba_view;
using arcana::palette::splitmix64;
using arcana::palette::srgb_to_linear_table;
using arcana::palette::swatch;
using arcana::palette::to_oklab;
using arcana::palette::to_rgb8;

namespace
{

constexpr rgb8 black{};
constexpr rgb8 red{.r = 255};
constexpr rgb8 white{.r = 255, .g = 255, .b = 255};

std::int64_t ulps(double lhs, double rhs)
{
    return std::bit_cast<std::int64_t>(lhs) - std::bit_cast<std::int64_t>(rhs);
}

// The cube root, correctly rounded to within an ulp
double reference_cube_root(double x)
{
    long double y = std::cbrt(x);
    long double const lx = x;
    y -= ((y * y * y) - lx) / (3.0L * y * y);
    return static_cast<double>(y);
}

// RGBA bytes for width * height pixels, row-major
struct pixels
{
    std::size_t width = 0;
    std::size_t height = 0;
    std::vector<std::byte> bytes;

    pixels(std::size_t w, std::size_t h, rgb8 fill, std::uint8_t alpha = 255) : width{w}, height{h}
    {
        for (std::size_t i = 0; i < w * h; ++i) set(i % w, i / w, fill, alpha);
    }

    void set(std::size_t x, std::size_t y, rgb8 color, std::uint8_t alpha = 255)
    {
        bytes.resize(width * height * 4);
        auto const at = ((y * width) + x) * 4;
        bytes[at] = std::byte{color.r};
        bytes[at + 1] = std::byte{color.g};
        bytes[at + 2] = std::byte{color.b};
        bytes[at + 3] = std::byte{alpha};
    }

    [[nodiscard]] std::vector<swatch> histogram(std::size_t max_side = 160) const
    {
        return ::histogram(
            rgba_view{.bytes = bytes, .width = width, .height = height},
            {.max_side = max_side, .min_alpha = std::byte{128}}
        );
    }
};

}  // namespace

TEST_CASE("the transfer table matches the sRGB curve", "[palette][oklab]")
{
    auto const& table = srgb_to_linear_table();
    for (int code = 0; code < 256; ++code)
    {
        long double const c = code / 255.0L;
        auto const expected =
            static_cast<double>(c <= 0.04045L ? c / 12.92L : std::pow((c + 0.055L) / 1.055L, 2.4L));

        INFO("code " << code);
        CHECK(std::abs(ulps(table[static_cast<std::size_t>(code)], expected)) <= 1);
    }
}

TEST_CASE("the cube root is within an ulp", "[palette][oklab]")
{
    CHECK(cube_root(0.0) == 0.0);
    CHECK(cube_root(0.125) == 0.5);
    CHECK(cube_root(1.0) == 1.0);

    for (int i = 1; i <= 4096; ++i)
    {
        double const x = i / 4096.0;
        INFO("x " << x);
        CHECK(std::abs(ulps(cube_root(x), reference_cube_root(x))) <= 1);
    }

    for (double const x : {1e-9, 3.1e-7, 1.5e-5, 0x1.0p-30, std::numeric_limits<double>::min()})
    {
        INFO("x " << x);
        CHECK(std::abs(ulps(cube_root(x), reference_cube_root(x))) <= 1);
    }
}

TEST_CASE("greys and the cube's corners round-trip through OKLab", "[palette][oklab]")
{
    for (int v = 0; v < 256; ++v)
    {
        auto const grey = static_cast<std::uint8_t>(v);
        rgb8 const color{.r = grey, .g = grey, .b = grey};
        CHECK(to_rgb8(to_oklab(color)) == color);
    }

    for (int corner = 0; corner < 8; ++corner)
    {
        rgb8 const color{
            .r = static_cast<std::uint8_t>((corner & 1) != 0 ? 255 : 0),
            .g = static_cast<std::uint8_t>((corner & 2) != 0 ? 255 : 0),
            .b = static_cast<std::uint8_t>((corner & 4) != 0 ? 255 : 0),
        };
        CHECK(to_rgb8(to_oklab(color)) == color);
    }
}

TEST_CASE("OKLab values are exact", "[palette][oklab]")
{
    CHECK(to_oklab(rgb8{}) == oklab{});
    CHECK(
        to_oklab(white) ==
        oklab{.l = 0x1.ffffffc7f02d2p-1, .a = 0x1.6408dp-34, .b = 0x1.402e309p-25}
    );
    CHECK(
        to_oklab(red) ==
        oklab{.l = 0x1.41835d725ff11p-1, .a = 0x1.cc85012adabf4p-3, .b = 0x1.01bbb44418e76p-3}
    );
}

TEST_CASE("splitmix64 draws the reference sequence", "[palette][random]")
{
    splitmix64 random{0};
    CHECK(random.next() == 0xe220'a839'7b1d'cdaf);
    CHECK(random.next() == 0x6e78'9e6a'a1b9'65f4);

    splitmix64 unit{0};
    CHECK(unit.next_unit() == static_cast<double>(0xe220'a839'7b1d'cdafULL >> 11U) * 0x1.0p-53);
}

TEST_CASE("merge_by_color sorts and sums duplicate colors", "[palette][histogram]")
{
    CHECK(
        merge_by_color(
            {{.color = white, .weight = 1},
             {.color = red, .weight = 2},
             {.color = white, .weight = 3}}
        ) == std::vector<swatch>{{.color = red, .weight = 2}, {.color = white, .weight = 4}}
    );
    CHECK(merge_by_color({}).empty());
}

TEST_CASE("a small image counts each pixel once", "[palette][histogram]")
{
    pixels image{2, 2, red};
    image.set(1, 1, white);
    image.set(0, 1, black, 127);

    CHECK(
        image.histogram() ==
        std::vector<swatch>{{.color = red, .weight = 2}, {.color = white, .weight = 1}}
    );
}

TEST_CASE("a large image is box-filtered to max_side", "[palette][histogram]")
{
    // 320 x 10 to 160 x 5: each output pixel averages a 2 x 2 block
    pixels image{320, 10, black};
    for (std::size_t y = 0; y < 10; ++y)
        for (std::size_t x = 0; x < 320; x += 2) image.set(x, y, rgb8{.r = 1});

    // (0 + 1 + 0 + 1 + 2) / 4 rounds half up to 1
    CHECK(image.histogram() == std::vector<swatch>{{.color = rgb8{.r = 1}, .weight = 3200}});
}

TEST_CASE("a filtered pixel weighs only its counted sources", "[palette][histogram]")
{
    pixels image{4, 1, red};
    image.set(1, 0, white, 0);

    CHECK(image.histogram(2) == std::vector<swatch>{{.color = red, .weight = 3}});
}

TEST_CASE("k-means of no colors is empty", "[palette][kmeans]")
{
    CHECK(kmeans({}, {.k = 3, .seed = 1, .max_iterations = 64}).empty());
}

TEST_CASE("k-means keeps each color when k covers them", "[palette][kmeans]")
{
    std::vector<swatch> const colors{
        {.color = black, .weight = 1}, {.color = red, .weight = 5}, {.color = white, .weight = 2}
    };

    // Heaviest first, then the rest as seeding drew them
    auto const clusters = kmeans(colors, {.k = 8, .seed = 1, .max_iterations = 64});
    REQUIRE(clusters.size() == 3);
    CHECK(clusters[0] == swatch{.color = red, .weight = 5});
    CHECK(merge_by_color(clusters) == colors);
}

TEST_CASE("k-means groups nearby colors", "[palette][kmeans]")
{
    std::vector<swatch> const colors{
        {.color = rgb8{.r = 0x00, .g = 0x00, .b = 0x00}, .weight = 3},
        {.color = rgb8{.r = 0x04, .g = 0x04, .b = 0x04}, .weight = 1},
        {.color = rgb8{.r = 0xf8, .g = 0xf8, .b = 0xf8}, .weight = 2},
        {.color = rgb8{.r = 0xff, .g = 0xff, .b = 0xff}, .weight = 2},
    };

    auto const clusters = kmeans(colors, {.k = 2, .seed = 1, .max_iterations = 64});
    REQUIRE(clusters.size() == 2);
    CHECK(clusters[0].weight == 4);
    CHECK(clusters[0].color.r < 0x10);
    CHECK(clusters[1].weight == 4);
    CHECK(clusters[1].color.r > 0xf0);
}

TEST_CASE("k-means of one cluster holds every weight", "[palette][kmeans]")
{
    std::vector<swatch> const colors{{.color = black, .weight = 7}, {.color = white, .weight = 9}};

    auto const clusters = kmeans(colors, {.k = 1, .seed = 1, .max_iterations = 64});
    REQUIRE(clusters.size() == 1);
    CHECK(clusters[0].weight == 16);
}
