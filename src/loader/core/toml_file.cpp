// SPDX-FileCopyrightText: 2026 Adam Fidel
// SPDX-License-Identifier: MIT

#include "toml_file.hpp"

#include <utf8_path.hpp>

#include <fstream>
#include <sstream>
#include <utility>

namespace arcana::detail
{

namespace
{

std::unexpected<toml_file_error> unreadable(std::string description)
{
    return std::unexpected(
        toml_file_error{.reason = toml_failure::unreadable, .description = std::move(description)}
    );
}

}  // namespace

std::expected<toml::table, toml_file_error> parse_toml_file(std::filesystem::path const& path)
{
    std::ifstream file{path, std::ios::binary};
    if (!file)
        return unreadable("File could not be opened for reading");

    std::ostringstream buffer;
    buffer << file.rdbuf();
    if (file.bad())
        return unreadable("File could not be read");

    auto parsed = toml::parse(std::move(buffer).str(), utf8_of(path));
    if (!parsed)
    {
        return std::unexpected(
            toml_file_error{
                .reason = toml_failure::malformed,
                .description = std::string{parsed.error().description()}
            }
        );
    }

    return std::move(parsed).table();
}

}  // namespace arcana::detail
