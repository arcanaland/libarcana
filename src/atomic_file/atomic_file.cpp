// SPDX-FileCopyrightText: 2026 Adam Fidel
// SPDX-License-Identifier: MIT

#include "atomic_file.hpp"

#include <utf8_path.hpp>

#include <atomic>
#include <chrono>
#include <expected>
#include <filesystem>
#include <format>
#include <fstream>
#include <functional>
#include <string_view>
#include <system_error>

namespace arcana::detail
{

namespace
{

namespace fs = std::filesystem;

// Unique within this process, beside the destination so rename stays on one filesystem
fs::path temporary_beside(fs::path const& path)
{
    static std::atomic<unsigned> counter{0};
    auto const stamp = std::chrono::steady_clock::now().time_since_epoch().count();

    return path.parent_path() /
           std::format(".{}.{}-{}.tmp", utf8_of(path.filename()), stamp, counter.fetch_add(1));
}

// Fills a temporary file beside `path`, then renames it over `path`
std::expected<void, error> replace_file(
    fs::path const& path, std::function<std::expected<void, error>(fs::path const&)> const& fill
)
{
    std::error_code ec;
    if (auto const parent = path.parent_path(); !parent.empty())
    {
        fs::create_directories(parent, ec);
        if (ec)
            return io_failure(parent, ec.message());
    }

    auto const temporary = temporary_beside(path);
    auto written = fill(temporary);
    if (written)
    {
        fs::rename(temporary, path, ec);
        if (!ec)
            return {};

        written = io_failure(path, ec.message());
    }

    fs::remove(temporary, ec);
    return written;
}

}  // namespace

std::unexpected<error> io_failure(fs::path const& path, std::string_view what)
{
    return std::unexpected(
        error{
            .code = error_code::io_error,
            .message = std::format("{}: {}", generic_utf8_of(path), what)
        }
    );
}

std::expected<void, error> replace_file_contents(fs::path const& path, std::string_view bytes)
{
    return replace_file(
        path,
        [bytes](fs::path const& temporary) -> std::expected<void, error>
        {
            std::ofstream file{temporary, std::ios::binary | std::ios::trunc};
            if (!file)
                return io_failure(temporary, "cannot be created");

            file.write(bytes.data(), static_cast<std::streamsize>(bytes.size()));
            file.close();
            if (!file)
                return io_failure(temporary, "cannot be written");

            return {};
        }
    );
}

std::expected<void, error> replace_file_with_copy(fs::path const& path, fs::path const& source)
{
    return replace_file(
        path,
        [&source](fs::path const& temporary) -> std::expected<void, error>
        {
            std::error_code ec;
            fs::copy_file(source, temporary, fs::copy_options::overwrite_existing, ec);
            if (ec)
                return io_failure(source, ec.message());

            return {};
        }
    );
}

}  // namespace arcana::detail
