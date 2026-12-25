// SPDX-FileCopyrightText: 2026 Adam Fidel
// SPDX-License-Identifier: MIT

#pragma once

#include <arcana/card.hpp>

#include <cstdint>
#include <filesystem>
#include <memory>
#include <optional>
#include <span>
#include <string>
#include <string_view>
#include <utility>
#include <variant>
#include <vector>

namespace arcana::esoterica
{

namespace detail
{

// Everything a load produces, and what a commentary handle is a handle to
struct commentary_impl;

struct commentary_builder;

}  // namespace detail

// The registry for [meta].type and [meta.work].type
enum class commentary_type : std::uint8_t
{
    unstated,
    book,
    chapter,
    article,
    webpage,
    manuscript,
    document,
    tradition,
    other,
};

// The registry for [meta].relation
enum class work_relation : std::uint8_t
{
    unstated,
    transcribes,
    abridges,
    annotates,
    other,
};

// The registry for a [meta].related entry's rel
enum class commentary_rel : std::uint8_t
{
    pattern,
    about,
    other,
};

// [meta].redistribution and [meta].derivation
enum class sharing_terms : std::uint8_t
{
    unstated,
    full,
    none,
};

// One [meta].related entry
struct commentary_relation
{
    commentary_rel rel = commentary_rel::other;

    // The rel as written
    std::string rel_name;

    // A qualified identifier as written
    std::string target;

    std::optional<std::string> title;

    // The artwork key that artwork notes and symbols name this entry by
    std::optional<std::string> key;

    friend bool operator==(commentary_relation const&, commentary_relation const&) = default;
};

// [meta.work], the work a commentary draws on
struct commentary_work
{
    std::optional<std::string> name;
    std::optional<std::string> author;
    commentary_type type = commentary_type::unstated;

    // The type as written, known or not
    std::optional<std::string> type_name;

    std::optional<std::string> publisher;
    std::optional<std::string> published_date;
    std::optional<std::string> isbn;
    std::optional<std::string> url;
    std::optional<std::string> rights_status;

    friend bool operator==(commentary_work const&, commentary_work const&) = default;
};

// The [meta] section, its strings as written
struct commentary_metadata
{
    std::string schema_version;
    std::optional<std::string> identifier;

    // Empty if not declared
    std::string name;

    std::optional<std::string> license;
    commentary_type type = commentary_type::unstated;

    // The type as written, known or not
    std::optional<std::string> type_name;

    std::optional<std::string> version;

    // Who wrote the text, not who edited the file
    std::optional<std::string> author;

    work_relation relation = work_relation::unstated;

    // The relation as written, known or not
    std::optional<std::string> relation_name;

    // In declared order
    std::vector<commentary_relation> related;

    std::optional<std::string> citation;
    std::optional<std::string> description;

    // As declared. effective_language() applies the default
    std::optional<std::string> default_language;

    // The identifier of the commentary this one translates
    std::optional<std::string> translates;

    std::optional<std::string> copyright;
    std::optional<std::string> attribution;
    sharing_terms redistribution = sharing_terms::unstated;
    sharing_terms derivation = sharing_terms::unstated;
    std::vector<std::string> tags;

    // nullopt if not declared
    std::optional<commentary_work> work;

    friend bool operator==(commentary_metadata const&, commentary_metadata const&) = default;
};

// default_language, else "en"
[[nodiscard]] std::string_view effective_language(commentary_metadata const& metadata) noexcept;

enum class group_family : std::uint8_t
{
    all,
    arcana,
    classes,
    suits,
    ranks,
    custom,
    identified,
};

// What a [group] entry is attached to
struct group_id
{
    group_family family = group_family::all;

    // Empty for all, and the whole qualified identifier for identified
    std::string member;

    // e.g. "all", "suits.cups", "custom.lunar" or the qualified identifier
    [[nodiscard]] std::string to_key() const;

    friend bool operator==(group_id const&, group_id const&) = default;
};

// One string, or a list of them
using text_value = std::variant<std::string, std::vector<std::string>>;

struct passage
{
    // The full dotted key, e.g. "advice.work" or "reversed.text"
    std::string key;

    text_value value;

    friend bool operator==(passage const&, passage const&) = default;
};

// An element of a card's artwork
struct symbol
{
    std::string key;
    text_value text;

    // The heading as printed
    std::optional<std::string> label;

    // The key of the related entry whose artwork this is on
    std::optional<std::string> artwork;

    friend bool operator==(symbol const&, symbol const&) = default;
};

// Text about a card's artwork as a whole
struct artwork_note
{
    // The key of the related entry whose artwork this discusses
    std::string key;

    text_value text;

    // The heading as printed
    std::optional<std::string> label;

    friend bool operator==(artwork_note const&, artwork_note const&) = default;
};

using scalar = std::variant<bool, std::int64_t, double, std::string>;
using correspondence_value = std::variant<scalar, std::vector<scalar>>;

struct correspondence
{
    // The full dotted key
    std::string key;

    correspondence_value value;

    friend bool operator==(correspondence const&, correspondence const&) = default;
};

// What a commentary says about one target, each list in document order
struct entry_content
{
    std::vector<passage> passages;
    std::vector<symbol> symbols;
    std::vector<artwork_note> artwork;
    std::vector<correspondence> correspondences;

    // The names of slots this version of the specification does not define
    std::vector<std::string> undefined_slots;

    friend bool operator==(entry_content const&, entry_content const&) = default;
};

struct card_entry
{
    card_id id;
    entry_content content;

    friend bool operator==(card_entry const&, card_entry const&) = default;
};

struct group_entry
{
    group_id id;

    // The declared members of a custom group, and empty for any other
    std::vector<card_id> cards;

    entry_content content;

    friend bool operator==(group_entry const&, group_entry const&) = default;
};

// A loaded commentary, as its file declares it
class commentary
{
  public:
    commentary() = delete;

    [[nodiscard]] std::filesystem::path const& path() const noexcept;

    [[nodiscard]] commentary_metadata const& metadata() const noexcept;

    // In document order
    [[nodiscard]] std::span<card_entry const> cards() const noexcept;

    // In document order
    [[nodiscard]] std::span<group_entry const> groups() const noexcept;

    // nullopt when this commentary has no entry for the card
    [[nodiscard]] std::optional<card_entry> find_card(card_id const& id) const;

    // nullopt when this commentary has no entry for the group
    [[nodiscard]] std::optional<group_entry> find_group(group_id const& id) const;

    // two handles are equal when they came from the same load
    [[nodiscard]] friend bool operator==(commentary const&, commentary const&) noexcept = default;

  private:
    explicit commentary(std::shared_ptr<detail::commentary_impl const> impl) noexcept
        : impl_{std::move(impl)}
    {
    }

    friend struct detail::commentary_builder;

    // Never null
    std::shared_ptr<detail::commentary_impl const> impl_;
};

}  // namespace arcana::esoterica
