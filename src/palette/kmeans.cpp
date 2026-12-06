// SPDX-FileCopyrightText: 2026 Adam Fidel
// SPDX-License-Identifier: MIT

#include "kmeans.hpp"

#include "oklab.hpp"

#include <algorithm>
#include <cstddef>
#include <iterator>
#include <random>
#include <ranges>
#include <span>
#include <vector>

namespace arcana::palette
{

namespace
{

struct weighted_lab
{
    oklab lab;
    double weight = 0.0;
};

weighted_lab as_point(swatch const& color) noexcept
{
    return {.lab = oklab::from_rgb8(color.color), .weight = static_cast<double>(color.weight)};
}

double distance2(oklab const& lhs, oklab const& rhs) noexcept
{
    double const delta_l = lhs.l - rhs.l;
    double const delta_a = lhs.a - rhs.a;
    double const delta_b = lhs.b - rhs.b;

    return (delta_l * delta_l) + (delta_a * delta_a) + (delta_b * delta_b);
}

// In [0, 1), from the top 53 bits. The engine's output is specified exactly, but
// <random>'s distributions differ between standard libraries.
double next_unit(std::mt19937_64& engine) noexcept
{
    constexpr unsigned mantissa_shift = 11;
    constexpr double mantissa_scale = 0x1.0p-53;

    return static_cast<double>(engine() >> mantissa_shift) * mantissa_scale;
}

// Projection function for a centroid to its squared distance from lab
auto distance_from(oklab const& lab) noexcept
{
    return [&lab](oklab const& centroid) { return distance2(lab, centroid); };
}

// How far lab is from its nearest centroid
double nearest_distance2(oklab const& lab, std::span<oklab const> centroids) noexcept
{
    return std::ranges::min(centroids | std::views::transform(distance_from(lab)));
}

// Which centroid a lab is closest to
std::size_t nearest_index(oklab const& lab, std::span<oklab const> centroids) noexcept
{
    auto const nearest = std::ranges::min_element(centroids, {}, distance_from(lab));
    return static_cast<std::size_t>(nearest - centroids.begin());
}

// seeds for k-means++
std::vector<oklab> seeds(
    std::vector<weighted_lab> const& points, oklab const& first, std::size_t wanted,
    std::mt19937_64 engine
)
{
    std::vector<oklab> chosen{first};

    std::vector<double> scores(points.size());
    while (chosen.size() < wanted)
    {
        double total = 0.0;
        for (std::size_t i = 0; i < points.size(); ++i)
        {
            auto const& point = points[i];
            scores[i] = point.weight * nearest_distance2(point.lab, chosen);
            total += scores[i];
        }

        if (total == 0.0)
            break;

        double const target = next_unit(engine) * total;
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

        chosen.push_back(points[pick].lab);
    }

    return chosen;
}

// Lloyd's algorithm.
std::vector<std::size_t> lloyd(
    std::vector<weighted_lab> const& points, std::vector<oklab>& centroids, int max_iterations
)
{
    std::vector<std::size_t> assignment(points.size(), centroids.size());
    for (int iteration = 0; iteration < max_iterations; ++iteration)
    {
        bool changed = false;
        for (std::size_t i = 0; i < points.size(); ++i)
            if (auto const cluster = nearest_index(points[i].lab, centroids);
                cluster != assignment[i])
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
            auto const& point = points[i];
            auto& sum = sums[assignment[i]];
            sum.l += point.weight * point.lab.l;
            sum.a += point.weight * point.lab.a;
            sum.b += point.weight * point.lab.b;
            weights[assignment[i]] += point.weight;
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

}  // namespace

std::vector<swatch> kmeans(std::span<swatch const> colors, kmeans_options options)
{
    if (colors.empty())
        return {};

    auto const points = colors | std::views::transform(as_point) | std::ranges::to<std::vector>();

    // who's the coolest kid
    auto const most_popular_color = static_cast<std::size_t>(
        std::distance(colors.begin(), std::ranges::max_element(colors, {}, &swatch::weight))
    );

    auto centroids = seeds(
        points, points[most_popular_color].lab, std::min(options.k, colors.size()),
        std::mt19937_64{options.seed}
    );

    // steppin' lloyd
    auto const assignment = lloyd(points, centroids, std::max(options.max_iterations, 1));

    auto const as_swatch = [](oklab const& centroid)
    { return swatch{.color = centroid.to_rgb8()}; };

    auto clusters = centroids | std::views::transform(as_swatch) | std::ranges::to<std::vector>();

    for (std::size_t i = 0; i < colors.size(); ++i)
        clusters[assignment[i]].weight += colors[i].weight;

    return clusters;
}

}  // namespace arcana::palette
