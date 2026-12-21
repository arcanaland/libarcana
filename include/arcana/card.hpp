// SPDX-FileCopyrightText: 2026 Adam Fidel
// SPDX-License-Identifier: MIT

#pragma once

#include <arcana/error.hpp>
#include <arcana/surrogate.hpp>

#include <array>
#include <cstdint>
#include <expected>
#include <filesystem>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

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

// How one artwork came to exist in a named vocabulary
//
// One entry per vocabulary system, e.g. system "iptc-dst", term "print".
struct origin_term
{
    std::string system;
    std::string term;

    friend bool operator==(origin_term const&, origin_term const&) = default;
};

// OARS 1.1 descriptor values in order
enum class oars_level : std::uint8_t
{
    none,
    mild,
    moderate,
    intense,
};

// full list of OARS 1.1 attributes
enum class oars_attribute : std::uint8_t
{
    sex_nudity,
    sex_themes,
    violence_cartoon,
    violence_fantasy,
    violence_realistic,
    violence_bloodshed,
    violence_desecration,
    violence_slavery,
    violence_sexual,
    drugs_alcohol,
    drugs_narcotics,
    drugs_tobacco,
    language_profanity,
    language_humor,
    language_discrimination,
    money_advertising,
    money_gambling,
    money_purchasing,
    social_chat,
    social_audio,
    social_contacts,
    social_info,
    social_location,
};

// A content rating descriptor as written
struct rating_descriptor
{
    std::string key;
    std::string value;

    friend bool operator==(rating_descriptor const&, rating_descriptor const&) = default;
};

// An OARS 1.1 rating
struct oars_rating
{
    std::optional<bool> artwork_complete;

    // nullopt on attributes mean omitted or not one of the four levels
    std::optional<oars_level> sex_nudity;
    std::optional<oars_level> sex_themes;
    std::optional<oars_level> violence_cartoon;
    std::optional<oars_level> violence_fantasy;
    std::optional<oars_level> violence_realistic;
    std::optional<oars_level> violence_bloodshed;
    std::optional<oars_level> violence_desecration;
    std::optional<oars_level> violence_slavery;
    std::optional<oars_level> violence_sexual;
    std::optional<oars_level> drugs_alcohol;
    std::optional<oars_level> drugs_narcotics;
    std::optional<oars_level> drugs_tobacco;
    std::optional<oars_level> language_profanity;
    std::optional<oars_level> language_humor;
    std::optional<oars_level> language_discrimination;
    std::optional<oars_level> money_advertising;
    std::optional<oars_level> money_gambling;
    std::optional<oars_level> money_purchasing;
    std::optional<oars_level> social_chat;
    std::optional<oars_level> social_audio;
    std::optional<oars_level> social_contacts;
    std::optional<oars_level> social_info;
    std::optional<oars_level> social_location;

    // String descriptors that are not an attribute set above
    std::vector<rating_descriptor> untyped;

    [[nodiscard]] std::optional<oars_level> operator[](oars_attribute attribute) const noexcept;

    friend bool operator==(oars_rating const&, oars_rating const&) = default;
};

// A rating system other than OARS 1.1
struct content_rating_system
{
    std::string name;
    std::optional<bool> artwork_complete;
    std::vector<rating_descriptor> descriptors;

    friend bool operator==(content_rating_system const&, content_rating_system const&) = default;
};

// A content_rating table as declared
struct content_ratings
{
    std::optional<oars_rating> oars;

    std::vector<content_rating_system> other;

    // True where nothing is declared
    [[nodiscard]] bool empty() const noexcept;

    friend bool operator==(content_ratings const&, content_ratings const&) = default;
};

struct oars_attribute_info
{
    oars_attribute attribute;

    // The manifest key
    std::string_view key;

    // The OARS attribute id
    std::string_view oars_id;

    // False for app capabilities instead of art
    bool applies_to_decks;

    std::optional<oars_level> oars_rating::* member;
};

