// SPDX-FileCopyrightText: 2026 Adam Fidel
// SPDX-License-Identifier: MIT

#pragma once

#include <cstddef>
#include <filesystem>
#include <format>
#include <fstream>
#include <ios>
#include <span>
#include <stdexcept>
#include <string_view>
#include <system_error>

#include <unistd.h>

namespace arcana::fuzz
{

// A per-process directory, in memory where the platform has /dev/shm
class scratch_dir
{
  public:
    explicit scratch_dir(std::string_view name)
    {
        namespace fs = std::filesystem;

        auto const leaf = std::format("arcana-fuzz-{}-{}", name, ::getpid());

        std::error_code ec;
        path_ = fs::path{"/dev/shm"} / leaf;
        fs::create_directory(path_, ec);
        if (!ec)
            return;

        path_ = fs::temp_directory_path() / leaf;
        fs::create_directory(path_);
    }

    ~scratch_dir()
    {
        std::error_code ec;
        std::filesystem::remove_all(path_, ec);
    }

    scratch_dir(scratch_dir const&) = delete;
    scratch_dir& operator=(scratch_dir const&) = delete;

    [[nodiscard]] std::filesystem::path const& path() const noexcept
    {
        return path_;
    }

    // Replaces the file and returns its path
    [[nodiscard]] std::filesystem::path write(
        std::string_view name, std::span<std::byte const> contents
    ) const
    {
        auto file = path_ / name;

        std::ofstream out{file, std::ios::binary | std::ios::trunc};
        out.write(
            reinterpret_cast<char const*>(contents.data()),
            static_cast<std::streamsize>(contents.size())
        );
        out.close();

        // A short write would look like a bug in the library
        if (!out)
            throw std::runtime_error{std::format("cannot write {}", file.string())};

        return file;
    }

  private:
    std::filesystem::path path_;
};

}  // namespace arcana::fuzz
