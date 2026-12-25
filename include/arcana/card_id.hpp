// SPDX-FileCopyrightText: 2026 Adam Fidel
// SPDX-License-Identifier: MIT

#pragma once

#include <arcana/error.hpp>

#include <cstdint>
#include <expected>
#include <optional>
#include <string>
#include <string_view>

namespace arcana
{

inline constexpr int max_canonical_major_arcana_number = 21;
inline constexpr int max_extended_major_arcana_number = 99;

enum class arcana_kind : std::uint8_t
{
    major_arcana,
    minor_arcana,
};

// The four canonical suits
enum class suit : std::uint8_t
{
    wands,
    cups,
    swords,
    pentacles,
};

enum class rank : std::uint8_t
{
    ace,
    two,
    three,
    four,
    five,
    six,
    seven,
    eight,
    nine,
    ten,
    page,
    knight,
    queen,
    king,
};

// Stable, snake_case, spec-form string (not display name).
std::string_view to_string(suit s) noexcept;
std::string_view to_string(rank r) noexcept;

std::optional<suit> suit_from_string(std::string_view text) noexcept;
std::optional<rank> rank_from_string(std::string_view text) noexcept;

// True for a non-empty [a-z0-9_]+ string.
bool is_valid_identifier(std::string_view text) noexcept;

// [a-z0-9_]+ with no leading digit, and not a reserved canonical key
bool is_custom_name(std::string_view text) noexcept;

enum class card_class : std::uint8_t
{
    standard_major,
    custom_major,
    standard_minor,
    custom_minor,
};

struct card_id
{
    card_class cls = card_class::standard_major;

    int number = -1;        // standard_major only, 0..99; -1 otherwise
    suit standard_suit{};   // standard_minor only
    rank standard_rank{};   // standard_minor only
    std::string suit_key;   // custom_minor only: the suit's key
    std::string custom_id;  // custom_major: the major key; custom_minor: the rank key

    static card_id standard_major(int number);
    static card_id standard_minor(suit s, rank r);
    static card_id custom_major(std::string id);
    static card_id custom_minor(std::string suit_key, std::string id);

    // True for the standard + custom majors
    [[nodiscard]] bool is_major() const noexcept;

    // Major vs minor
    [[nodiscard]] arcana_kind kind() const noexcept;

    // True when this card is defined by [custom_cards]
    [[nodiscard]] bool is_custom() const noexcept;

    // e.g. "major_arcana.00" or "minor_arcana.stars.ace"
    [[nodiscard]] std::string to_canonical() const;

    // The inverse of to_canonical(), implementing the full canonical-id grammar
    //
    // A minor that is not one of the 56 is a custom_minor, even in a canonical suit.
    // Returns parse_error when the string is not a canonical card id
    static std::expected<card_id, error> parse(std::string_view canonical_id);

    friend bool operator==(card_id const&, card_id const&) = default;
};

// A card id with an optional variant suffix, e.g. "major_arcana.06:two_women"
struct card_reference
{
    card_id card;

    // nullopt for the card's default variant
    std::optional<std::string> variant_key;

    // Returns parse_error when the string is not a card reference
    static std::expected<card_reference, error> parse(std::string_view text);

    [[nodiscard]] std::string to_canonical() const;

    friend bool operator==(card_reference const&, card_reference const&) = default;
};

// The major key of a card id.
//
// @return empty for minor arcanum ids
[[nodiscard]] std::string major_key(card_id const& id);

// The suit key of a card id.
//
// @return empty for major arcanum ids
[[nodiscard]] std::string suit_key(card_id const& id);

// The rank key of a card id.
//
// @return empty for major arcanum ids
[[nodiscard]] std::string rank_key(card_id const& id);

}  // namespace arcana