// Row i describes oars_attribute(i)
inline constexpr std::array<oars_attribute_info, 23> oars_attributes{{
    {.attribute = oars_attribute::sex_nudity,
     .key = "sex_nudity",
     .oars_id = "sex-nudity",
     .applies_to_decks = true,
     .member = &oars_rating::sex_nudity},
    {.attribute = oars_attribute::sex_themes,
     .key = "sex_themes",
     .oars_id = "sex-themes",
     .applies_to_decks = true,
     .member = &oars_rating::sex_themes},
    {.attribute = oars_attribute::violence_cartoon,
     .key = "violence_cartoon",
     .oars_id = "violence-cartoon",
     .applies_to_decks = true,
     .member = &oars_rating::violence_cartoon},
    {.attribute = oars_attribute::violence_fantasy,
     .key = "violence_fantasy",
     .oars_id = "violence-fantasy",
     .applies_to_decks = true,
     .member = &oars_rating::violence_fantasy},
    {.attribute = oars_attribute::violence_realistic,
     .key = "violence_realistic",
     .oars_id = "violence-realistic",
     .applies_to_decks = true,
     .member = &oars_rating::violence_realistic},
    {.attribute = oars_attribute::violence_bloodshed,
     .key = "violence_bloodshed",
     .oars_id = "violence-bloodshed",
     .applies_to_decks = true,
     .member = &oars_rating::violence_bloodshed},
    {.attribute = oars_attribute::violence_desecration,
     .key = "violence_desecration",
     .oars_id = "violence-desecration",
     .applies_to_decks = true,
     .member = &oars_rating::violence_desecration},
    {.attribute = oars_attribute::violence_slavery,
     .key = "violence_slavery",
     .oars_id = "violence-slavery",
     .applies_to_decks = true,
     .member = &oars_rating::violence_slavery},
    {.attribute = oars_attribute::violence_sexual,
     .key = "violence_sexual",
     .oars_id = "violence-sexual",
     .applies_to_decks = true,
     .member = &oars_rating::violence_sexual},
    {.attribute = oars_attribute::drugs_alcohol,
     .key = "drugs_alcohol",
     .oars_id = "drugs-alcohol",
     .applies_to_decks = true,
     .member = &oars_rating::drugs_alcohol},
    {.attribute = oars_attribute::drugs_narcotics,
     .key = "drugs_narcotics",
     .oars_id = "drugs-narcotics",
     .applies_to_decks = true,
     .member = &oars_rating::drugs_narcotics},
    {.attribute = oars_attribute::drugs_tobacco,
     .key = "drugs_tobacco",
     .oars_id = "drugs-tobacco",
     .applies_to_decks = true,
     .member = &oars_rating::drugs_tobacco},
    {.attribute = oars_attribute::language_profanity,
     .key = "language_profanity",
     .oars_id = "language-profanity",
     .applies_to_decks = true,
     .member = &oars_rating::language_profanity},
    {.attribute = oars_attribute::language_humor,
     .key = "language_humor",
     .oars_id = "language-humor",
     .applies_to_decks = true,
     .member = &oars_rating::language_humor},
    {.attribute = oars_attribute::language_discrimination,
     .key = "language_discrimination",
     .oars_id = "language-discrimination",
     .applies_to_decks = true,
     .member = &oars_rating::language_discrimination},
    {.attribute = oars_attribute::money_advertising,
     .key = "money_advertising",
     .oars_id = "money-advertising",
     .applies_to_decks = false,
     .member = &oars_rating::money_advertising},
    {.attribute = oars_attribute::money_gambling,
     .key = "money_gambling",
     .oars_id = "money-gambling",
     .applies_to_decks = true,
     .member = &oars_rating::money_gambling},
    {.attribute = oars_attribute::money_purchasing,
     .key = "money_purchasing",
     .oars_id = "money-purchasing",
     .applies_to_decks = false,
     .member = &oars_rating::money_purchasing},
    {.attribute = oars_attribute::social_chat,
     .key = "social_chat",
     .oars_id = "social-chat",
     .applies_to_decks = false,
     .member = &oars_rating::social_chat},
    {.attribute = oars_attribute::social_audio,
     .key = "social_audio",
     .oars_id = "social-audio",
     .applies_to_decks = false,
     .member = &oars_rating::social_audio},
    {.attribute = oars_attribute::social_contacts,
     .key = "social_contacts",
     .oars_id = "social-contacts",
     .applies_to_decks = false,
     .member = &oars_rating::social_contacts},
    {.attribute = oars_attribute::social_info,
     .key = "social_info",
     .oars_id = "social-info",
     .applies_to_decks = false,
     .member = &oars_rating::social_info},
    {.attribute = oars_attribute::social_location,
     .key = "social_location",
     .oars_id = "social-location",
     .applies_to_decks = false,
     .member = &oars_rating::social_location},
}};

// Where a supplied name came from
enum class name_source : std::uint8_t
{
    unstated,
    booklet,
    packaging,
    publisher,
    packager,
    other,  // an x_ token or any token we don't recognize
};

// A name the deck gives a card whose face prints none
struct supplied_name
{
    // verbatim
    std::string text;

    // Where absent the name is in the artwork's language
    std::optional<std::string> lang;

    name_source source = name_source::unstated;

    // The source token as written
    std::string source_name;

    friend bool operator==(supplied_name const&, supplied_name const&) = default;
};

