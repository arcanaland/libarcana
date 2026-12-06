// SPDX-FileCopyrightText: 2026 Adam Fidel
// SPDX-License-Identifier: MIT

#include "oklab.hpp"

#include <arcana/surrogate.hpp>

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <expected>
#include <format>
#include <span>
#include <string>
#include <utility>
#include <vector>

namespace arcana
{

namespace
{

using detail::oklab;

constexpr std::size_t max_side = 160;
constexpr int max_max_colors = 16;
constexpr int max_iterations = 64;
constexpr std::byte min_alpha{128};
constexpr std::uint64_t seed = 0x6172'6361'6e61'0001;

constexpr unsigned red_shift = 16;
constexpr unsigned green_shift = 8;
constexpr std::uint64_t per_mille = 1000;

std::unexpected<error> invalid(std::string message)
{
    return std::unexpected(
        error{.code = error_code::invalid_argument, .message = std::move(message)}
    );
}

std::uint32_t pack(std::uint32_t red, std::uint32_t green, std::uint32_t blue) noexcept
{
    return (red << red_shift) | (green << green_shift) | blue;
}

std::uint32_t pack(rgb8 color) noexcept
{
    return pack(color.r, color.g, color.b);
}

rgb8 unpack(std::uint32_t packed) noexcept
{
    return rgb8{
        .r = static_cast<std::uint8_t>(packed >> red_shift),
        .g = static_cast<std::uint8_t>(packed >> green_shift),
        .b = static_cast<std::uint8_t>(packed),
    };
}

// A color and how many source pixels it stands for
struct sample
{
    std::uint32_t color = 0;
    std::uint64_t weight = 0;
};

struct pixel
{
    std::uint32_t red = 0;
    std::uint32_t green = 0;
    std::uint32_t blue = 0;
    bool counted = false;
};

struct rgba_image
{
    std::span<std::byte const> rgba;
    std::size_t width = 0;
    std::size_t height = 0;

    [[nodiscard]] pixel at(std::size_t column, std::size_t row) const noexcept
    {
        auto const bytes = rgba.subspan(((row * width) + column) * 4).first<4>();
        return pixel{
            .red = std::to_integer<std::uint32_t>(bytes[0]),
            .green = std::to_integer<std::uint32_t>(bytes[1]),
            .blue = std::to_integer<std::uint32_t>(bytes[2]),
            .counted = bytes[3] >= min_alpha,
        };
    }
};

std::vector<sample> full_size(rgba_image const& image)
{
    std::vector<sample> samples;
    for (std::size_t row = 0; row < image.height; ++row)
        for (std::size_t column = 0; column < image.width; ++column)
            if (auto const source = image.at(column, row); source.counted)
                samples.push_back(
                    {.color = pack(source.red, source.green, source.blue), .weight = 1}
                );

    return samples;
}

// The source indices one output index covers
struct source_range
{
    std::size_t begin = 0;
    std::size_t end = 0;
};

source_range covered(std::size_t index, std::size_t out, std::size_t source) noexcept
{
    return {.begin = index * source / out, .end = (index + 1) * source / out};
}

// Box filter to max_side on the longer side, averaging counted pixels in code values
std::vector<sample> downsampled(rgba_image const& image)
{
    auto const longer = std::max(image.width, image.height);
    auto const scaled = [longer](std::size_t side)
    { return std::max<std::size_t>(1, ((side * max_side) + (longer / 2)) / longer); };
    auto const out_width = scaled(image.width);
    auto const out_height = scaled(image.height);

    std::vector<sample> samples;
    for (std::size_t out_row = 0; out_row < out_height; ++out_row)
    {
        auto const rows = covered(out_row, out_height, image.height);
        for (std::size_t out_column = 0; out_column < out_width; ++out_column)
        {
            auto const columns = covered(out_column, out_width, image.width);

            std::uint64_t count = 0;
            std::uint64_t red = 0;
            std::uint64_t green = 0;
            std::uint64_t blue = 0;
            for (auto row = rows.begin; row < rows.end; ++row)
                for (auto column = columns.begin; column < columns.end; ++column)
                    if (auto const source = image.at(column, row); source.counted)
                    {
                        ++count;
                        red += source.red;
                        green += source.green;
                        blue += source.blue;
                    }

            if (count == 0)
                continue;

            auto const mean = [count](std::uint64_t sum)
            { return static_cast<std::uint32_t>((sum + (count / 2)) / count); };
            samples.push_back({.color = pack(mean(red), mean(green), mean(blue)), .weight = count});
        }
    }

    return samples;
}

// Unique colors ascending, weights summed
std::vector<sample> deduplicated(std::vector<sample> samples)
{
    std::ranges::sort(samples, {}, &sample::color);

    std::vector<sample> unique;
    for (auto const& s : samples)
        if (!unique.empty() && unique.back().color == s.color)
            unique.back().weight += s.weight;
        else
            unique.push_back(s);

    return unique;
}

// splitmix64, specified exactly so every platform draws the same numbers
class random_unit
{
  public:
    explicit random_unit(std::uint64_t state) : state_{state} {}

