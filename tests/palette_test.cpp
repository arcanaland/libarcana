// SPDX-FileCopyrightText: 2026 Adam Fidel
// SPDX-License-Identifier: MIT

// Color quantization: OKLab, the histogram, k-means

#include "histogram.hpp"
#include "kmeans.hpp"
#include "oklab.hpp"
#include "splitmix64.hpp"

#include <arcana/color.hpp>

#include <catch2/catch_test_macros.hpp>

#include <cmath>
#include <cstddef>
#include <cstdint>
#include <span>
#include <vector>

using arcana::rgb8;
using arcana::palette::histogram;
using arcana::palette::kmeans;
using arcana::palette::linear_to_srgb;
using arcana::palette::merge_by_color;
using arcana::palette::oklab;
using arcana::palette::rgba_view;
using arcana::palette::splitmix64;
using arcana::palette::srgb_to_linear;
using arcana::palette::swatch;
using arcana::palette::to_oklab;
using arcana::palette::to_rgb8;

namespace
{

constexpr rgb8 black{};
constexpr rgb8 red{.r = 255};
constexpr rgb8 white{.r = 255, .g = 255, .b = 255};

bool near(oklab const& lhs, oklab const& rhs)
{
    constexpr double tolerance = 1e-9;
    return std::abs(lhs.l - rhs.l) < tolerance && std::abs(lhs.a - rhs.a) < tolerance &&
           std::abs(lhs.b - rhs.b) < tolerance;
}

// RGBA bytes for width * height pixels, row-major
struct pixels
{
    std::size_t width = 0;
    std::size_t height = 0;
    std::vector<std::byte> bytes;

    pixels(std::size_t w, std::size_t h, rgb8 fill, std::uint8_t alpha = 255) : width{w}, height{h}
    {
        for (std::size_t i = 0; i < w * h; ++i)
            set(i % w, i / w, fill, alpha);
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

TEST_CASE("the sRGB curve round-trips every code", "[palette][oklab]")
{
    CHECK(srgb_to_linear(0) == 0.0);
    CHECK(srgb_to_linear(255) == 1.0);

    for (int code = 0; code < 256; ++code)
    {
        INFO("code " << code);
        auto const c = static_cast<std::uint8_t>(code);
        CHECK(linear_to_srgb(srgb_to_linear(c)) == c);
    }

    CHECK(linear_to_srgb(-0.5) == 0);
    CHECK(linear_to_srgb(1.5) == 255);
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

TEST_CASE("OKLab matches the published values", "[palette][oklab]")
{
    CHECK(near(to_oklab(rgb8{}), oklab{}));
    CHECK(near(to_oklab(white), oklab{.l = 0.9999999935, .a = 8.09e-11, .b = 3.73e-8}));
    CHECK(near(to_oklab(red), oklab{.l = 0.6279553606, .a = 0.2248630611, .b = 0.1258462985}));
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
        for (std::size_t x = 0; x < 320; x += 2)
            image.set(x, y, rgb8{.r = 1});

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
