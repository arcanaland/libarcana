// SPDX-FileCopyrightText: 2026 Adam Fidel
// SPDX-License-Identifier: MIT

#include "esoterica_module.hpp"

#include "raise.hpp"

#include <arcana/esoterica/commentary.hpp>
#include <arcana/esoterica/loader.hpp>
#include <arcana/esoterica/registry.hpp>

#include <nanobind/nanobind.h>
#include <nanobind/operators.h>
#include <nanobind/stl/filesystem.h>
#include <nanobind/stl/optional.h>
#include <nanobind/stl/string.h>
#include <nanobind/stl/string_view.h>
#include <nanobind/stl/variant.h>
#include <nanobind/stl/vector.h>

#include <filesystem>
#include <format>
#include <string>
#include <utility>
#include <vector>

namespace nb = nanobind;

using namespace arcana::esoterica;

namespace
{

PyObject* commentary_error_type = nullptr;

void bind_enums(nb::module_& m)
{
    nb::enum_<commentary_type>(m, "commentary_type")
        .value("unstated", commentary_type::unstated)
        .value("book", commentary_type::book)
        .value("chapter", commentary_type::chapter)
        .value("article", commentary_type::article)
        .value("webpage", commentary_type::webpage)
        .value("manuscript", commentary_type::manuscript)
        .value("document", commentary_type::document)
        .value("tradition", commentary_type::tradition)
        .value("other", commentary_type::other);

    nb::enum_<work_relation>(m, "work_relation")
        .value("unstated", work_relation::unstated)
        .value("transcribes", work_relation::transcribes)
        .value("abridges", work_relation::abridges)
        .value("annotates", work_relation::annotates)
        .value("other", work_relation::other);

    nb::enum_<commentary_rel>(m, "commentary_rel")
        .value("pattern", commentary_rel::pattern)
        .value("about", commentary_rel::about)
        .value("other", commentary_rel::other);

    nb::enum_<sharing_terms>(m, "sharing_terms")
        .value("unstated", sharing_terms::unstated)
        .value("full", sharing_terms::full)
        .value("none", sharing_terms::none);

    nb::enum_<group_family>(m, "group_family")
        .value("all", group_family::all)
        .value("arcana", group_family::arcana)
        .value("classes", group_family::classes)
        .value("suits", group_family::suits)
        .value("ranks", group_family::ranks)
        .value("custom", group_family::custom)
        .value("identified", group_family::identified);
}

void bind_metadata(nb::module_& m)
{
    nb::class_<commentary_relation>(m, "commentary_relation")
        .def(nb::init<>())
        .def_rw("rel", &commentary_relation::rel)
        .def_rw("rel_name", &commentary_relation::rel_name)
        .def_rw("target", &commentary_relation::target)
        .def_rw("title", &commentary_relation::title)
        .def_rw("key", &commentary_relation::key)
        .def(nb::self == nb::self);  // NOLINT(misc-redundant-expression)

    nb::class_<commentary_work>(m, "commentary_work")
        .def(nb::init<>())
        .def_rw("name", &commentary_work::name)
        .def_rw("author", &commentary_work::author)
        .def_rw("type", &commentary_work::type)
        .def_rw("type_name", &commentary_work::type_name)
        .def_rw("publisher", &commentary_work::publisher)
        .def_rw("published_date", &commentary_work::published_date)
        .def_rw("isbn", &commentary_work::isbn)
        .def_rw("url", &commentary_work::url)
        .def_rw("rights_status", &commentary_work::rights_status)
        .def(nb::self == nb::self);  // NOLINT(misc-redundant-expression)

    nb::class_<commentary_metadata>(m, "commentary_metadata")
        .def(nb::init<>())
        .def_rw("schema_version", &commentary_metadata::schema_version)
        .def_rw("identifier", &commentary_metadata::identifier)
        .def_rw("name", &commentary_metadata::name)
        .def_rw("license", &commentary_metadata::license)
        .def_rw("type", &commentary_metadata::type)
        .def_rw("type_name", &commentary_metadata::type_name)
        .def_rw("version", &commentary_metadata::version)
        .def_rw("author", &commentary_metadata::author)
        .def_rw("relation", &commentary_metadata::relation)
        .def_rw("relation_name", &commentary_metadata::relation_name)
        .def_rw("related", &commentary_metadata::related)
        .def_rw("citation", &commentary_metadata::citation)
        .def_rw("description", &commentary_metadata::description)
        .def_rw("default_language", &commentary_metadata::default_language)
        .def_rw("translates", &commentary_metadata::translates)
        .def_rw("copyright", &commentary_metadata::copyright)
        .def_rw("attribution", &commentary_metadata::attribution)
        .def_rw("redistribution", &commentary_metadata::redistribution)
        .def_rw("derivation", &commentary_metadata::derivation)
        .def_rw("tags", &commentary_metadata::tags)
        .def_rw("work", &commentary_metadata::work)
        .def(nb::self == nb::self);  // NOLINT(misc-redundant-expression)

    m.def(
        "effective_language", [](commentary_metadata const& metadata)
        { return std::string{effective_language(metadata)}; }, nb::arg("metadata")
    );
}

void bind_entries(nb::module_& m)
{
    nb::class_<passage>(m, "passage")
        .def(nb::init<>())
        .def_rw("key", &passage::key)
        .def_rw("value", &passage::value)
        .def(nb::self == nb::self)  // NOLINT(misc-redundant-expression)
        .def("__repr__", [](passage const& self) { return std::format("<passage {}>", self.key); });

    nb::class_<symbol>(m, "symbol")
        .def(nb::init<>())
        .def_rw("key", &symbol::key)
        .def_rw("text", &symbol::text)
        .def_rw("label", &symbol::label)
        .def_rw("artwork", &symbol::artwork)
        .def(nb::self == nb::self)  // NOLINT(misc-redundant-expression)
        .def("__repr__", [](symbol const& self) { return std::format("<symbol {}>", self.key); });

    nb::class_<artwork_note>(m, "artwork_note")
        .def(nb::init<>())
        .def_rw("key", &artwork_note::key)
        .def_rw("text", &artwork_note::text)
        .def_rw("label", &artwork_note::label)
        .def(nb::self == nb::self)  // NOLINT(misc-redundant-expression)
        .def(
            "__repr__",
            [](artwork_note const& self) { return std::format("<artwork_note {}>", self.key); }
        );

    nb::class_<correspondence>(m, "correspondence")
        .def(nb::init<>())
        .def_rw("key", &correspondence::key)
        .def_rw("value", &correspondence::value)
        .def(nb::self == nb::self)  // NOLINT(misc-redundant-expression)
        .def(
            "__repr__",
            [](correspondence const& self) { return std::format("<correspondence {}>", self.key); }
        );

    nb::class_<entry_content>(m, "entry_content")
        .def(nb::init<>())
        .def_rw("passages", &entry_content::passages)
        .def_rw("symbols", &entry_content::symbols)
        .def_rw("artwork", &entry_content::artwork)
        .def_rw("correspondences", &entry_content::correspondences)
        .def_rw("undefined_slots", &entry_content::undefined_slots)
        .def(nb::self == nb::self);  // NOLINT(misc-redundant-expression)

    nb::class_<group_id>(m, "group_id")
        .def(nb::init<>())
        .def(
            "__init__", [](group_id* self, group_family family, std::string member)
            { new (self) group_id{.family = family, .member = std::move(member)}; },
            nb::arg("family"), nb::arg("member") = ""
        )
        .def_rw("family", &group_id::family)
        .def_rw("member", &group_id::member)
        .def("to_key", &group_id::to_key)
        .def(nb::self == nb::self)  // NOLINT(misc-redundant-expression)
        .def(
            "__repr__",
            [](group_id const& self) { return std::format("<group_id {}>", self.to_key()); }
        );

    nb::class_<card_entry>(m, "card_entry")
        .def(nb::init<>())
        .def_rw("id", &card_entry::id)
        .def_rw("content", &card_entry::content)
        .def(nb::self == nb::self);  // NOLINT(misc-redundant-expression)

    nb::class_<group_entry>(m, "group_entry")
        .def(nb::init<>())
        .def_rw("id", &group_entry::id)
        .def_rw("cards", &group_entry::cards)
        .def_rw("content", &group_entry::content)
        .def(nb::self == nb::self);  // NOLINT(misc-redundant-expression)
}

}  // namespace