    // In [0, 1)
    double next() noexcept
    {
        constexpr std::uint64_t increment = 0x9e37'79b9'7f4a'7c15;
        constexpr std::uint64_t first_multiplier = 0xbf58'476d'1ce4'e5b9;
        constexpr std::uint64_t second_multiplier = 0x94d0'49bb'1331'11eb;
        constexpr unsigned first_shift = 30;
        constexpr unsigned second_shift = 27;
        constexpr unsigned third_shift = 31;
        constexpr unsigned mantissa_shift = 11;
        constexpr double mantissa_scale = 0x1.0p-53;

        state_ += increment;
        auto bits = state_;
        bits = (bits ^ (bits >> first_shift)) * first_multiplier;
        bits = (bits ^ (bits >> second_shift)) * second_multiplier;
        bits ^= bits >> third_shift;

        return static_cast<double>(bits >> mantissa_shift) * mantissa_scale;
    }

  private:
    std::uint64_t state_;
};

double distance2(oklab const& lhs, oklab const& rhs) noexcept
{
    double const delta_l = lhs.l - rhs.l;
    double const delta_a = lhs.a - rhs.a;
    double const delta_b = lhs.b - rhs.b;

    return (delta_l * delta_l) + (delta_a * delta_a) + (delta_b * delta_b);
}

// Ties to the lowest index
std::size_t nearest(oklab const& point, std::vector<oklab> const& centroids) noexcept
{
    std::size_t best = 0;
    double best_distance = distance2(point, centroids[0]);
    for (std::size_t i = 1; i < centroids.size(); ++i)
        if (double const d = distance2(point, centroids[i]); d < best_distance)
        {
            best = i;
            best_distance = d;
        }

    return best;
}

// Weighted k-means++; fewer than wanted when every point is already a centroid
std::vector<oklab> seeds(
    std::vector<oklab> const& points, std::vector<sample> const& unique, std::size_t wanted
)
{
    auto const heaviest = std::ranges::max_element(unique, {}, &sample::weight);
    std::vector<oklab> chosen{points[static_cast<std::size_t>(heaviest - unique.begin())]};

    random_unit random{seed};
    std::vector<double> scores(points.size());
    while (chosen.size() < wanted)
    {
        double total = 0.0;
        for (std::size_t i = 0; i < points.size(); ++i)
        {
            auto const d = distance2(points[i], chosen[nearest(points[i], chosen)]);
            scores[i] = static_cast<double>(unique[i].weight) * d;
            total += scores[i];
        }

        if (total == 0.0)
            break;

        double const target = random.next() * total;
        std::size_t pick = 0;
        double running = 0.0;
        for (std::size_t i = 0; i < points.size(); ++i)
        {
            if (scores[i] == 0.0)
                continue;

            pick = i;
            running += scores[i];
            if (target < running)
                break;
        }

        chosen.push_back(points[pick]);
    }

    return chosen;
}

// Lloyd's algorithm. Returns each point's cluster.
std::vector<std::size_t> clustered(
    std::vector<oklab> const& points, std::vector<sample> const& unique,
    std::vector<oklab>& centroids
)
{
    std::vector<std::size_t> assignment(points.size(), centroids.size());
    for (int iteration = 0; iteration < max_iterations; ++iteration)
    {
        bool changed = false;
        for (std::size_t i = 0; i < points.size(); ++i)
            if (auto const cluster = nearest(points[i], centroids); cluster != assignment[i])
            {
                assignment[i] = cluster;
                changed = true;
            }

        if (!changed)
            break;

        std::vector<oklab> sums(centroids.size());
        std::vector<double> weights(centroids.size());
        for (std::size_t i = 0; i < points.size(); ++i)
        {
            auto const weight = static_cast<double>(unique[i].weight);
            auto& sum = sums[assignment[i]];
            sum.l += weight * points[i].l;
            sum.a += weight * points[i].a;
            sum.b += weight * points[i].b;
            weights[assignment[i]] += weight;
        }

        // An empty cluster keeps its centroid
        for (std::size_t i = 0; i < centroids.size(); ++i)
            if (weights[i] > 0.0)
                centroids[i] = oklab{
                    .l = sums[i].l / weights[i],
                    .a = sums[i].a / weights[i],
                    .b = sums[i].b / weights[i],
                };
    }

    return assignment;
}

surrogate_file weighed(std::vector<sample> clusters, std::uint64_t total)
{
    clusters = deduplicated(std::move(clusters));
    std::ranges::sort(
        clusters, [](sample const& lhs, sample const& rhs)
        { return lhs.weight != rhs.weight ? lhs.weight > rhs.weight : lhs.color < rhs.color; }
    );

    surrogate_file result;
    for (auto const& cluster : clusters)
    {
        // Rounded half up
        auto const thousandths = ((cluster.weight * 2 * per_mille) + total) / (2 * total);
        if (thousandths == 0)
            continue;

        result.palette.push_back(unpack(cluster.color));
        result.palette_weights.push_back(
            static_cast<double>(thousandths) / static_cast<double>(per_mille)
        );
    }

    return result;
}

}  // namespace

std::expected<surrogate_file, error> surrogate_file::from_rgba(
    std::span<std::byte const> rgba, int width, int height, extract_options options
)
{
    if (width <= 0 || height <= 0)
        return invalid(std::format("image size {} x {} is not positive", width, height));

    if (options.max_colors < 1 || options.max_colors > max_max_colors)
        return invalid(
            std::format("max_colors {} is not in [1, {}]", options.max_colors, max_max_colors)
        );

    // Divided rather than multiplied, which could overflow
    auto const columns = static_cast<std::size_t>(width);
    auto const rows = static_cast<std::size_t>(height);
    auto const pixel_count = rgba.size() / 4;
    if (rgba.size() % 4 != 0 || pixel_count % columns != 0 || pixel_count / columns != rows)
        return invalid(
            std::format("{} bytes is not {} x {} RGBA pixels", rgba.size(), width, height)
        );

    rgba_image const image{.rgba = rgba, .width = columns, .height = rows};
    auto const unique =
        deduplicated(std::max(columns, rows) <= max_side ? full_size(image) : downsampled(image));
    if (unique.empty())
        return surrogate_file{};

    std::vector<oklab> points;
    points.reserve(unique.size());
    for (auto const& s : unique) points.push_back(detail::to_oklab(unpack(s.color)));

    auto const wanted = std::min(static_cast<std::size_t>(options.max_colors), unique.size());
    auto centroids = seeds(points, unique, wanted);
    auto const assignment = clustered(points, unique, centroids);

    std::vector<sample> clusters(centroids.size());
    for (std::size_t i = 0; i < centroids.size(); ++i)
        clusters[i].color = pack(detail::to_rgb8(centroids[i]));

    std::uint64_t total = 0;
    for (std::size_t i = 0; i < unique.size(); ++i)
    {
        clusters[assignment[i]].weight += unique[i].weight;
        total += unique[i].weight;
    }

    return weighed(std::move(clusters), total);
}

}  // namespace arcana
