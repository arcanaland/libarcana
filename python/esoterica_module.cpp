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
#include <functional>
#include <optional>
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
        .def(
            "effective_language",
            [](commentary_metadata const& self) { return std::string{self.effective_language()}; }
        )
        .def(nb::self == nb::self);  // NOLINT(misc-redundant-expression)
}

// The items by key, in document order, in a dict that refuses writes
template <typename T, typename Value>
nb::object mapping_of(std::vector<T> const& items, Value const& value)
{
    nb::dict by_key;
    for (auto const& item : items)
        by_key[nb::cast(item.key)] = nb::cast(value(item), nb::rv_policy::copy);

    return nb::module_::import_("types").attr("MappingProxyType")(by_key);
}

struct card_view
{
    using key_type = arcana::card_id;

    commentary book;

    [[nodiscard]] auto entries() const
    {
        return book.cards();
    }

    [[nodiscard]] std::optional<entry_content> find(key_type const& id) const
    {
        auto entry = book.find_card(id);
        if (!entry)
            return std::nullopt;
        return std::move(entry->content);
    }
};

struct group_view
{
    using key_type = group_id;

    commentary book;

    [[nodiscard]] auto entries() const
    {
        return book.groups();
    }

    [[nodiscard]] std::optional<group_entry> find(key_type const& id) const
    {
        return book.find_group(id);
    }
};

// Binds a view as a read-only collections.abc.Mapping
template <typename View>
void bind_mapping_view(nb::module_& m, char const* name)
{
    using key_type = typename View::key_type;

    nb::class_<View> view(m, name);
    view.def("__len__", [](View const& self) { return self.entries().size(); })
        .def(
            "__iter__",
            [](View const& self)
            {
                nb::list keys;
                for (auto const& entry : self.entries())
                    keys.append(nb::cast(entry.id, nb::rv_policy::copy));
                return nb::iter(keys);
            }
        )
        .def(
            "__contains__",
            [](View const& self, key_type const& key) { return self.find(key).has_value(); }
        )
        .def(
            "__getitem__",
            [](View const& self, key_type const& key)
            {
                auto found = self.find(key);
                if (!found)
                {
                    PyErr_SetObject(PyExc_KeyError, nb::cast(key, nb::rv_policy::copy).ptr());
                    throw nb::python_error();
                }
                return std::move(*found);
            }
        )
        .def(
            "get",
            [](View const& self, key_type const& key, nb::object fallback)
            {
                auto found = self.find(key);
                return found ? nb::cast(std::move(*found)) : std::move(fallback);
            },
            nb::arg("key"), nb::arg("default") = nb::none()
        )
        .def(
            "__eq__",
            [](nb::handle self, nb::handle other) -> nb::object
            {
                if (!nb::isinstance(other, nb::module_::import_("collections.abc").attr("Mapping")))
                    return nb::borrow(Py_NotImplemented);

                nb::handle const dict{reinterpret_cast<PyObject*>(&PyDict_Type)};
                return nb::cast(dict(self).equal(dict(other)));
            },
            nb::arg("other").none()
        );

    for (auto const& [method, type] :
         {std::pair{"keys", "KeysView"}, std::pair{"values", "ValuesView"},
          std::pair{"items", "ItemsView"}})
        view.def(
            method, [type](nb::handle self)
            { return nb::module_::import_("collections.abc").attr(type)(self); }
        );

    // Equal by value, so not hashable by identity
    view.attr("__hash__") = nb::none();

    nb::module_::import_("collections.abc").attr("Mapping").attr("register")(view);
}

