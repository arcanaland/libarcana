// SPDX-FileCopyrightText: 2026 Adam Fidel
// SPDX-License-Identifier: MIT

// Extracting a surrogate from RGBA pixels

#include "oklab.hpp"
#include "temp_dir.hpp"

#include <arcana/error.hpp>
#include <arcana/surrogate.hpp>

#include <catch2/catch_test_macros.hpp>
#include <catch2/generators/catch_generators.hpp>

#include <bit>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <fstream>
#include <functional>
#include <limits>
#include <span>
#include <string>
#include <utility>
#include <vector>

using arcana::default_max_colors;
using arcana::error_code;
using arcana::extract_options;
using arcana::max_num_colors;
using arcana::read_surrogate_file;
using arcana::rgb8;
using arcana::surrogate_file;
using arcana::detail::cube_root;
using arcana::detail::oklab;
using arcana::detail::srgb_to_linear_table;
using arcana::detail::to_oklab;
using arcana::detail::to_rgb8;
using arcana_test::temp_dir;

namespace
{

struct rgba8
{
    std::uint8_t r = 0;
    std::uint8_t g = 0;
    std::uint8_t b = 0;
    std::uint8_t a = 255;
};

struct image
{
    int width = 0;
    int height = 0;
    std::vector<std::byte> bytes;

    image(int w, int h, std::function<rgba8(int, int)> const& pixel) : width{w}, height{h}
    {
        bytes.reserve(static_cast<std::size_t>(w) * static_cast<std::size_t>(h) * 4);
        for (int y = 0; y < h; ++y)
            for (int x = 0; x < w; ++x)
            {
                auto const p = pixel(x, y);
                for (auto const channel : {p.r, p.g, p.b, p.a}) bytes.push_back(std::byte{channel});
            }
    }

    [[nodiscard]] std::expected<surrogate_file, arcana::error> extract(
        int max_colors = default_max_colors
    ) const
    {
        return surrogate_file::from_rgba(
            bytes, width, height, extract_options{.max_colors = max_colors}
        );
    }
};

image flat(int w, int h, rgba8 color)
{
    return {w, h, [color](int, int) { return color; }};
}

// Red, green, blue and white, clockwise from the top left
image quadrants(int w, int h)
{
    return {
        w, h, [w, h](int x, int y)
        {
            bool const right = x >= w / 2;
            if (y < h / 2)
                return right ? rgba8{.g = 255} : rgba8{.r = 255};
            return right ? rgba8{.r = 255, .g = 255, .b = 255} : rgba8{.b = 255};
        }
    };
}

constexpr rgb8 red{.r = 255};
constexpr rgb8 green{.g = 255};
constexpr rgb8 blue{.b = 255};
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

class splitmix64
{
  public:
    explicit splitmix64(std::uint64_t state) : state_{state} {}

    std::uint64_t next()
    {
        state_ += 0x9e37'79b9'7f4a'7c15;
        auto z = state_;
        z = (z ^ (z >> 30U)) * 0xbf58'476d'1ce4'e5b9;
        z = (z ^ (z >> 27U)) * 0x94d0'49bb'1331'11eb;
        return z ^ (z >> 31U);
    }

  private:
    std::uint64_t state_;
};

std::uint8_t ramp(int value, int span)
{
    return static_cast<std::uint8_t>(value * 255 / span);
}

// The golden images. python/tests and tools/check_wheel_import.py build the same ones.
image gradient()
{
    constexpr int w = 300;
    constexpr int h = 450;
    return {
        w, h, [](int x, int y)
        { return rgba8{.r = ramp(x, w - 1), .g = ramp(y, h - 1), .b = ramp(x + y, w + h - 2)}; }
    };
}

image vignette()
{
    constexpr int w = 300;
    constexpr int h = 450;
    return {
        w, h, [](int x, int y)
        {
            bool const corner = (x < 60 || x >= w - 60) && (y < 60 || y >= h - 60);
            return rgba8{
                .r = static_cast<std::uint8_t>(255 - ramp(x, w - 1)),
                .g = 128,
                .b = ramp(y, h - 1),
                .a = static_cast<std::uint8_t>(corner ? 0 : 200),
            };
        }
    };
}

image noise()
{
    splitmix64 random{42};
    return {
        300, 450, [&random](int, int)
        {
            auto const z = random.next();
            return rgba8{
                .r = static_cast<std::uint8_t>(z),
                .g = static_cast<std::uint8_t>(z >> 8U),
                .b = static_cast<std::uint8_t>(z >> 16U),
            };
        }
    };
}

// to_toml() without its version header
std::string body(surrogate_file const& surrogate)
{
    auto const text = surrogate.to_toml();
    REQUIRE(text.has_value());

    auto const newline = text->find('\n');
    REQUIRE(newline != std::string::npos);
    return text->substr(newline + 1);
}

}  // namespace

