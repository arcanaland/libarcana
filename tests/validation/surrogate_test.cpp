// SPDX-FileCopyrightText: 2026 Adam Fidel
// SPDX-License-Identifier: MIT

#include "fixture.hpp"

#include <arcana/validation.hpp>

#include <catch2/catch_test_macros.hpp>

#include <string_view>
#include <vector>

using arcana_test::codes_of;
using arcana_test::validate_fixture;

// Until the surrogate checks are written, nothing may fire here at all
TEST_CASE("a well-formed surrogate deck draws nothing", "[validation][surrogate]")
{
    auto const found = validate_fixture("loader/surrogate-deck");

    CHECK(codes_of(found) == std::vector<std::string_view>{});
}

TEST_CASE("artwork beside a surrogate draws nothing", "[validation][surrogate]")
{
    auto const found = validate_fixture("loader/surrogate-mixed-deck");

    CHECK(codes_of(found) == std::vector<std::string_view>{});
}