void bind_entries(nb::module_& m)
{
    nb::class_<symbol>(m, "symbol")
        .def_ro("key", &symbol::key)
        .def_ro("text", &symbol::text)
        .def_ro("label", &symbol::label)
        .def_ro("artwork", &symbol::artwork)
        .def(nb::self == nb::self)  // NOLINT(misc-redundant-expression)
        .def("__repr__", [](symbol const& self) { return std::format("<symbol {}>", self.key); });

    nb::class_<artwork_note>(m, "artwork_note")
        .def_ro("key", &artwork_note::key)
        .def_ro("text", &artwork_note::text)
        .def_ro("label", &artwork_note::label)
        .def(nb::self == nb::self)  // NOLINT(misc-redundant-expression)
        .def(
            "__repr__",
            [](artwork_note const& self) { return std::format("<artwork_note {}>", self.key); }
        );

    nb::class_<entry_content>(m, "entry_content")
        .def_prop_ro(
            "passages", [](entry_content const& self)
            { return mapping_of(self.passages, [](passage const& one) { return one.value; }); },
            nb::sig("def passages(self) -> collections.abc.Mapping[str, str | list[str]]")
        )
        .def_prop_ro(
            "symbols", [](entry_content const& self)
            { return mapping_of(self.symbols, [](symbol const& one) { return one; }); },
            nb::sig("def symbols(self) -> collections.abc.Mapping[str, symbol]")
        )
        .def_prop_ro(
            "artwork", [](entry_content const& self)
            { return mapping_of(self.artwork, [](artwork_note const& one) { return one; }); },
            nb::sig("def artwork(self) -> collections.abc.Mapping[str, artwork_note]")
        )
        .def_prop_ro(
            "correspondences",
            [](entry_content const& self)
            {
                return mapping_of(
                    self.correspondences, [](correspondence const& one) { return one.value; }
                );
            },
            nb::sig(
                "def correspondences(self) -> collections.abc.Mapping[str, "
                "bool | int | float | str | list[bool | int | float | str]]"
            )
        )
        .def_ro("undefined_slots", &entry_content::undefined_slots)
        .def(nb::self == nb::self);  // NOLINT(misc-redundant-expression)

    nb::class_<group_id>(m, "group_id")
        .def(nb::init<>())
        .def(
            "__init__", [](group_id* self, group_family family, std::string member)
            { new (self) group_id{.family = family, .member = std::move(member)}; },
            nb::arg("family"), nb::arg("member") = ""
        )
        .def_ro("family", &group_id::family)
        .def_ro("member", &group_id::member)
        .def("to_key", &group_id::to_key)
        .def(nb::self == nb::self)  // NOLINT(misc-redundant-expression)
        .def(
            "__hash__", [](group_id const& self) { return std::hash<std::string>{}(self.to_key()); }
        )
        .def(
            "__repr__",
            [](group_id const& self) { return std::format("<group_id {}>", self.to_key()); }
        );

    nb::class_<group_entry>(m, "group_entry")
        .def_ro("id", &group_entry::id)
        .def_ro("cards", &group_entry::cards)
        .def_ro("content", &group_entry::content)
        .def(nb::self == nb::self);  // NOLINT(misc-redundant-expression)

    bind_mapping_view<card_view>(m, "_card_view");
    bind_mapping_view<group_view>(m, "_group_view");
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
            "cards", [](commentary const& self) { return card_view{self}; },
            nb::sig(
                "def cards(self) -> "
                "collections.abc.Mapping[arcana_tarot._core.card_id, entry_content]"
            )
        )
        .def_prop_ro(
            "groups", [](commentary const& self) { return group_view{self}; },
            nb::sig("def groups(self) -> collections.abc.Mapping[group_id, group_entry]")
        )
        .def(nb::self == nb::self);  // NOLINT(misc-redundant-expression)

    sub.def(
        "load_commentary", [](std::filesystem::path const& file)
        { return unwrap_or_raise(commentary_error_type, load_commentary(file)); }, nb::arg("file")
    );

    sub.def("is_registered_passage", &is_registered_passage, nb::arg("key"));
    sub.def("is_registered_correspondence", &is_registered_correspondence, nb::arg("key"));
}
