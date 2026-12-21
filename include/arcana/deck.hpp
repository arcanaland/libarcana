// SPDX-FileCopyrightText: 2026 Adam Fidel
// SPDX-License-Identifier: MIT

#pragma once

#include <arcana/card.hpp>
#include <arcana/error.hpp>
#include <arcana/surrogate.hpp>

#include <cstdint>
#include <filesystem>
#include <memory>
#include <optional>
#include <span>
#include <string>
#include <string_view>
#include <vector>

namespace arcana
{

namespace detail
{

// Everything a load produces, and what a deck handle is a handle to
struct deck_state;

struct deck_builder;

}  // namespace detail

inline constexpr double default_aspect_ratio = 0.5789;

// [deck].pips: whether the numbered minors depict scenes
enum class pip_style : std::uint8_t
{
    unstated,
    scenic,
    emblematic,
};

// [deck].redistribution and [deck].derivation
enum class sharing_terms : std::uint8_t
{
    unstated,
    full,
    surrogate,
    none,
};

// [deck].card_size_mm, in millimetres
struct card_size
{
    double width = 0;
    double height = 0;

    friend bool operator==(card_size const&, card_size const&) = default;
};

// The registry for a link's rel
enum class link_rel : std::uint8_t
{
    homepage,
    buy,
    artist,
    publisher,
    source,
    other,
};

// One [deck].links entry
struct deck_link
{
    link_rel rel = link_rel::other;

    // The rel as written, known or not
    std::string rel_name;

    std::string url;
    std::optional<std::string> title;

    friend bool operator==(deck_link const&, deck_link const&) = default;
};

// The registry for a [deck].related entry's rel
enum class deck_rel : std::uint8_t
{
    pattern,
    surrogate_for,
    expands,
    companion,
    other,
};

// Whether an application must act on a relation.
enum class relation_recognition : std::uint8_t
{
    advisory,
    recognized,
};

// One [deck].related entry
struct deck_relation
{
    deck_rel rel = deck_rel::other;

    // The rel as written
    std::string rel_name;

    // A qualified identifier as written
    std::string target;

    std::optional<std::string> title;

    friend bool operator==(deck_relation const&, deck_relation const&) = default;
};

// The registry for a product identifier's scheme
enum class product_scheme : std::uint8_t
{
    isbn,
    gtin,
    publisher_sku,
    other,
};

// One [deck].product_ids entry, its value as written
struct product_id
{
    product_scheme scheme = product_scheme::other;

    // The scheme as written, known or not
    std::string scheme_name;

    std::string value;

    friend bool operator==(product_id const&, product_id const&) = default;
};

// The terms display strings are offered under
struct string_terms
{
    std::optional<std::string> source;
    std::vector<origin_term> origin;
    std::optional<std::string> license;
    std::vector<std::string> license_files;
    std::optional<std::string> copyright;
    std::optional<std::string> rights_status;
    std::optional<std::string> attribution;

    friend bool operator==(string_terms const&, string_terms const&) = default;
};

// The [deck] section
struct deck_metadata
{
    // The globally unique identifier of [deck].identifier
    //
    // Always nullopt for a 1.0 deck: v1's [deck].id is a bare library handle,
    // not a qualified identifier, and one is never synthesized for a deck that
    // lacks one
    std::optional<std::string> identifier;

    std::string schema_version;
    std::string name;
    std::string version;
    std::optional<std::string> icon;
    std::optional<std::string> creator;
    std::optional<std::string> artist;
    std::optional<std::string> license;
    std::optional<std::string> attribution;
    double aspect_ratio = default_aspect_ratio;
    std::optional<std::string> description;
    std::optional<std::string> publisher;
    std::optional<std::string> website;
    std::vector<std::string> tags;

    // How the deck's artwork came to exist. The default every card and card
    // back design inherits where it declares nothing of its own
    std::vector<origin_term> origin;

    // In declared order
    std::vector<deck_relation> related;

    pip_style pips = pip_style::unstated;
    std::optional<std::string> default_language;

    // As declared. effective_metadata_language() applies the default
    std::optional<std::string> metadata_language;

    std::vector<std::string> artwork_language;
    std::optional<card_size> card_size_mm;
    std::optional<std::string> packager;
    std::vector<std::string> license_files;
    std::optional<std::string> copyright;
    std::optional<std::string> rights_status;
    sharing_terms redistribution = sharing_terms::unstated;
    sharing_terms derivation = sharing_terms::unstated;
    std::optional<std::string> published_date;

    // Sorted by scheme_name
    std::vector<product_id> product_ids;

    content_ratings content_rating;

    // In declared order
    std::vector<deck_link> links;

    // v1.0-source fields, populated only for a 1.0 deck. v2's published_date is
    // a different claim about a different event and is never derived from these
    std::optional<std::string> created_date;
    std::optional<std::string> updated_date;
};

// The major component of [deck].schema_version
[[nodiscard]] std::optional<std::uint8_t> schema_major(deck_metadata const& metadata) noexcept;

// metadata_language, else default_language, else "en"
[[nodiscard]] std::string_view effective_metadata_language(deck_metadata const& metadata) noexcept;

// recognized for surrogate_for and expands; advisory for anything else
[[nodiscard]] relation_recognition recognition(deck_rel rel) noexcept;

// What [card_backs.designs.<key>] declares
struct card_back_declaration
{
    std::optional<std::string> name;
    std::optional<std::string> alt_text;
    std::vector<std::string> inscription;
    std::vector<std::string> artwork_language;

