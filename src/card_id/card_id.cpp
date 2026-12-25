// SPDX-FileCopyrightText: 2026 Adam Fidel
// SPDX-License-Identifier: MIT

#include <arcana/card_id.hpp>

#include <identifiers.hpp>
#include <text.hpp>

#include <algorithm>
#include <array>
#include <cctype>
#include <charconv>
#include <cstddef>
#include <format>
#include <iterator>
#include <ranges>
#include <system_error>
#include <utility>
#include <vector>

namespace arcana
{

namespace
{

constexpr std::array<std::string_view, 4> suit_names{"wands", "cups", "swords", "pentacles"};

constexpr std::array<std::string_view, 14> rank_names{"ace",  "two",    "three", "four", "five",
                                                      "six",  "seven",  "eight", "nine", "ten",
                                                      "page", "knight", "queen", "king"};

}  // namespace

std::string_view to_string(suit s) noexcept
{
    return suit_names[static_cast<std::size_t>(s)];
}

std::string_view to_string(rank r) noexcept
{
    return rank_names[static_cast<std::size_t>(r)];
}

std::optional<suit> suit_from_string(std::string_view text) noexcept
{
    auto const it = std::ranges::find(suit_names, text);

    if (it == suit_names.end())
        return std::nullopt;

    return static_cast<suit>(std::distance(suit_names.begin(), it));
}

std::optional<rank> rank_from_string(std::string_view text) noexcept
{
    auto const it = std::ranges::find(rank_names, text);

    if (it == rank_names.end())
        return std::nullopt;

    return static_cast<rank>(std::distance(rank_names.begin(), it));
}

namespace
{

std::expected<int, error> parse_major_number(std::string_view text)
{
    if (text.size() != 2)
    {
        return std::unexpected(
            error{
                .code = error_code::parse_error,
                .message = std::format("major arcana number must be 2 digits: '{}'", text)
            }
        );
    }

    int value = 0;
    auto const [ptr, ec] = std::from_chars(text.data(), text.data() + text.size(), value);

    if (ec != std::errc{} || ptr != text.data() + text.size() || value < 0 ||
        value > max_extended_major_arcana_number)
    {
        return std::unexpected(
            error{
                .code = error_code::parse_error,
                .message = std::format("invalid major arcana number: '{}'", text)
            }
        );
    }

    return value;
}

}  // namespace

card_id card_id::standard_major(int number)
{
    return card_id{.cls = card_class::standard_major, .number = number};
}

card_id card_id::standard_minor(suit s, rank r)
{
    return card_id{.cls = card_class::standard_minor, .standard_suit = s, .standard_rank = r};
}

card_id card_id::custom_major(std::string id)
{
    return card_id{.cls = card_class::custom_major, .custom_id = std::move(id)};
}

card_id card_id::custom_minor(std::string suit_key, std::string id)
{
    return card_id{
        .cls = card_class::custom_minor, .suit_key = std::move(suit_key), .custom_id = std::move(id)
    };
}

bool card_id::is_major() const noexcept
{
    return cls == card_class::standard_major || cls == card_class::custom_major;
}

arcana_kind card_id::kind() const noexcept
{
    return is_major() ? arcana_kind::major_arcana : arcana_kind::minor_arcana;
}

bool card_id::is_custom() const noexcept
{
    return cls == card_class::custom_major || cls == card_class::custom_minor;
}

std::string major_key(card_id const& id)
{
    switch (id.cls)
    {
        case card_class::standard_major:
            return std::format("{:02d}", id.number);
        case card_class::custom_major:
            return id.custom_id;
        case card_class::standard_minor:
        case card_class::custom_minor:
            return {};
    }

    return {};
}

std::string suit_key(card_id const& id)
{
    switch (id.cls)
    {
        case card_class::standard_minor:
            return std::string{to_string(id.standard_suit)};
        case card_class::custom_minor:
            return id.suit_key;
        case card_class::standard_major:
        case card_class::custom_major:
            return {};
    }

    return {};
}

std::string rank_key(card_id const& id)
{
    switch (id.cls)
    {
        case card_class::standard_minor:
            return std::string{to_string(id.standard_rank)};
        case card_class::custom_minor:
            return id.custom_id;
        case card_class::standard_major:
        case card_class::custom_major:
            return {};
    }

    return {};
}

std::string card_id::to_canonical() const
{
    if (is_major())
        return std::format("major_arcana.{}", major_key(*this));

    return std::format("minor_arcana.{}.{}", arcana::suit_key(*this), rank_key(*this));
}

bool is_valid_identifier(std::string_view text) noexcept
{
    if (text.empty())
        return false;

    return std::ranges::all_of(
        text,
        [](unsigned char c) { return (c >= 'a' && c <= 'z') || (c >= '0' && c <= '9') || c == '_'; }
    );
}

bool is_custom_name(std::string_view text) noexcept
{
    return data::is_custom_name(text) && !data::is_reserved_canonical_key(text);
}

std::expected<card_id, error> card_id::parse(std::string_view canonical_id)
{
    auto const parts = pieces(canonical_id, '.') | std::ranges::to<std::vector>();

    auto const parse_error_for = [canonical_id](std::string_view what)
    {
        return std::unexpected(
            error{
                .code = error_code::parse_error,
                .message = std::format("{}: '{}'", what, canonical_id)
            }
        );
    };

    if (parts.size() == 2 && parts[0] == "major_arcana")
    {
        if (parts[1].size() == 2 &&
            std::ranges::all_of(parts[1], [](unsigned char c) { return std::isdigit(c) != 0; }))
        {
            auto const number = parse_major_number(parts[1]);
            if (!number)
                return std::unexpected(number.error());

            return card_id::standard_major(*number);
        }

        // maybe a custom
        if (!is_custom_name(parts[1]))
            return parse_error_for("not a canonical card id");

        return card_id::custom_major(std::string(parts[1]));
    }

    if (parts.size() == 3 && parts[0] == "minor_arcana")
    {
        auto const parsed_suit = suit_from_string(parts[1]);
        auto const parsed_rank = rank_from_string(parts[2]);

        if (parsed_suit && parsed_rank)
            return card_id::standard_minor(*parsed_suit, *parsed_rank);

        // A name file keys `name_template` beside suit and rank keys
        auto const is_custom_key = [](std::string_view key)
        { return is_custom_name(key) && key != "name_template"; };

        if (!parsed_suit && !is_custom_key(parts[1]))
            return parse_error_for("invalid minor arcana suit key");

        if (!parsed_rank && !is_custom_key(parts[2]))
            return parse_error_for("invalid minor arcana rank key");

        return card_id::custom_minor(std::string(parts[1]), std::string(parts[2]));
    }

    return parse_error_for("not a canonical card id");
}

std::expected<card_reference, error> card_reference::parse(std::string_view text)
{
    auto const split = cut(text, ':');
    if (!split)
    {
        auto id = card_id::parse(text);
        if (!id)
            return std::unexpected(std::move(id).error());

        return card_reference{.card = *std::move(id), .variant_key = std::nullopt};
    }

    auto id = card_id::parse(split->first);
    if (!id)
        return std::unexpected(std::move(id).error());

    if (!is_custom_name(split->second))
    {
        return std::unexpected(
            error{
                .code = error_code::parse_error,
                .message = std::format("invalid variant key: '{}'", text)
            }
        );
    }

    return card_reference{.card = *std::move(id), .variant_key = std::string{split->second}};
}

std::string card_reference::to_canonical() const
{
    auto canonical = card.to_canonical();
    if (variant_key)
        canonical += std::format(":{}", *variant_key);

    return canonical;
}

}  // namespace arcana