// What a [cards] entry declares about one artwork
struct artwork_declaration
{
    // The deck's own strings
    std::optional<std::string> name;
    std::optional<std::string> alt_text;

    // The number printed on the face, e.g. "XXIII"
    std::optional<std::string> number;

    // The card face doesn't have a number on it
    bool unnumbered = false;

    // The card face doesn't have a name on it
    bool unnamed = false;

    std::optional<supplied_name> supplied;

    // Text printed on the artwork other than number/name
    std::vector<std::string> inscription;

    std::vector<std::string> artwork_language;

    std::optional<std::string> image;

    content_ratings content_rating;

    friend bool operator==(artwork_declaration const&, artwork_declaration const&) = default;
};

// What [cards."<canonical-id>"] declares
struct card_declaration : artwork_declaration
{
    // Major arcana only
    std::optional<int> position;

    std::optional<std::string> default_variant;

    friend bool operator==(card_declaration const&, card_declaration const&) = default;
};

// What [cards."<canonical-id>:<variant-key>"] declares
using variant_declaration = artwork_declaration;

enum class image_kind : std::uint8_t
{
    scalable,
    raster,
    ansi,
    surrogate,
};

// One resolved image on disk for a card
struct card_image
{
    // The directory (e.g., h1200, ansi32)
    std::string source_dir;

    std::filesystem::path path;

    image_kind kind = image_kind::scalable;

    std::optional<int> height;  // raster only
    std::optional<int> lines;   // ansi only

    // nullopt if not a variant
    std::optional<std::string> variant_key;

    std::optional<surrogate_file> surrogate;
};

// One variant artwork of a card
struct card_variant
{
    std::string key;
    std::string display_name;

    // The variant's [cards] entry as written
    variant_declaration declared;

    std::optional<std::string> alt_text;

    // Effective: the variant's declared terms, the card's for the rest
    std::vector<origin_term> origin;

    friend bool operator==(card_variant const&, card_variant const&) = default;
};

// The main card model.
struct card
{
    card_id id;

    // The resolved display name
    //
    // Empty when the there isn't a name on the artwork.
    // Apps should display the card by its number when empty
    std::string display_name;

    // The card's [cards] entry as written.
    card_declaration declared;

    // Minor arcana only
    std::string display_suit;
    std::string display_rank;

    // The number printed on the card's face, e.g. "XXIII" or "VIII½"
    std::optional<std::string> number;

    // Major arcana only: where the card sits in the deck's sequence
    // nullopt for minors and for custom majors the deck gives no position
    std::optional<int> position;

    // Resolved: a name file outranks the manifest's `declared.alt_text`
    std::optional<std::string> alt_text;

    // How this card's artwork came to exist, the deck's unless it says otherwise
    std::vector<origin_term> origin;

    // Which variant a bare reference to this card resolves to
    //
    // nullopt where the unsuffixed file is the default, which is the usual case
    std::optional<std::string> default_variant;

    // Every artwork of the card: the default one and each variant
    std::vector<card_image> images;

    // One entry per key in variant_keys(), sorted by key
    std::vector<card_variant> variants;

    // Shorthand for id.to_canonical()
    [[nodiscard]] std::string canonical_id() const;

    // The keys of the card's variants excluding the default artwork
    [[nodiscard]] std::vector<std::string> variant_keys() const;

    // The artwork a request for variant_key resolves to
    //
    // Where the card has no variant under that key the default variant's
    // artwork is returned instead
    [[nodiscard]] std::vector<card_image> images_for_variant(std::string_view variant_key) const;

    // The raster image closest to target_height in pixels.
    // Prefers the smallest image at or above the target
    [[nodiscard]] std::optional<card_image> best_raster_for_height(int target_height) const;
    [[nodiscard]] std::optional<card_image> best_raster_for_height(
        int target_height, std::string_view variant_key
    ) const;

    // The ANSI image closest to target_lines in terminal lines.
    // Prefers the largest image at or below the target
    [[nodiscard]] std::optional<card_image> best_ansi_for_lines(int target_lines) const;
    [[nodiscard]] std::optional<card_image> best_ansi_for_lines(
        int target_lines, std::string_view variant_key
    ) const;

    // The scalable image, if it exists
    [[nodiscard]] std::optional<card_image> scalable_image() const;
    [[nodiscard]] std::optional<card_image> scalable_image(std::string_view variant_key) const;

    // The surrogate standing in for the artwork
    // nullopt where there is none or it does not read
    [[nodiscard]] std::optional<surrogate_file> surrogate() const;
    [[nodiscard]] std::optional<surrogate_file> surrogate(std::string_view variant_key) const;
};

}  // namespace arcana