TEST_CASE("the transfer table matches the sRGB curve", "[surrogate][extract]")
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

TEST_CASE("the cube root is within an ulp", "[surrogate][extract]")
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

TEST_CASE("greys and the cube's corners round-trip through OKLab", "[surrogate][extract]")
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

TEST_CASE("OKLab values are exact", "[surrogate][extract]")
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

TEST_CASE("from_rgba refuses bad arguments", "[surrogate][extract]")
{
    std::vector<std::byte> const four(16);

    auto const refused = [](std::expected<surrogate_file, arcana::error> const& result)
    {
        REQUIRE_FALSE(result.has_value());
        CHECK(result.error().code == error_code::invalid_argument);
        CHECK_FALSE(result.error().message.empty());
    };

    refused(surrogate_file::from_rgba(four, 0, 4));
    refused(surrogate_file::from_rgba(four, 4, 0));
    refused(surrogate_file::from_rgba(four, -2, -2));
    refused(surrogate_file::from_rgba(four, 2, 3));
    refused(surrogate_file::from_rgba(four, 1, 3));
    refused(surrogate_file::from_rgba(std::span(four).first(15), 2, 2));
    refused(surrogate_file::from_rgba(four, 65536, 65536));
    refused(
        surrogate_file::from_rgba(
            four, std::numeric_limits<int>::max(), std::numeric_limits<int>::max()
        )
    );
    refused(surrogate_file::from_rgba(four, 2, 2, {.max_colors = 0}));
    refused(surrogate_file::from_rgba(four, 2, 2, {.max_colors = max_num_colors + 1}));

    CHECK(surrogate_file::from_rgba(four, 2, 2, {.max_colors = 1}).has_value());
    CHECK(surrogate_file::from_rgba(four, 2, 2, {.max_colors = max_num_colors}).has_value());
}

TEST_CASE("an image with no counted pixels is an empty surrogate", "[surrogate][extract]")
{
    auto const result = flat(40, 60, rgba8{.r = 255, .a = 0}).extract();
    REQUIRE(result.has_value());
    CHECK(*result == surrogate_file{});
    CHECK(body(*result).empty());

    auto const large = flat(400, 600, rgba8{.r = 255, .a = 127}).extract();
    REQUIRE(large.has_value());
    CHECK(*large == surrogate_file{});
}

TEST_CASE("one color is the whole palette", "[surrogate][extract]")
{
    auto const result = flat(7, 9, rgba8{.r = 0x12, .g = 0x34, .b = 0x56}).extract();
    REQUIRE(result.has_value());
    CHECK(result->palette == std::vector{rgb8{.r = 0x12, .g = 0x34, .b = 0x56}});
    CHECK(result->palette_weights == std::vector{1.0});
    CHECK_FALSE(result->thumbhash.has_value());
}

TEST_CASE("weights are shares of the counted pixels", "[surrogate][extract]")
{
    // A 3 : 1 split, the lighter color first in the image
    image const split{4, 4, [](int x, int) { return x == 0 ? rgba8{.b = 255} : rgba8{.r = 255}; }};
    auto const result = split.extract();
    REQUIRE(result.has_value());
    CHECK(result->palette == std::vector{red, blue});
    CHECK(result->palette_weights == std::vector{0.75, 0.25});
}

TEST_CASE("fewer colors than max_colors are each kept", "[surrogate][extract]")
{
    image const three{
        10, 10, [](int x, int y)
        {
            if (y < 5)
                return rgba8{.r = 0x80, .g = 0x40, .b = 0x20};
            return x < 8 ? rgba8{.r = 0x10, .g = 0x90, .b = 0x90} : rgba8{.r = 0xee, .g = 0xee};
        }
    };
    auto const result = three.extract();
    REQUIRE(result.has_value());
    CHECK(
        result->palette == std::vector{
                               rgb8{.r = 0x80, .g = 0x40, .b = 0x20},
                               rgb8{.r = 0x10, .g = 0x90, .b = 0x90},
                               rgb8{.r = 0xee, .g = 0xee},
                           }
    );
    CHECK(result->palette_weights == std::vector{0.5, 0.4, 0.1});
}

