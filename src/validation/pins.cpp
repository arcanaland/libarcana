// SPDX-FileCopyrightText: 2026 Adam Fidel
// SPDX-License-Identifier: MIT

#include "spec_pin.hpp"

#include <arcana/validation.hpp>

#include <cstdint>
#include <span>
#include <string>
#include <string_view>

namespace arcana
{

std::string_view spec_revision(
    specification spec, std::uint8_t schema_major, std::uint8_t schema_minor
) noexcept
{
    if (!validation::has_pin(spec, schema_major, schema_minor))
        return {};

    return validation::pin_for(spec, schema_major, schema_minor).revision;
}

std::string spec_url(spec_section section)
{
    if (!validation::has_pin(section.spec, section.schema_major, section.schema_minor))
        return {};

    auto const& pin = validation::pin_for(section.spec, section.schema_major, section.schema_minor);

    constexpr std::string_view blob = "/blob/";

    std::string url;
    url.reserve(
        pin.repository.size() + blob.size() + pin.revision.size() + 1 + pin.file.size() + 1 +
        section.anchor.size()
    );

    url.append(pin.repository);
    url.append(blob);
    url.append(pin.revision);
    url.push_back('/');
    url.append(pin.file);
    url.push_back('#');
    url.append(section.anchor);

    return url;
}

std::span<spec_pin const> spec_pins() noexcept
{
    return validation::public_pins;
}

}  // namespace arcana
