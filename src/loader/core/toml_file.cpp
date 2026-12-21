// SPDX-FileCopyrightText: 2026 Adam Fidel
// SPDX-License-Identifier: MIT

#include "toml_file.hpp"

#include <utf8_path.hpp>

#include <fstream>
#include <sstream>
#include <utility>

namespace arcana::detail
{

std::expected<toml::table, std::string> parse_toml_file(std::filesystem::path const& path)
{
    std::ifstream file{path, std::ios::binary};
    if (!file)
        return std::unexpected(std::string{"File could not be opened for reading"});

    std::ostringstream buffer;
    buffer << file.rdbuf();
    if (file.bad())
        return std::unexpected(std::string{"File could not be read"});

    auto parsed = toml::parse(std::move(buffer).str(), utf8_of(path));
    if (!parsed)
        return std::unexpected(std::string{parsed.error().description()});

    return std::move(parsed).table();
}

}  // namespace arcana::detail
