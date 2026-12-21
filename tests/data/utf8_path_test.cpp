// SPDX-FileCopyrightText: 2026 Adam Fidel
// SPDX-License-Identifier: MIT

#include <utf8_path.hpp>

#include <catch2/catch_test_macros.hpp>

#include <filesystem>
#include <string>

using arcana::generic_utf8_of;
using arcana::path_from_utf8;
using arcana::utf8_of;

TEST_CASE("a non-ASCII path round-trips through UTF-8", "[utf8_path]")
{
    std::string const name = "Zo\xc3\xab \xe3\x82\xbf\xe3\x83\xad\xe3\x83\x83\xe3\x83\x88";

    auto const path = path_from_utf8(name);
    CHECK(path == std::filesystem::path{u8"Zoë タロット"});
    CHECK(utf8_of(path) == name);
    CHECK(path_from_utf8(utf8_of(path)) == path);
}

TEST_CASE("the generic form separates with a slash", "[utf8_path]")
{
    auto const path = std::filesystem::path{u8"Zoë"} / u8"タロット" / "deck.toml";

    CHECK(
        generic_utf8_of(path) ==
        "Zo\xc3\xab/\xe3\x82\xbf\xe3\x83\xad\xe3\x83\x83\xe3\x83\x88/deck.toml"
    );
    CHECK(generic_utf8_of(path_from_utf8("a/b")) == "a/b");
}
