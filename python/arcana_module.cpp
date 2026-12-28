// SPDX-FileCopyrightText: 2026 Adam Fidel
// SPDX-License-Identifier: MIT

#include "esoterica_module.hpp"
#include "raise.hpp"

#include <arcana/assets.hpp>
#include <arcana/card.hpp>
#include <arcana/deck.hpp>
#include <arcana/error.hpp>
#include <arcana/library.hpp>
#include <arcana/loader.hpp>
#include <arcana/paths.hpp>
#include <arcana/seating.hpp>
#include <arcana/surrogate.hpp>
#include <arcana/validation.hpp>
#include <arcana/version.hpp>

#include <nanobind/nanobind.h>
#include <nanobind/ndarray.h>
#include <nanobind/operators.h>
#include <nanobind/stl/filesystem.h>
#include <nanobind/stl/map.h>
#include <nanobind/stl/optional.h>
#include <nanobind/stl/string.h>
#include <nanobind/stl/string_view.h>
#include <nanobind/stl/unordered_map.h>
#include <nanobind/stl/vector.h>

#include <cstddef>
#include <cstdint>
#include <expected>
#include <format>
#include <functional>
#include <optional>
#include <span>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

namespace nb = nanobind;

using namespace arcana;

namespace
{

PyObject* deck_error_type = nullptr;

using rgba_pixels = nb::ndarray<std::uint8_t const, nb::c_contig, nb::device::cpu>;

template <typename T>
T unwrap(std::expected<T, error> result)
{
    return unwrap_or_raise(deck_error_type, std::move(result));
}

std::string_view specification_name(specification spec)
{
    switch (spec)
    {
        case specification::deck:
            return "deck";
        case specification::esoterica:
            return "esoterica";
        case specification::spread:
            return "spread";
    }
    return "unknown";
}

std::string_view severity_name(severity level)
{
    switch (level)
    {
        case severity::pedantic:
            return "pedantic";
        case severity::info:
            return "info";
        case severity::warning:
            return "warning";
        case severity::error:
            return "error";
    }
    return "unknown";
}

template <typename T>
struct span_view
{
    std::span<T const> items;
};

using deck_summary_view = span_view<deck_summary>;

template <typename T>
void bind_span_view(nb::module_& m)
{
    nb::class_<span_view<T>>(m, "deck_summary_view")
        .def("__len__", [](span_view<T> const& self) { return self.items.size(); })
        .def(
            "__getitem__", [](span_view<T> const& self, std::size_t index) -> T const&
            { return self.items[index]; }, nb::rv_policy::reference_internal
        );
}

}  // namespace

