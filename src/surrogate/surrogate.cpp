// SPDX-FileCopyrightText: 2026 Adam Fidel
// SPDX-License-Identifier: MIT

#include <arcana/surrogate.hpp>

#include <toml++/toml.hpp>

#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <format>
#include <fstream>
#include <optional>
#include <sstream>
#include <string>
#include <string_view>
#include <system_error>
#include <utility>
#include <vector>

namespace arcana
{

namespace
{

namespace fs = std::filesystem;

// #rrggbb
constexpr std::size_t color_length = 7;

std::unexpected<error> failure(error_code code, fs::path const& path, std::string_view what)
{
    return std::unexpected(
        error{.code = code, .message = std::format("{}: {}", path.generic_string(), what)}
    );
}

std::optional<std::uint8_t> lower_hex_digit(char c) noexcept
{
    constexpr std::string_view digits = "0123456789abcdef";

    auto const value = digits.find(c);
    if (value == std::string_view::npos)
        return std::nullopt;

    return static_cast<std::uint8_t>(value);
}

// parse a hex #rrggbb into struct
std::optional<rgb8> parse_color(std::string_view text) noexcept
{
    if (text.size() != color_length || text.front() != '#')
        return std::nullopt;

    std::array<std::uint8_t, 3> channels{};
    for (std::size_t i = 0; i < channels.size(); ++i)
    {
        auto const high = lower_hex_digit(text[1 + (2 * i)]);
        auto const low = lower_hex_digit(text[2 + (2 * i)]);
        if (!high || !low)
            return std::nullopt;

        channels.at(i) = static_cast<std::uint8_t>((*high << 4U) | *low);
    }

    return rgb8{.r = channels[0], .g = channels[1], .b = channels[2]};
}

bool is_weight(double value) noexcept
{
    return std::isfinite(value) && value > 0.0 && value <= 1.0;
}

std::expected<std::string, error> read_source(fs::path const& path)
{
    std::error_code ec;
    auto const status = fs::status(path, ec);
    if (status.type() == fs::file_type::not_found)
        return failure(error_code::not_found, path, "no such file");

    if (ec)
        return failure(error_code::io_error, path, ec.message());

    if (status.type() != fs::file_type::regular)
        return failure(error_code::io_error, path, "not a regular file");

    std::ifstream file{path, std::ios::binary};
    if (!file)
        return failure(error_code::io_error, path, "cannot be opened");

    std::ostringstream buffer;
    buffer << file.rdbuf();
    if (file.bad())
        return failure(error_code::io_error, path, "cannot be read");

    return std::move(buffer).str();
}

constexpr std::array<std::string_view, 3> known_keys{"palette", "palette_weights", "thumbhash"};

// Absent is empty
std::expected<std::vector<rgb8>, error> read_palette(toml::node const* value, fs::path const& path)
{
    if (value == nullptr)
        return {};

    auto const* entries = value->as_array();
    if (entries == nullptr)
        return failure(error_code::parse_error, path, "palette is not an array");

    std::vector<rgb8> palette;
    for (auto const& entry : *entries)
    {
        auto const* text = entry.as_string();
        if (text == nullptr)
            return failure(error_code::parse_error, path, "a palette entry is not a string");

        auto const color = parse_color(text->get());
        if (!color)
            return failure(
                error_code::parse_error, path,
                std::format("palette entry '{}' is not #rrggbb lower case", text->get())
            );

        palette.push_back(*color);
    }

    return palette;
}

// Absent is empty
std::expected<std::vector<double>, error> read_weights(
    toml::node const* value, fs::path const& path
)
{
    if (value == nullptr)
        return {};

    auto const* entries = value->as_array();
    if (entries == nullptr)
        return failure(error_code::parse_error, path, "palette_weights is not an array");

    std::vector<double> weights;
    for (auto const& entry : *entries)
    {
        auto const weight = entry.is_number() ? entry.value<double>() : std::nullopt;
        if (!weight)
            return failure(
                error_code::parse_error, path, "a palette_weights entry is not a number"
            );

        if (!is_weight(*weight))
            return failure(
                error_code::parse_error, path,
                std::format("palette weight {} is not in (0, 1]", *weight)
            );

        weights.push_back(*weight);
    }

    return weights;
}

std::expected<std::optional<std::string>, error> read_thumbhash(
    toml::node const* value, fs::path const& path
)
{
    if (value == nullptr)
        return std::nullopt;

    auto const* text = value->as_string();
    if (text == nullptr)
        return failure(error_code::parse_error, path, "thumbhash is not a string");

    return text->get();
}

std::expected<void, error> reject_unknown_keys(toml::table const& table, fs::path const& path)
{
    for (auto const& [key, _] : table)
        if (std::ranges::find(known_keys, key.str()) == known_keys.end())
            return failure(
                error_code::parse_error, path, std::format("unknown key '{}'", key.str())
            );

    return {};
}

}  // namespace

std::expected<surrogate_file, error> read_surrogate_file(fs::path const& path)
{
    // read the file
    auto const source = read_source(path);
    if (!source)
        return std::unexpected(source.error());

    // parse as toml
    auto parsed = toml::parse(*source, path.generic_string());
    if (!parsed)
        return failure(error_code::parse_error, path, parsed.error().description());

    // reject it if it has weird keys
    auto const& table = parsed.table();
    if (auto known = reject_unknown_keys(table, path); !known)
        return std::unexpected(std::move(known).error());

    // parse palette if provided
    auto palette = read_palette(table.get("palette"), path);
    if (!palette)
        return std::unexpected(std::move(palette).error());

    // parse weights if provided
    auto weights = read_weights(table.get("palette_weights"), path);
    if (!weights)
        return std::unexpected(std::move(weights).error());

    // parse thumbhash if provided
    auto thumbhash = read_thumbhash(table.get("thumbhash"), path);
    if (!thumbhash)
        return std::unexpected(std::move(thumbhash).error());

    return surrogate_file{
        .palette = std::move(*palette),
        .palette_weights = std::move(*weights),
        .thumbhash = std::move(*thumbhash),
    };
}

}  // namespace arcana
