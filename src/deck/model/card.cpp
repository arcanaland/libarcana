// SPDX-FileCopyrightText: 2026 Adam Fidel
// SPDX-License-Identifier: MIT

#include <arcana/card.hpp>

#include "image_selection.hpp"

#include <algorithm>
#include <cstddef>

namespace arcana
{

namespace
{

// The artwork carrying `key`, where nullopt means the unsuffixed file
std::vector<card_image> images_with_key(
    std::vector<card_image> const& images, std::optional<std::string_view> key
)
{
    std::vector<card_image> found;

    for (auto const& image : images)
        if (image.variant_key.has_value() == key.has_value() &&
            (!key || *image.variant_key == *key))
            found.push_back(image);

    return found;
}

// The card's default artwork
std::vector<card_image> default_images(card const& c)
{
    if (c.default_variant)
    {
        auto declared = images_with_key(c.images, std::string_view{*c.default_variant});
        if (!declared.empty())
            return declared;
    }

    return images_with_key(c.images, std::nullopt);
}

std::optional<surrogate_file> surrogate_of(std::vector<card_image> const& images)
{
    auto const found = std::ranges::find(images, image_kind::surrogate, &card_image::kind);

    if (found == images.end())
        return std::nullopt;

    return found->surrogate;
}

}  // namespace

std::string card::canonical_id() const
{
    return id.to_canonical();
}

std::vector<std::string> card::variant_keys() const
{
    std::vector<std::string> keys;

    for (auto const& image : images)
        if (image.variant_key && std::ranges::find(keys, *image.variant_key) == keys.end())
            keys.push_back(*image.variant_key);

    std::ranges::sort(keys);
    return keys;
}

std::vector<card_image> card::images_for_variant(std::string_view variant_key) const
{
    auto requested = images_with_key(images, variant_key);

    return requested.empty() ? default_images(*this) : requested;
}

std::optional<card_image> card::scalable_image() const
{
    return detail::scalable_image(default_images(*this));
}

std::optional<card_image> card::scalable_image(std::string_view variant_key) const
{
    return detail::scalable_image(images_for_variant(variant_key));
}

std::optional<surrogate_file> card::surrogate() const
{
    return surrogate_of(default_images(*this));
}

std::optional<surrogate_file> card::surrogate(std::string_view variant_key) const
{
    return surrogate_of(images_for_variant(variant_key));
}

std::optional<card_image> card::best_raster_for_height(int target_height) const
{
    return detail::best_raster_for_height(default_images(*this), target_height);
}

std::optional<card_image> card::best_raster_for_height(
    int target_height, std::string_view variant_key
) const
{
    return detail::best_raster_for_height(images_for_variant(variant_key), target_height);
}

std::optional<card_image> card::best_ansi_for_lines(int target_lines) const
{
    return detail::best_ansi_for_lines(default_images(*this), target_lines);
}

std::optional<card_image> card::best_ansi_for_lines(
    int target_lines, std::string_view variant_key
) const
{
    return detail::best_ansi_for_lines(images_for_variant(variant_key), target_lines);
}

namespace
{

// The attributes that describe app capabilities, not content
constexpr std::size_t oars_capability_count = 7;

constexpr bool oars_table_is_well_formed()
{
    std::size_t capabilities = 0;

    for (std::size_t i = 0; i < oars_attributes.size(); ++i)
    {
        auto const& info = oars_attributes[i];

        if (info.attribute != static_cast<oars_attribute>(i))
            return false;

        if (info.key.size() != info.oars_id.size())
            return false;

        for (std::size_t at = 0; at < info.key.size(); ++at)
            if (info.oars_id[at] != (info.key[at] == '_' ? '-' : info.key[at]))
                return false;

        if (!info.applies_to_decks)
            ++capabilities;
    }

    return capabilities == oars_capability_count;
}

static_assert(
    oars_attributes.size() == static_cast<std::size_t>(oars_attribute::social_location) + 1
);
static_assert(oars_table_is_well_formed());

}  // namespace

std::optional<oars_level> oars_rating::operator[](oars_attribute attribute) const noexcept
{
    return this->*oars_attributes[static_cast<std::size_t>(attribute)].member;
}

bool content_ratings::empty() const noexcept
{
    return !oars && other.empty();
}

}  // namespace arcana