TEST_CASE("only alpha of 128 and above is counted", "[surrogate][extract]")
{
    image const masked{
        2, 2, [](int x, int y)
        {
            if (x == 0)
                return rgba8{.g = 255, .a = 128};
            return y == 0 ? rgba8{.r = 255, .a = 127} : rgba8{.b = 255, .a = 255};
        }
    };
    auto const result = masked.extract();
    REQUIRE(result.has_value());
    CHECK(result->palette == std::vector{green, blue});
    CHECK(result->palette_weights == std::vector{0.667, 0.333});
}

TEST_CASE("the downsampler bounds the longer side", "[surrogate][extract]")
{
    // 160 divides these, so no output pixel straddles a quadrant edge
    auto const [w, h] = GENERATE(std::pair{1000, 1600}, std::pair{1600, 1000});
    auto const result = quadrants(w, h).extract();
    REQUIRE(result.has_value());
    CHECK(result->palette == std::vector{blue, green, red, white});
    CHECK(result->palette_weights == std::vector{0.25, 0.25, 0.25, 0.25});
}

TEST_CASE("the downsampler covers every pixel once", "[surrogate][extract]")
{
    // 1000 x 1500 scales to 107 x 160. Column 53 covers source columns
    // [495, 504), so five left and four right pixels blend in each half.
    auto const [w, h] = GENERATE(std::pair{1000, 1500}, std::pair{1500, 1000});
    auto const result = quadrants(w, h).extract(16);
    REQUIRE(result.has_value());

    double weight_sum = 0.0;
    for (double const weight : result->palette_weights) weight_sum += weight;
    CHECK(result->palette.size() == 6);
    CHECK(std::abs(weight_sum - 1.002) < 1e-9);
}

TEST_CASE("every extracted surrogate writes and reads back equal", "[surrogate][extract]")
{
    auto const max_colors = GENERATE(1, 5, 16);
    std::vector<image> const images{
        flat(7, 9, rgba8{.r = 0x12, .g = 0x34, .b = 0x56}),
        flat(40, 60, rgba8{.a = 0}),
        quadrants(1000, 1500),
        quadrants(1600, 1000),
        gradient(),
        vignette(),
        noise(),
    };

    temp_dir const dir;
    auto const path = dir.path() / "card.toml";
    for (auto const& picture : images)
    {
        auto const result = picture.extract(max_colors);
        REQUIRE(result.has_value());
        CHECK(result->palette.size() <= static_cast<std::size_t>(max_colors));

        auto const text = result->to_toml();
        REQUIRE(text.has_value());
        std::ofstream{path, std::ios::binary | std::ios::trunc} << *text;

        auto const read = read_surrogate_file(path);
        REQUIRE(read.has_value());
        CHECK(*read == *result);
    }
}

TEST_CASE("the golden images extract to fixed text", "[surrogate][extract]")
{
    auto const gradient_result = gradient().extract();
    REQUIRE(gradient_result.has_value());
    CHECK(
        body(*gradient_result) ==
        "palette = [\"#c54a76\", \"#58866f\", \"#60d9a4\", \"#483034\", \"#d3c0c6\"]\n"
        "palette_weights = [0.236, 0.2, 0.199, 0.192, 0.172]\n"
    );

    auto const vignette_result = vignette().extract();
    REQUIRE(vignette_result.has_value());
    CHECK(
        body(*vignette_result) ==
        "palette = [\"#47814f\", \"#5381be\", \"#9f814d\", \"#bc81c9\", \"#e1816c\"]\n"
        "palette_weights = [0.254, 0.252, 0.183, 0.165, 0.145]\n"
    );

    auto const noise_result = noise().extract();
    REQUIRE(noise_result.has_value());
    CHECK(
        body(*noise_result) ==
        "palette = [\"#768c77\", \"#997f8e\", \"#707178\", \"#87a67c\", \"#815b8d\"]\n"
        "palette_weights = [0.252, 0.211, 0.207, 0.173, 0.157]\n"
    );
}
