// SPDX-FileCopyrightText: 2026 Adam Fidel
// SPDX-License-Identifier: MIT

#include <targets.hpp>

#include <catch2/catch_test_macros.hpp>

#include <algorithm>
#include <cstddef>
#include <cstdio>
#include <filesystem>
#include <fstream>
#include <ios>
#include <string>
#include <vector>

namespace fs = std::filesystem;

namespace
{

std::vector<fs::path> committed_inputs()
{
    std::vector<fs::path> inputs;

    std::ifstream list{FUZZ_INPUT_LIST};
    for (std::string line; std::getline(list, line);)
        inputs.emplace_back(line);

    return inputs;
}

// inputs/<target>/{seeds,regressions}/<file>
std::string target_of(fs::path const& input)
{
    return input.parent_path().parent_path().filename().string();
}

// Sized exactly, so that ASan sees a read past the end
std::vector<std::byte> bytes_of(fs::path const& input)
{
    std::vector<std::byte> bytes(fs::file_size(input));

    std::ifstream file{input, std::ios::binary};
    file.read(reinterpret_cast<char*>(bytes.data()), static_cast<std::streamsize>(bytes.size()));
    REQUIRE(file);

    return bytes;
}

}  // namespace

TEST_CASE("every fuzz target has an input", "[fuzz]")
{
    auto const inputs = committed_inputs();

    for (auto const& target : arcana::fuzz::targets)
    {
        CAPTURE(target.name);
        CHECK(std::ranges::contains(inputs, target.name, target_of));
    }
}

TEST_CASE("every committed fuzz input replays", "[fuzz]")
{
    for (auto const& input : committed_inputs())
    {
        CAPTURE(input);

        auto const target =
            std::ranges::find(arcana::fuzz::targets, target_of(input), &arcana::fuzz::target::name);
        REQUIRE(target != arcana::fuzz::targets.end());

        // A sanitizer report exits before Catch2 can say which input it was
        std::fprintf(stderr, "replaying %s\n", input.c_str());
        target->run(bytes_of(input));
    }
}
