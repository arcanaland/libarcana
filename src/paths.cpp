// SPDX-FileCopyrightText: 2026 Adam Fidel
// SPDX-License-Identifier: MIT

#include "paths_platform.hpp"

#include <arcana/paths.hpp>

#include <cstdlib>

#ifdef _WIN32
#include <cstring>
#include <memory>
#include <string>
#endif

namespace arcana
{

namespace
{

#ifdef _WIN32
constexpr auto native_convention = detail::path_convention::windows;
#elifdef __APPLE__
constexpr auto native_convention = detail::path_convention::macos;
#else
constexpr auto native_convention = detail::path_convention::xdg;
#endif

std::optional<std::filesystem::path> getenv_path(char const* name)
{
#ifdef _WIN32
    // Wide, or a value outside the ANSI code page is mangled
    std::wstring const wide(name, name + std::strlen(name));
    wchar_t* value = nullptr;
    std::size_t size = 0;
    if (_wdupenv_s(&value, &size, wide.c_str()) != 0 || value == nullptr)
        return std::nullopt;

    std::unique_ptr<wchar_t, decltype(&std::free)> const owned{value, &std::free};
    if (*value == L'\0')
        return std::nullopt;
    return std::filesystem::path(value);
#else
    char const* value = std::getenv(name);  // NOLINT(concurrency-mt-unsafe)
    if (value == nullptr || *value == '\0')
        return std::nullopt;
    return std::filesystem::path(value);
#endif
}

std::optional<std::filesystem::path> home_directory()
{
    return getenv_path(
        native_convention == detail::path_convention::windows ? "USERPROFILE" : "HOME"
    );
}

}  // namespace

namespace detail
{

std::filesystem::path deck_library_below_home(path_convention convention)
{
    std::filesystem::path const tail = std::filesystem::path{"tarot"} / "decks";

    switch (convention)
    {
        case path_convention::macos:
            return std::filesystem::path{"Library"} / "Application Support" / tail;
        case path_convention::windows:
            return std::filesystem::path{"AppData"} / "Local" / tail;
        case path_convention::xdg:
            break;
    }

    return std::filesystem::path{".local"} / "share" / tail;
}

}  // namespace detail

namespace paths
{

std::filesystem::path xdg_data_home(std::optional<std::filesystem::path> const& root_override)
{
    if (root_override)
        return *root_override / ".local" / "share";

    if (auto xdg = getenv_path("XDG_DATA_HOME"))
        return *xdg;

    return getenv_path("HOME").value_or(std::filesystem::path{}) / ".local" / "share";
}

std::filesystem::path xdg_config_home(std::optional<std::filesystem::path> const& root_override)
{
    if (root_override)
        return *root_override / ".config";

    if (auto xdg = getenv_path("XDG_CONFIG_HOME"))
        return *xdg;

    return getenv_path("HOME").value_or(std::filesystem::path{}) / ".config";
}

std::filesystem::path deck_library_path(std::optional<std::filesystem::path> const& root_override)
{
    if (root_override)
        return *root_override / detail::deck_library_below_home(native_convention);

    if constexpr (native_convention == detail::path_convention::xdg)
        return xdg_data_home() / "tarot" / "decks";

    if constexpr (native_convention == detail::path_convention::windows)
        if (auto local = getenv_path("LOCALAPPDATA"))
            return *local / "tarot" / "decks";

    return home_directory().value_or(std::filesystem::path{}) /
           detail::deck_library_below_home(native_convention);
}

}  // namespace paths

}  // namespace arcana
