// SPDX-FileCopyrightText: 2026 Adam Fidel
// SPDX-License-Identifier: MIT

#include <input_text.hpp>
#include <targets.hpp>

#include <identifiers.hpp>

#include <arcana/card.hpp>

#include <cstdlib>
#include <string>
#include <string_view>

namespace
{

std::string print(arcana::data::qualified_identifier const& id)
{
    auto text = std::string{id.realm} + "/" + std::string{id.path};
    if (!id.fragment.empty())
        text += "#" + std::string{id.fragment};

    return text;
}

}  // namespace

void arcana::fuzz::identifiers(std::span<std::byte const> input)
{
    auto const text = text_of(input);

    auto const qualified = data::parse_qualified_identifier(text);
    if (data::is_qualified_identifier(text) != qualified.has_value())
        std::abort();

    if (qualified && print(*qualified) != text)
        std::abort();

    // The parsers also refuse reserved names, so these hold in one direction
    auto const id = card_id::parse(text);
    if (id && (id->to_canonical() != text || !data::is_canonical_id(text)))
        std::abort();

    auto const reference = card_reference::parse(text);
    if (reference && (reference->to_canonical() != text || !data::is_card_reference(text)))
        std::abort();

    // is_canonical_id and is_custom_name run inside this one
    static_cast<void>(data::is_variant_reference(text));
    static_cast<void>(data::is_realm(text));
}