NB_MODULE(_core, m)  // NOLINT
{
    // TODO:
    // m.doc() = "";

    m.attr("__version__") = std::string{library_version()};


    // errors
    nb::object const errors = nb::module_::import_("arcana_tarot._errors");
    deck_error_type = nb::object{errors.attr("deck_error")}.release().ptr();
    m.attr("deck_error") = nb::borrow(deck_error_type);

    nb::enum_<error_code>(m, "error_code")
        .value("not_found", error_code::not_found)
        .value("parse_error", error_code::parse_error)
        .value("io_error", error_code::io_error)
        .value("invalid_argument", error_code::invalid_argument)
        .value("unsupported_version", error_code::unsupported_version);

    nb::enum_<arcana_kind>(m, "arcana_kind")
        .value("major_arcana", arcana_kind::major_arcana)
        .value("minor_arcana", arcana_kind::minor_arcana);

    nb::enum_<suit>(m, "suit")
        .value("wands", suit::wands)
        .value("cups", suit::cups)
        .value("swords", suit::swords)
        .value("pentacles", suit::pentacles);

    nb::enum_<rank>(m, "rank")
        .value("ace", rank::ace)
        .value("two", rank::two)
        .value("three", rank::three)
        .value("four", rank::four)
        .value("five", rank::five)
        .value("six", rank::six)
        .value("seven", rank::seven)
        .value("eight", rank::eight)
        .value("nine", rank::nine)
        .value("ten", rank::ten)
        .value("page", rank::page)
        .value("knight", rank::knight)
        .value("queen", rank::queen)
        .value("king", rank::king);

    nb::enum_<card_class>(m, "card_class")
        .value("standard_major", card_class::standard_major)
        .value("custom_major", card_class::custom_major)
        .value("standard_minor", card_class::standard_minor)
        .value("custom_minor", card_class::custom_minor);

    nb::enum_<seating_outcome>(m, "seating_outcome")
        .value("undeclared", seating_outcome::undeclared)
        .value("agree", seating_outcome::agree)
        .value("reseated", seating_outcome::reseated)
        .value("unknown_pair", seating_outcome::unknown_pair);

    nb::enum_<image_kind>(m, "image_kind")
        .value("scalable", image_kind::scalable)
        .value("raster", image_kind::raster)
        .value("ansi", image_kind::ansi)
        .value("surrogate", image_kind::surrogate);

    nb::enum_<pip_style>(m, "pip_style")
        .value("unstated", pip_style::unstated)
        .value("scenic", pip_style::scenic)
        .value("emblematic", pip_style::emblematic);

    nb::enum_<sharing_terms>(m, "sharing_terms")
        .value("unstated", sharing_terms::unstated)
        .value("full", sharing_terms::full)
        .value("surrogate", sharing_terms::surrogate)
        .value("none", sharing_terms::none);

    nb::enum_<link_rel>(m, "link_rel")
        .value("homepage", link_rel::homepage)
        .value("buy", link_rel::buy)
        .value("artist", link_rel::artist)
        .value("publisher", link_rel::publisher)
        .value("source", link_rel::source)
        .value("other", link_rel::other);

    nb::enum_<deck_rel>(m, "deck_rel")
        .value("pattern", deck_rel::pattern)
        .value("surrogate_for", deck_rel::surrogate_for)
        .value("expands", deck_rel::expands)
        .value("companion", deck_rel::companion)
        .value("other", deck_rel::other);

    nb::enum_<relation_recognition>(m, "relation_recognition")
        .value("advisory", relation_recognition::advisory)
        .value("recognized", relation_recognition::recognized);

    nb::enum_<product_scheme>(m, "product_scheme")
        .value("isbn", product_scheme::isbn)
        .value("gtin", product_scheme::gtin)
        .value("publisher_sku", product_scheme::publisher_sku)
        .value("other", product_scheme::other);

    nb::enum_<name_source>(m, "name_source")
        .value("unstated", name_source::unstated)
        .value("booklet", name_source::booklet)
        .value("packaging", name_source::packaging)
        .value("publisher", name_source::publisher)
        .value("packager", name_source::packager)
        .value("other", name_source::other);

    nb::enum_<specification>(m, "specification")
        .value("deck", specification::deck)
        .value("esoterica", specification::esoterica)
        .value("spread", specification::spread);

    nb::enum_<severity>(m, "severity", nb::is_arithmetic())
        .value("pedantic", severity::pedantic)
        .value("info", severity::info)
        .value("warning", severity::warning)
        .value("error", severity::error);

    nb::enum_<phase>(m, "phase")
        .value("document", phase::document)
        .value("filesystem", phase::filesystem)
        .value("library", phase::library);

    nb::enum_<rule_state>(m, "rule_state")
        .value("checked", rule_state::checked)
        .value("pending", rule_state::pending)
        .value("deferred", rule_state::deferred);

    // --- Shape: free functions over string_view -------------------------------

    m.def("to_string", [](suit s) { return to_string(s); }, nb::arg("value"));
    m.def("to_string", [](rank r) { return to_string(r); }, nb::arg("value"));
    m.def("suit_from_string", &suit_from_string, nb::arg("text"));
    m.def("rank_from_string", &rank_from_string, nb::arg("text"));
    m.def("is_valid_identifier", &is_valid_identifier, nb::arg("text"));
    m.def("is_custom_name", &is_custom_name, nb::arg("text"));

    // --- Shape: aggregate of strings and optionals ----------------------------

    nb::class_<error>(m, "error")
        .def(nb::init<>())
        .def_rw("code", &error::code)
        .def_rw("message", &error::message);

    nb::class_<card_id>(m, "card_id")
        .def_ro("cls", &card_id::cls)
        .def_ro("number", &card_id::number)
        .def_ro("standard_suit", &card_id::standard_suit)
        .def_ro("standard_rank", &card_id::standard_rank)
        .def_ro("suit_key", &card_id::suit_key)
        .def_ro("custom_id", &card_id::custom_id)
        .def_static("standard_major", &card_id::standard_major, nb::arg("number"))
        .def_static(
            "standard_minor", &card_id::standard_minor, nb::arg("standard_suit"),
            nb::arg("standard_rank")
        )
        .def_static("custom_major", &card_id::custom_major, nb::arg("custom_id"))
        .def_static(
            "custom_minor", &card_id::custom_minor, nb::arg("suit_key"), nb::arg("custom_id")
        )
        .def("is_major", &card_id::is_major)
        .def("kind", &card_id::kind)
        .def("is_custom", &card_id::is_custom)
        .def("to_canonical", &card_id::to_canonical)
        // Shape: std::expected on a static factory.
        .def_static(
            "parse", [](std::string_view canonical) { return unwrap(card_id::parse(canonical)); },
            nb::arg("canonical_id")
        )
        .def(nb::self == nb::self)  // NOLINT(misc-redundant-expression)
        .def(
            "__hash__",
            [](card_id const& self) { return std::hash<std::string>{}(self.to_canonical()); }
        )
        .def(
            "__repr__", [](card_id const& self) { return "<card_id " + self.to_canonical() + ">"; }
        );

    nb::class_<card_reference>(m, "card_reference")
        .def_ro("card", &card_reference::card)
        .def_ro("variant_key", &card_reference::variant_key)
        .def("to_canonical", &card_reference::to_canonical)
        .def_static(
            "parse", [](std::string_view text) { return unwrap(card_reference::parse(text)); },
            nb::arg("text")
        )
        .def(nb::self == nb::self)  // NOLINT(misc-redundant-expression)
        .def(
            "__hash__",
            [](card_reference const& self) { return std::hash<std::string>{}(self.to_canonical()); }
        )
        .def(
            "__repr__", [](card_reference const& self)
            { return "<card_reference " + self.to_canonical() + ">"; }
        );

    nb::class_<seat>(m, "seat").def_ro("at", &seat::at).def_ro("outcome", &seat::outcome);

    m.def(
        "seat_card", &seat_card, nb::arg("id"), nb::arg("from_pattern"), nb::arg("to_pattern"),
        "Where to seat a major arcana ID between patterns."
    );

    nb::class_<rgb8>(m, "rgb8")
        .def(
            "__init__", [](rgb8* self, std::uint8_t r, std::uint8_t g, std::uint8_t b)
            { new (self) rgb8{.r = r, .g = g, .b = b}; }, nb::arg("r"), nb::arg("g"), nb::arg("b")
        )
        .def_static(
            "from_hex",
            [](std::string_view text)
            {
                auto const color = rgb8::from_hex(text);
                if (!color)
                    throw nb::value_error(
                        std::format("'{}' is not # and six lower-case hex digits", text).c_str()
                    );
                return *color;
            },
            nb::arg("text")
        )
        .def_ro("r", &rgb8::r)
        .def_ro("g", &rgb8::g)
        .def_ro("b", &rgb8::b)
        .def_prop_ro("hex", &rgb8::to_hex)
        .def(nb::self == nb::self)  // NOLINT(misc-redundant-expression)
        .def("__hash__", [](rgb8 const& self) { return std::hash<std::string>{}(self.to_hex()); })
        .def("__repr__", [](rgb8 const& self) { return std::format("rgb8('{}')", self.to_hex()); });

    static std::string const from_rgba_signature = std::format(
        "def from_rgba(data: collections.abc.Buffer, width: int, height: int, *, "
        "max_colors: int = {}) -> surrogate_file",
        default_max_colors
    );

    nb::class_<surrogate_file>(m, "surrogate_file")
        .def(
            "__init__",
            [](surrogate_file* self, std::vector<rgb8> palette, std::vector<double> palette_weights,
               std::optional<std::string> thumbhash)
            {
                new (self) surrogate_file{
                    .palette = std::move(palette),
                    .palette_weights = std::move(palette_weights),
                    .thumbhash = std::move(thumbhash),
                };
            },
            nb::arg("palette") = std::vector<rgb8>{},
            nb::arg("palette_weights") = std::vector<double>{}, nb::arg("thumbhash") = nb::none()
        )
        .def_ro("palette", &surrogate_file::palette)
        .def_ro("palette_weights", &surrogate_file::palette_weights)
        .def_ro("thumbhash", &surrogate_file::thumbhash)
        .def("to_toml", [](surrogate_file const& self) { return unwrap(self.to_toml()); })
        .def_static(
            "from_rgba",
            [](rgba_pixels const& data, int width, int height, int max_colors)
            {
                auto const bytes = std::as_bytes(std::span{data.data(), data.size()});
                std::expected<surrogate_file, error> result;
                {
                    // release the GIL because this might be a while
                    nb::gil_scoped_release const released;
                    result = surrogate_file::from_rgba(
                        bytes, width, height, extract_options{.max_colors = max_colors}
                    );
                }
                return unwrap(std::move(result));
            },
            nb::arg("data"), nb::arg("width"), nb::arg("height"), nb::kw_only(),
            nb::arg("max_colors") = default_max_colors, nb::sig(from_rgba_signature.c_str())
        )
        .def(nb::self == nb::self);  // NOLINT(misc-redundant-expression)

    m.def(
        "read_surrogate_file", [](std::filesystem::path const& path)
        { return unwrap(read_surrogate_file(path)); }, nb::arg("path")
    );

    m.def(
        "write_card_surrogate",
        [](std::filesystem::path const& deck_root, card_id const& id,
           surrogate_file const& surrogate, std::optional<std::string_view> variant_key)
        { return unwrap(write_card_surrogate(deck_root, id, surrogate, variant_key)); },
        nb::arg("deck_root"), nb::arg("id"), nb::arg("surrogate"),
        nb::arg("variant_key") = nb::none()
    );

    m.def(
        "write_card_back_surrogate",
        [](std::filesystem::path const& deck_root, std::string_view design_key,
           surrogate_file const& surrogate)
        { return unwrap(write_card_back_surrogate(deck_root, design_key, surrogate)); },
        nb::arg("deck_root"), nb::arg("design_key"), nb::arg("surrogate")
    );

    m.def(
        "write_card_image",
        [](std::filesystem::path const& deck_root, std::string_view image_root,
           card_reference const& ref, std::filesystem::path const& source)
        { return unwrap(write_card_image(deck_root, image_root, ref, source)); },
        nb::arg("deck_root"), nb::arg("image_root"), nb::arg("ref"), nb::arg("source")
    );

    m.def(
        "write_card_back_image",
        [](std::filesystem::path const& deck_root, std::string_view image_root,
           std::string_view design_key, std::filesystem::path const& source)
        { return unwrap(write_card_back_image(deck_root, image_root, design_key, source)); },
        nb::arg("deck_root"), nb::arg("image_root"), nb::arg("design_key"), nb::arg("source")
    );

    // Shape: std::filesystem::path
    nb::class_<card_image>(m, "card_image")
        .def(nb::init<>())
        .def_rw("source_dir", &card_image::source_dir)
        .def_rw("path", &card_image::path)
        .def_rw("kind", &card_image::kind)
        .def_rw("height", &card_image::height)
        .def_rw("lines", &card_image::lines)
        .def_rw("variant_key", &card_image::variant_key)
        .def_rw("surrogate", &card_image::surrogate);

    nb::class_<origin_term>(m, "origin_term")
        .def(nb::init<>())
        .def_rw("system", &origin_term::system)
        .def_rw("term", &origin_term::term)
        .def(nb::self == nb::self)  // NOLINT(misc-redundant-expression)
        .def(
            "__repr__", [](origin_term const& self)
            { return "<origin_term " + self.system + "=" + self.term + ">"; }
        );

    nb::enum_<oars_level>(m, "oars_level", nb::is_arithmetic())
        .value("none", oars_level::none)
        .value("mild", oars_level::mild)
        .value("moderate", oars_level::moderate)
        .value("intense", oars_level::intense);

    nb::enum_<oars_attribute> attribute_enum(m, "oars_attribute");
    for (auto const& info : oars_attributes)
        attribute_enum.value(info.key.data(), info.attribute);

    nb::class_<rating_descriptor>(m, "rating_descriptor")
        .def(nb::init<>())
        .def_rw("key", &rating_descriptor::key)
        .def_rw("value", &rating_descriptor::value)
        .def(nb::self == nb::self);  // NOLINT(misc-redundant-expression)

    nb::class_<oars_rating> oars(m, "oars_rating");
    oars.def(nb::init<>()).def_rw("artwork_complete", &oars_rating::artwork_complete);
    for (auto const& info : oars_attributes)
        oars.def_rw(info.key.data(), info.member);
    oars.def_rw("untyped", &oars_rating::untyped)
        .def("__getitem__", &oars_rating::operator[], nb::arg("attribute"))
        .def(
            "items",
            [](oars_rating const& self)
            {
                nb::typed<nb::list, nb::typed<nb::tuple, oars_attribute, std::optional<oars_level>>>
                    items;
                for (auto const& info : oars_attributes)
                    items.append(nb::make_tuple(info.attribute, self.*info.member));
                return items;
            }
        )
        .def(nb::self == nb::self);  // NOLINT(misc-redundant-expression)

    nb::class_<content_rating_system>(m, "content_rating_system")
        .def(nb::init<>())
        .def_rw("name", &content_rating_system::name)
        .def_rw("artwork_complete", &content_rating_system::artwork_complete)
        .def_rw("descriptors", &content_rating_system::descriptors)
        .def(nb::self == nb::self);  // NOLINT(misc-redundant-expression)

    nb::class_<content_ratings>(m, "content_ratings")
        .def(nb::init<>())
        .def_rw("oars", &content_ratings::oars)
        .def_rw("other", &content_ratings::other)
        .def("__bool__", [](content_ratings const& self) { return !self.empty(); })
        .def(nb::self == nb::self);  // NOLINT(misc-redundant-expression)

    nb::class_<oars_attribute_info>(m, "oars_attribute_info")
        .def_ro("attribute", &oars_attribute_info::attribute)
        .def_ro("key", &oars_attribute_info::key)
        .def_ro("oars_id", &oars_attribute_info::oars_id)
        .def_ro("applies_to_decks", &oars_attribute_info::applies_to_decks);

    nb::list attribute_rows;
    for (auto const& info : oars_attributes)
        attribute_rows.append(nb::cast(info, nb::rv_policy::copy));
    m.attr("oars_attributes") = nb::tuple(attribute_rows);

    nb::class_<supplied_name>(m, "supplied_name")
        .def(nb::init<>())
        .def_rw("text", &supplied_name::text)
        .def_rw("lang", &supplied_name::lang)
        .def_rw("source", &supplied_name::source)
        .def_rw("source_name", &supplied_name::source_name)
        .def(nb::self == nb::self);  // NOLINT(misc-redundant-expression)

    nb::class_<artwork_declaration>(m, "artwork_declaration")
        .def(nb::init<>())
        .def_rw("name", &artwork_declaration::name)
        .def_rw("alt_text", &artwork_declaration::alt_text)
        .def_rw("number", &artwork_declaration::number)
        .def_rw("unnumbered", &artwork_declaration::unnumbered)
        .def_rw("unnamed", &artwork_declaration::unnamed)
        .def_rw("supplied", &artwork_declaration::supplied)
        .def_rw("inscription", &artwork_declaration::inscription)
        .def_rw("artwork_language", &artwork_declaration::artwork_language)
        .def_rw("image", &artwork_declaration::image)
        .def_rw("content_rating", &artwork_declaration::content_rating)
        .def(nb::self == nb::self);  // NOLINT(misc-redundant-expression)

    // Inherits artwork_declaration's members rather than rebinding them
    nb::class_<card_declaration, artwork_declaration>(m, "card_declaration")
        .def(nb::init<>())
        .def_rw("position", &card_declaration::position)
        .def_rw("default_variant", &card_declaration::default_variant)
        .def(nb::self == nb::self);  // NOLINT(misc-redundant-expression)

    nb::class_<card_variant>(m, "card_variant")
        .def(nb::init<>())
        .def_rw("key", &card_variant::key)
        .def_rw("display_name", &card_variant::display_name)
        .def_rw("declared", &card_variant::declared)
        .def_rw("alt_text", &card_variant::alt_text)
        .def_rw("origin", &card_variant::origin)
        .def(nb::self == nb::self)  // NOLINT(misc-redundant-expression)
        .def(
            "__repr__", [](card_variant const& self) { return "<card_variant " + self.key + ">"; }
        );

    nb::class_<card>(m, "card")
        .def(nb::init<>())
        // A copy, so that assigning to it leaves an id already used as a key alone
        .def_prop_rw(
            "id", [](card const& self) { return self.id; },
            [](card& self, card_id const& id) { self.id = id; }
        )
        .def_rw("display_name", &card::display_name)
        .def_rw("declared", &card::declared)
        .def_rw("display_suit", &card::display_suit)
        .def_rw("display_rank", &card::display_rank)
        .def_rw("number", &card::number)
        .def_rw("position", &card::position)
        .def_rw("alt_text", &card::alt_text)
        .def_rw("origin", &card::origin)
        // Shape: std::vector<T> by value.
        .def_rw("images", &card::images)
        .def_rw("default_variant", &card::default_variant)
        .def_rw("variants", &card::variants)
        .def("canonical_id", &card::canonical_id)
        .def("variant_keys", &card::variant_keys)
        .def("images_for_variant", &card::images_for_variant, nb::arg("variant_key"))
        // Each accessor is bound twice, once per C++ overload: the bare form and
        // the one that takes a variant key. The static_casts pick the overload.
        .def(
            "best_raster_for_height",
            static_cast<std::optional<card_image> (card::*)(int) const>(
                &card::best_raster_for_height
            ),
            nb::arg("target_height")
        )
        .def(
            "best_raster_for_height",
            static_cast<std::optional<card_image> (card::*)(int, std::string_view) const>(
                &card::best_raster_for_height
            ),
            nb::arg("target_height"), nb::arg("variant_key")
        )
        .def(
            "best_ansi_for_lines",
            static_cast<std::optional<card_image> (card::*)(int) const>(&card::best_ansi_for_lines),
            nb::arg("target_lines")
        )
        .def(
            "best_ansi_for_lines",
            static_cast<std::optional<card_image> (card::*)(int, std::string_view) const>(
                &card::best_ansi_for_lines
            ),
            nb::arg("target_lines"), nb::arg("variant_key")
        )
        .def(
            "scalable_image",
            static_cast<std::optional<card_image> (card::*)() const>(&card::scalable_image)
        )
        .def(
            "scalable_image",
            static_cast<std::optional<card_image> (card::*)(std::string_view) const>(
                &card::scalable_image
            ),
            nb::arg("variant_key")
        )
        .def(
            "surrogate", [](card const& self, std::optional<std::string_view> variant_key)
            { return variant_key ? self.surrogate(*variant_key) : self.surrogate(); },
            nb::arg("variant_key") = nb::none()
        );

    nb::class_<suit_declaration>(m, "suit_declaration")
        .def(nb::init<>())
        .def_rw("name", &suit_declaration::name)
        .def_rw("name_template", &suit_declaration::name_template);

    nb::class_<suit_info>(m, "suit_info")
        .def(nb::init<>())
        .def_rw("key", &suit_info::key)
        .def_rw("name", &suit_info::name)
        .def_rw("ranks", &suit_info::ranks)
        .def_rw("standard", &suit_info::standard)
        .def_rw("excluded", &suit_info::excluded)
        .def_rw("declared", &suit_info::declared);

    nb::class_<rank_declaration>(m, "rank_declaration")
        .def(nb::init<>())
        .def_rw("name", &rank_declaration::name);

    nb::class_<rank_info>(m, "rank_info")
        .def(nb::init<>())
        .def_rw("key", &rank_info::key)
        .def_rw("name", &rank_info::name)
        .def_rw("declared", &rank_info::declared);

    nb::class_<card_back_declaration>(m, "card_back_declaration")
        .def(nb::init<>())
        .def_rw("name", &card_back_declaration::name)
        .def_rw("alt_text", &card_back_declaration::alt_text)
        .def_rw("inscription", &card_back_declaration::inscription)
        .def_rw("artwork_language", &card_back_declaration::artwork_language)
        .def_rw("reversible", &card_back_declaration::reversible)
        .def_rw("image", &card_back_declaration::image)
        .def_rw("content_rating", &card_back_declaration::content_rating)
        .def(nb::self == nb::self);  // NOLINT(misc-redundant-expression)

    nb::class_<card_back_design>(m, "card_back_design")
        .def(nb::init<>())
        .def_rw("id", &card_back_design::id)
        .def_rw("name", &card_back_design::name)
        .def_rw("image_ref", &card_back_design::image_ref)
        .def_rw("image", &card_back_design::image)
        .def_rw("description", &card_back_design::description)
        .def_rw("alt_text", &card_back_design::alt_text)
        .def_rw("origin", &card_back_design::origin)
        .def_rw("declared", &card_back_design::declared)
        .def_rw("declaration", &card_back_design::declaration)
        .def_rw("surrogate", &card_back_design::surrogate)
        .def_rw("images", &card_back_design::images)
        .def(
            "best_raster_for_height", &card_back_design::best_raster_for_height,
            nb::arg("target_height")
        )
        .def("best_ansi_for_lines", &card_back_design::best_ansi_for_lines, nb::arg("target_lines"))
        .def("scalable_image", &card_back_design::scalable_image);

    nb::class_<card_size>(m, "card_size")
        .def(nb::init<>())
        .def_rw("width", &card_size::width)
        .def_rw("height", &card_size::height)
        .def(nb::self == nb::self);  // NOLINT(misc-redundant-expression)

    nb::class_<deck_link>(m, "deck_link")
        .def(nb::init<>())
        .def_rw("rel", &deck_link::rel)
        .def_rw("rel_name", &deck_link::rel_name)
        .def_rw("url", &deck_link::url)
        .def_rw("title", &deck_link::title)
        .def(nb::self == nb::self);  // NOLINT(misc-redundant-expression)

    nb::class_<deck_relation>(m, "deck_relation")
        .def(nb::init<>())
        .def_rw("rel", &deck_relation::rel)
        .def_rw("rel_name", &deck_relation::rel_name)
        .def_rw("target", &deck_relation::target)
        .def_rw("title", &deck_relation::title)
        .def(nb::self == nb::self);  // NOLINT(misc-redundant-expression)

    nb::class_<product_id>(m, "product_id")
        .def(nb::init<>())
        .def_rw("scheme", &product_id::scheme)
        .def_rw("scheme_name", &product_id::scheme_name)
        .def_rw("value", &product_id::value)
        .def(nb::self == nb::self);  // NOLINT(misc-redundant-expression)

    nb::class_<string_terms>(m, "string_terms")
        .def(nb::init<>())
        .def_rw("source", &string_terms::source)
        .def_rw("origin", &string_terms::origin)
        .def_rw("license", &string_terms::license)
        .def_rw("license_files", &string_terms::license_files)
        .def_rw("copyright", &string_terms::copyright)
        .def_rw("rights_status", &string_terms::rights_status)
        .def_rw("attribution", &string_terms::attribution)
        .def(nb::self == nb::self);  // NOLINT(misc-redundant-expression)

    nb::class_<deck_metadata>(m, "deck_metadata")
        .def(nb::init<>())
        .def_rw("identifier", &deck_metadata::identifier)
        .def_rw("schema_version", &deck_metadata::schema_version)
        .def_rw("name", &deck_metadata::name)
        .def_rw("version", &deck_metadata::version)
        .def_rw("icon", &deck_metadata::icon)
        .def_rw("creator", &deck_metadata::creator)
        .def_rw("artist", &deck_metadata::artist)
        .def_rw("license", &deck_metadata::license)
        .def_rw("attribution", &deck_metadata::attribution)
        .def_rw("description", &deck_metadata::description)
        .def_rw("publisher", &deck_metadata::publisher)
        .def_rw("website", &deck_metadata::website)
        .def_rw("aspect_ratio", &deck_metadata::aspect_ratio)
        .def_rw("tags", &deck_metadata::tags)
        .def_rw("origin", &deck_metadata::origin)
        .def_rw("related", &deck_metadata::related)
        .def_rw("pips", &deck_metadata::pips)
        .def_rw("default_language", &deck_metadata::default_language)
        .def_rw("metadata_language", &deck_metadata::metadata_language)
        .def_rw("artwork_language", &deck_metadata::artwork_language)
        .def_rw("card_size_mm", &deck_metadata::card_size_mm)
        .def_rw("packager", &deck_metadata::packager)
        .def_rw("license_files", &deck_metadata::license_files)
        .def_rw("copyright", &deck_metadata::copyright)
        .def_rw("rights_status", &deck_metadata::rights_status)
        .def_rw("redistribution", &deck_metadata::redistribution)
        .def_rw("derivation", &deck_metadata::derivation)
        .def_rw("published_date", &deck_metadata::published_date)
        .def_rw("product_ids", &deck_metadata::product_ids)
        .def_rw("content_rating", &deck_metadata::content_rating)
        .def_rw("links", &deck_metadata::links)
        // Populated only for a 1.0 deck; 2.0 states neither
        .def_rw("created_date", &deck_metadata::created_date)
        .def_rw("updated_date", &deck_metadata::updated_date);

    m.def("schema_major", &schema_major, nb::arg("metadata"));
    m.def(
        "effective_metadata_language", [](deck_metadata const& metadata)
        { return std::string{effective_metadata_language(metadata)}; }, nb::arg("metadata")
    );
    m.def("recognition", &recognition, nb::arg("rel"));

    nb::class_<deck_summary>(m, "deck_summary")
        .def(nb::init<>())
        .def_rw("directory_name", &deck_summary::directory_name)
        .def_rw("path", &deck_summary::path)
        .def_rw("identifier", &deck_summary::identifier)
        .def_rw("name", &deck_summary::name)
        .def_rw("version", &deck_summary::version)
        .def_rw("artist", &deck_summary::artist)
        .def_rw("icon", &deck_summary::icon)
        .def_rw("card_count", &deck_summary::card_count);

    nb::class_<malformed_deck>(m, "malformed_deck")
        .def(nb::init<>())
        .def_rw("directory_name", &malformed_deck::directory_name)
        .def_rw("path", &malformed_deck::path)
        .def_rw("problem", &malformed_deck::problem);

    // --- Shape: a copyable handle over immutable shared state -----------------

    nb::class_<deck>(m, "deck")
        .def_prop_ro("root_path", &deck::root_path)
        .def_prop_ro("metadata", &deck::metadata)
        .def_prop_ro(
            "cards", [](deck const& self)
            { return std::vector<card>(self.cards().begin(), self.cards().end()); }
        )
        .def_prop_ro(
            "suits", [](deck const& self)
            { return std::vector<suit_info>(self.suits().begin(), self.suits().end()); }
        )
        .def_prop_ro(
            "ranks", [](deck const& self)
            { return std::vector<rank_info>(self.ranks().begin(), self.ranks().end()); }
        )
        .def_prop_ro(
            "strings",
            [](deck const& self) -> std::optional<string_terms> { return self.strings(); }
        )
        .def_prop_ro(
            "minor_arcana_name_template",
            [](deck const& self) -> std::optional<std::string>
            {
                if (auto const name_template = self.minor_arcana_name_template())
                    return std::string{*name_template};
                return std::nullopt;
            }
        )
        .def_prop_ro("default_card_back", &deck::default_card_back)
        .def_prop_ro(
            "card_backs",
            [](deck const& self)
            {
                return std::vector<card_back_design>(
                    self.card_backs().begin(), self.card_backs().end()
                );
            }
        )
        .def(nb::self == nb::self)
        .def("default_card_back_design", &deck::default_card_back_design)
        .def("cards_of_kind", &deck::cards_of_kind, nb::arg("kind"))
        .def("cards_in_suit", &deck::cards_in_suit, nb::arg("key"))
        .def("find_card", &deck::find_card, nb::arg("id"))
        .def("random_card", &deck::random_card, nb::arg("seed"))
        .def("exclusion_reason", &deck::exclusion_reason, nb::arg("canonical_id"))
        .def("source_toml", &deck::source_toml)
        .def("is_surrogate_deck", &deck::is_surrogate_deck);

    m.def(
        "load_deck",
        [](std::filesystem::path const& deck_directory, std::vector<std::string> const& languages)
        { return unwrap(load_deck(deck_directory, languages)); }, nb::arg("deck_directory"),
        nb::arg("languages") = std::vector<std::string>{}
    );

    // --- Shape: the span view -------------------------------------------------

    bind_span_view<deck_summary>(m);

    // --- Shape: class with private state, invariants and a mutable cache ------

    nb::class_<library_options>(m, "library_options")
        .def(
            "__init__",
            [](library_options* self, std::vector<std::filesystem::path> roots,
               std::optional<std::filesystem::path> reference_deck,
               std::vector<std::string> languages)
            {
                new (self) library_options{
                    .roots = std::move(roots),
                    .reference_deck = std::move(reference_deck),
                    .languages = std::move(languages),
                };
            },
            nb::arg("roots") = std::vector<std::filesystem::path>{},
            nb::arg("reference_deck") = nb::none(),
            nb::arg("languages") = std::vector<std::string>{}
        )
        .def_rw("roots", &library_options::roots)
        .def_rw("reference_deck", &library_options::reference_deck)
        .def_rw("languages", &library_options::languages);

    nb::class_<deck_library>(m, "deck_library")
        .def(nb::init<library_options>(), nb::arg("options") = library_options{})

        // copy decks to Python instead of passing a span
        .def(
            "decks", [](deck_library const& self)
            { return std::vector<deck_summary>(self.decks().begin(), self.decks().end()); }
        )
        .def(
            "malformed_decks",
            [](deck_library const& self)
            {
                return std::vector<malformed_deck>(
                    self.malformed_decks().begin(), self.malformed_decks().end()
                );
            }
        )
        .def(
            "roots", [](deck_library const& self)
            { return std::vector<std::filesystem::path>(self.roots().begin(), self.roots().end()); }
        )
        .def(
            "languages", [](deck_library const& self)
            { return std::vector<std::string>(self.languages().begin(), self.languages().end()); }
        )

        .def(
            "decks_view", [](deck_library const& self) { return deck_summary_view{self.decks()}; },
            nb::rv_policy::move, nb::keep_alive<0, 1>()
        )

        .def("reference", &deck_library::reference)
        .def("reference_path", &deck_library::reference_path)
        .def("find", &deck_library::find, nb::arg("directory_name"))
        .def("find_all_by_identifier", &deck_library::find_all_by_identifier, nb::arg("identifier"))

        .def(
            "load", [](deck_library const& self, std::string_view directory_name)
            { return unwrap(self.load(directory_name)); }, nb::arg("directory_name")
        )
        .def(
            "load_external",
            [](deck_library const& self, std::filesystem::path const& deck_directory)
            { return unwrap(self.load_external(deck_directory)); }, nb::arg("deck_directory")
        )
        .def(
            "load_reference", [](deck_library const& self) { return unwrap(self.load_reference()); }
        )

        .def("refresh", &deck_library::refresh);

    // --- Validation: read-only views over the static catalogue ---------------

    nb::class_<spec_section>(m, "spec_section")
        .def_ro("schema_major", &spec_section::schema_major)
        .def_ro("anchor", &spec_section::anchor)
        .def_ro("spec", &spec_section::spec)
        .def_ro("schema_minor", &spec_section::schema_minor);

    nb::class_<schema_range>(m, "schema_range")
        .def_ro("min", &schema_range::min)
        .def_ro("max", &schema_range::max)
        .def("contains", &schema_range::contains, nb::arg("major"))
        .def(
            "__repr__", [](schema_range const& self)
            { return std::format("<schema_range {}-{}>", self.min, self.max); }
        );

    nb::class_<spec_pin>(m, "spec_pin")
        .def_ro("schema_major", &spec_pin::schema_major)
        .def_ro("revision", &spec_pin::revision)
        .def_ro("label", &spec_pin::label)
        .def_ro("spec", &spec_pin::spec)
        .def_ro("schema_minor", &spec_pin::schema_minor)
        .def(
            "__repr__",
            [](spec_pin const& self)
            {
                return std::format(
                    "<spec_pin {} {}.{} {}>", specification_name(self.spec), self.schema_major,
                    self.schema_minor, self.label
                );
            }
        );

    nb::class_<rule>(m, "rule")
        .def_ro("code", &rule::code)
        .def_ro("default_level", &rule::default_level)
        .def_ro("area", &rule::area)
        .def_ro("needs", &rule::needs)
        .def_ro("explanation", &rule::explanation)
        .def_ro("applies_to", &rule::applies_to)
        .def_ro("experimental", &rule::experimental)
        .def_ro("spec", &rule::spec)
        .def_ro("since_minor", &rule::since_minor)
        .def(
            "citations",
            [](rule const& self)
            {
                auto const all = self.citations();
                return std::vector<spec_section>(all.begin(), all.end());
            }
        )
        .def(
            "__repr__", [](rule const& self)
            { return std::format("<rule {} {}>", self.code, severity_name(self.default_level)); }
        );

    nb::class_<diagnostic>(m, "diagnostic")
        .def_ro("level", &diagnostic::level)
        .def_ro("code", &diagnostic::code)
        .def_ro("message", &diagnostic::message)
        .def_ro("card", &diagnostic::card)
        .def_ro("path", &diagnostic::path)
        .def_ro("key", &diagnostic::key)
        .def_ro("spec", &diagnostic::spec)
        .def(
            "__repr__",
            [](diagnostic const& self)
            {
                auto repr = std::format("<diagnostic {} {}", self.code, severity_name(self.level));
                if (self.card)
                    repr += std::format(" card={}", *self.card);
                if (self.key)
                    repr += std::format(" key={}", *self.key);
                return repr + ">";
            }
        );

    m.def(
        "rules",
        [](std::optional<specification> spec)
        {
            std::vector<rule const*> all;
            for (auto const& one : spec ? rules(*spec) : rules())
                all.push_back(&one);
            return all;
        },
        nb::arg("spec") = nb::none(), nb::rv_policy::reference
    );
    m.def(
        "find_rule",
        [](std::string_view code, specification spec) { return find_rule(spec, code); },
        nb::arg("code"), nb::arg("spec") = specification::deck, nb::rv_policy::reference,
        nb::sig("def find_rule(code: str, spec: specification = specification.deck) -> rule | None")
    );
    m.def(
        "state_of", [](std::string_view code, specification spec) { return state_of(spec, code); },
        nb::arg("code"), nb::arg("spec") = specification::deck
    );
    m.def(
        "spec_revision",
        [](std::uint8_t schema_major, specification spec, std::uint8_t schema_minor)
        { return std::string{spec_revision(spec, schema_major, schema_minor)}; },
        nb::arg("schema_major"), nb::arg("spec") = specification::deck, nb::arg("schema_minor") = 0
    );
    m.def("spec_url", &spec_url, nb::arg("section"));
    m.def(
        "spec_pins",
        []
        {
            auto const all = spec_pins();
            return std::vector<spec_pin>(all.begin(), all.end());
        }
    );
    m.def("validate", &validate, nb::arg("deck"), nb::call_guard<nb::gil_scoped_release>());

    // --- Paths ----------------------------------------------------------------

    m.def("deck_library_path", &paths::deck_library_path, nb::arg("home") = std::nullopt);

    bind_esoterica(m);
}