void bind_esoterica(nb::module_& m)
{
    nb::module_ sub = m.def_submodule("esoterica");

    nb::object const errors = nb::module_::import_("arcana_tarot._errors");
    commentary_error_type = nb::object{errors.attr("commentary_error")}.release().ptr();
    sub.attr("commentary_error") = nb::borrow(commentary_error_type);

    bind_enums(sub);
    bind_metadata(sub);
    bind_entries(sub);

    nb::class_<commentary>(sub, "commentary")
        .def_prop_ro("path", &commentary::path)
        .def_prop_ro("metadata", &commentary::metadata)
        .def_prop_ro(
            "cards", [](commentary const& self)
            { return std::vector<card_entry>(self.cards().begin(), self.cards().end()); }
        )
        .def_prop_ro(
            "groups", [](commentary const& self)
            { return std::vector<group_entry>(self.groups().begin(), self.groups().end()); }
        )
        .def("find_card", &commentary::find_card, nb::arg("id"))
        .def("find_group", &commentary::find_group, nb::arg("id"))
        .def(nb::self == nb::self);  // NOLINT(misc-redundant-expression)

    sub.def(
        "load_commentary", [](std::filesystem::path const& file)
        { return unwrap_or_raise(commentary_error_type, load_commentary(file)); }, nb::arg("file")
    );

    sub.def("is_registered_passage", &is_registered_passage, nb::arg("key"));
    sub.def("is_registered_correspondence", &is_registered_correspondence, nb::arg("key"));
}
