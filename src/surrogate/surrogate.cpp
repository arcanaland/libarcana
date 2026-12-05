// SPDX-FileCopyrightText: 2026 Adam Fidel
// SPDX-License-Identifier: MIT

#include <arcana/surrogate.hpp>

#include <toml++/toml.hpp>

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

// `#rrggbb`
constexpr std::size_t colour_length = 7;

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

// `#rrggbb`, lower case only
std::optional<rgb8> parse_colour(std::string_view text) noexcept
{
    if (text.size() != colour_length || text.front() != '#')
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

std::expected<std::vector<rgb8>, error> read_palette(toml::node const& value, fs::path const& path)
{
    auto const* entries = value.as_array();
    if (entries == nullptr)
        return failure(error_code::parse_error, path, "palette is not an array");

    std::vector<rgb8> palette;
    for (auto const& entry : *entries)
    {
        auto const* text = entry.as_string();
        if (text == nullptr)
            return failure(error_code::parse_error, path, "a palette entry is not a string");

        auto const colour = parse_colour(text->get());
        if (!colour)
            return failure(
                error_code::parse_error, path,
                std::format("palette entry '{}' is not #rrggbb in lower case", text->get())
            );

        palette.push_back(*colour);
    }

    return palette;
}

std::expected<std::vector<double>, error> read_weights(
    toml::node const& value, fs::path const& path
)
{
    auto const* entries = value.as_array();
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

// Reads one key into `into`
std::expected<void, error> read_key(
    std::string_view name, toml::node const& value, fs::path const& path, surrogate_file& into
)
{
    if (name == "palette")
        return read_palette(value, path)
            .transform([&](std::vector<rgb8> read) { into.palette = std::move(read); });

    if (name == "palette_weights")
        return read_weights(value, path)
            .transform([&](std::vector<double> read) { into.palette_weights = std::move(read); });

    if (name == "thumbhash")
    {
        auto const* text = value.as_string();
        if (text == nullptr)
            return failure(error_code::parse_error, path, "thumbhash is not a string");

        into.thumbhash = text->get();
        return {};
    }

    return failure(error_code::parse_error, path, std::format("unknown key '{}'", name));
}

}  // namespace

std::expected<surrogate_file, error> read_surrogate_file(fs::path const& path)
{
    auto const source = read_source(path);
    if (!source)
        return std::unexpected(source.error());

    auto parsed = toml::parse(*source, path.generic_string());
    if (!parsed)
        return failure(error_code::parse_error, path, parsed.error().description());

    surrogate_file result;
    for (auto const& [key, value] : parsed.table())
        if (auto read = read_key(key.str(), value, path, result); !read)
            return std::unexpected(std::move(read).error());

    return result;
}

}  // namespace arcana