    // nullopt if not declared
    std::optional<bool> reversible;

    std::optional<std::string> image;

    content_ratings content_rating;

    friend bool operator==(card_back_declaration const&, card_back_declaration const&) = default;
};

// One of the back images a deck ships, named by a design key
struct card_back_design
{
    std::string id;
    std::string name;

    // The deck-relative reference exactly as written in deck.toml
    std::string image_ref;

    // For a discovered design this is the file that was found.
    std::filesystem::path image;

    std::optional<std::string> description;
    std::optional<std::string> alt_text;

    // How this design came to exist, the deck's unless it says otherwise
    std::vector<origin_term> origin;

    // If this back was declared rather than only discovered
    bool declared = true;

    // The design's entry as written
    card_back_declaration declaration;

    std::optional<surrogate_file> surrogate;

    // Every artwork of the design across the image roots, sorted by root name, with
    // the top-level card_backs/ last. An explicit image path is the only one
    std::vector<card_image> images;

    // Each prefers the same size `card`'s does. One of no size comes last
    [[nodiscard]] std::optional<card_image> best_raster_for_height(int target_height) const;
    [[nodiscard]] std::optional<card_image> best_ansi_for_lines(int target_lines) const;
    [[nodiscard]] std::optional<card_image> scalable_image() const;
};

struct excluded_cards
{
    std::vector<std::string> cards;  // canonical IDs
    std::optional<std::string> reason;
};


// A [suits.<key>] entry
struct suit_declaration
{
    std::optional<std::string> name;
    std::optional<std::string> name_template;
};

// One suit of a loaded deck, canonical or custom
struct suit_info
{
    std::string key;  // "wands" for a canonical suit, or the custom suit's key

    // The resolved display name
    std::string name;

    // The suit's rank keys in order
    std::vector<std::string> ranks;

    bool standard = true;

    // True when every card of this suit is excluded
    bool excluded = false;

    suit_declaration declared;
};

// A [ranks.<key>] entry
struct rank_declaration
{
    std::optional<std::string> name;
};

// One rank key of a loaded deck, canonical or custom
struct rank_info
{
    std::string key;

    // The resolved display name
    std::string name;

    rank_declaration declared;
};

// A loaded deck
class deck
{
  public:
    deck() = delete;

    [[nodiscard]] std::filesystem::path const& root_path() const noexcept;

    [[nodiscard]] deck_metadata const& metadata() const noexcept;

    [[nodiscard]] std::span<card_back_design const> card_backs() const noexcept;

    [[nodiscard]] excluded_cards const& excluded() const noexcept;

    // [strings]
    // nullopt if not declared
    [[nodiscard]] std::optional<string_terms> const& strings() const noexcept;

    // Every suit this deck has, canonical suits first
    [[nodiscard]] std::span<suit_info const> suits() const noexcept;

    // Every rank key this deck has in order
    [[nodiscard]] std::span<rank_info const> ranks() const noexcept;

    // The grammar for composing a minor arcanum's name
    // nullopt if not declared
    [[nodiscard]] std::optional<std::string_view> minor_arcana_name_template() const noexcept;

    // The 78 standard cards minus exclusions, plus the deck's own cards
    [[nodiscard]] std::span<card const> cards() const noexcept;

    // A canonical suit's display name, or its title-cased key
    [[nodiscard]] std::string display_suit_name(suit s) const;

    // A suit's display name by key, or its title-cased key
    [[nodiscard]] std::string display_suit_name(std::string_view suit_key) const;

    // A canonical rank's display name, or its title-cased key
    [[nodiscard]] std::string display_rank_name(rank r) const;

    // A rank's display name by key, or its title-cased key
    [[nodiscard]] std::string display_rank_name(std::string_view rank_key) const;

    // Reason why a card is excluded
    // nullopt if not excluded
    [[nodiscard]] std::optional<std::string> exclusion_reason(std::string_view canonical_id) const;

    // Every major arcana or minor arcana card
    [[nodiscard]] std::vector<card> cards_of_kind(arcana_kind kind) const;

    // Every card in a given suit
    // key is a lowercase suit name or a custom suit's key.
    [[nodiscard]] std::vector<card> cards_in_suit(std::string_view key) const;

    // Find a card given an id
    //
    // nullopt when this deck does not define it
    [[nodiscard]] std::optional<card> find_card(card_id const& id) const;

    // nullopt for an empty deck
    [[nodiscard]] std::optional<card> random_card(std::uint64_t seed) const;

    // `[card_backs].default`, the design key the deck names as its default
    //
    // nullopt when the deck names none
    [[nodiscard]] std::optional<std::string> const& default_card_back() const noexcept;

    [[nodiscard]] std::optional<card_back_design> default_card_back_design() const;

    // If all of the cards have surrogates instead of actual images
    [[nodiscard]] bool is_surrogate_deck() const;

    // The deck.toml re-serialized
    [[nodiscard]] std::string source_toml() const;

    // two handles are equal when they came from the same load
    [[nodiscard]] friend bool operator==(deck const&, deck const&) noexcept = default;

  private:
    explicit deck(std::shared_ptr<detail::deck_state const> state) noexcept
        : state_{std::move(state)}
    {
    }

    friend struct detail::deck_builder;

    // Never null
    std::shared_ptr<detail::deck_state const> state_;
};

}  // namespace arcana
