// SPDX-FileCopyrightText: 2026 Adam Fidel
// SPDX-License-Identifier: MIT

#include <arcana/paths.hpp>

#include <paths_platform.hpp>

#include <catch2/catch_test_macros.hpp>

#include <filesystem>

using arcana::detail::deck_library_below_home;
using arcana::detail::path_convention;

TEST_CASE("xdg_data_home resolves deterministically under a fake root", "[paths]")
{
    REQUIRE(arcana::paths::xdg_data_home("/fake/root") == "/fake/root/.local/share");
}

TEST_CASE("xdg_config_home resolves deterministically under a fake root", "[paths]")
{
    REQUIRE(arcana::paths::xdg_config_home("/fake/root") == "/fake/root/.config");
}

// Linux builds take the XDG arm, macOS the macos arm and Windows the windows arm
TEST_CASE("deck_library_path is the native per-user location under a fake root", "[paths]")
{
    std::filesystem::path const root{"/fake/root"};

#ifdef _WIN32
    auto const native = path_convention::windows;
#elifdef __APPLE__
    auto const native = path_convention::macos;
#else
    auto const native = path_convention::xdg;
    REQUIRE(arcana::paths::deck_library_path(root) == "/fake/root/.local/share/tarot/decks");
#endif

    REQUIRE(arcana::paths::deck_library_path(root) == root / deck_library_below_home(native));
}

TEST_CASE("each platform's deck library sits where the deck spec puts it", "[paths]")
{
    std::filesystem::path const root{"/fake/root"};

    CHECK(
        root / deck_library_below_home(path_convention::xdg) ==
        "/fake/root/.local/share/tarot/decks"
    );
    CHECK(
        root / deck_library_below_home(path_convention::macos) ==
        "/fake/root/Library/Application Support/tarot/decks"
    );
    CHECK(
        root / deck_library_below_home(path_convention::windows) ==
        "/fake/root/AppData/Local/tarot/decks"
    );
}
