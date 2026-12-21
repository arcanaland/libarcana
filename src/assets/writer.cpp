// SPDX-FileCopyrightText: 2026 Adam Fidel
// SPDX-License-Identifier: MIT

#include <arcana/assets.hpp>

#include <ascii.hpp>
#include <asset_grammar.hpp>
#include <atomic_file.hpp>
#include <utf8_path.hpp>

#include <arcana/card.hpp>
#include <arcana/error.hpp>

#include <expected>
#include <filesystem>
#include <format>
#include <string>
#include <string_view>
#include <system_error>
#include <utility>

namespace arcana
{

namespace
{

namespace fs = std::filesystem;

std::unexpected<error> invalid(std::string message)
{
    return std::unexpected(
        error{.code = error_code::invalid_argument, .message = std::move(message)}
    );
}

// The root's directory and the lowercased extension
std::expected<std::pair<fs::path, std::string>, error> validate_output_path(
    fs::path const& deck_root, std::string_view image_root, fs::path const& source
)
{
    auto const root = data::parse_image_root(image_root);
    if (!root || root->kind == image_kind::surrogate)
        return invalid(std::format("'{}' is not an image root", image_root));

    auto extension = utf8_of(source.extension());
    if (extension.size() > 1)
        extension.erase(0, 1);
    else
        extension.clear();

    for (auto& c : extension)
        c = data::to_lower(c);

    if (extension.empty() || !data::chain_rank(root->kind, extension))
        return invalid(
            std::format(
                "'{}' is not an extension {}/ reads", utf8_of(source.extension()), image_root
            )
        );

    std::error_code ec;
    if (!fs::is_regular_file(source, ec))
        return std::unexpected(
            error{
                .code = error_code::not_found,
                .message = std::format("{}: not a regular file", generic_utf8_of(source))
            }
        );

    return std::pair{deck_root / path_from_utf8(image_root), std::move(extension)};
}

std::expected<fs::path, error> copy_into_place(fs::path path, fs::path const& source)
{
    if (auto written = detail::replace_file_with_copy(path, source); !written)
        return std::unexpected(std::move(written).error());

    return path;
}

}  // namespace

std::expected<fs::path, error> write_card_image(
    fs::path const& deck_root, std::string_view image_root, card_reference const& ref,
    fs::path const& source
)
{
    auto const canonical = ref.to_canonical();
    if (auto const parsed = card_reference::parse(canonical); !parsed || *parsed != ref)
        return invalid(std::format("'{}' is not a card reference", canonical));

    auto const target = validate_output_path(deck_root, image_root, source);
    if (!target)
        return std::unexpected(target.error());

    auto const& [root, extension] = *target;
    auto const& id = ref.card;

    auto filename = id.is_major() ? major_key(id) : rank_key(id);
    if (ref.variant_key)
        filename += std::format(".{}", *ref.variant_key);

    filename += std::format(".{}", extension);

    auto const directory = id.is_major() ? root / "major_arcana"
                                         : root / "minor_arcana" / path_from_utf8(suit_key(id));

    return copy_into_place(directory / path_from_utf8(filename), source);
}

std::expected<fs::path, error> write_card_back_image(
    // NOLINTNEXTLINE(bugprone-easily-swappable-parameters)
    fs::path const& deck_root, std::string_view image_root, std::string_view design_key,
    fs::path const& source
)
{
    if (!is_custom_name(design_key))
        return invalid(std::format("'{}' is not a card back design key", design_key));

    auto const target = validate_output_path(deck_root, image_root, source);
    if (!target)
        return std::unexpected(target.error());

    auto const& [root, extension] = *target;

    return copy_into_place(
        root / "card_backs" / path_from_utf8(std::format("{}.{}", design_key, extension)), source
    );
}

}  // namespace arcana
