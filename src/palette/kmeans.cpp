// SPDX-FileCopyrightText: 2026 Adam Fidel
// SPDX-License-Identifier: MIT

#include "kmeans.hpp"

#include "oklab.hpp"
#include "splitmix64.hpp"

#include <algorithm>
#include <cstddef>
#include <iterator>
#include <span>
#include <vector>

// Every sum below runs in list order: reordering one changes the result's bits.
namespace arcana::palette
{

namespace
{

struct weighted_lab
{
    oklab lab;
    double weight = 0.0;
};

double distance2(oklab const& lhs, oklab const& rhs) noexcept
{
    double const delta_l = lhs.l - rhs.l;
    double const delta_a = lhs.a - rhs.a;
    double const delta_b = lhs.b - rhs.b;

    return (delta_l * delta_l) + (delta_a * delta_a) + (delta_b * delta_b);
}

// Ties to the lowest index
std::size_t nearest(oklab const& lab, std::vector<oklab> const& centroids) noexcept
{
    std::size_t best = 0;
    double best_distance = distance2(lab, centroids[0]);
    for (std::size_t i = 1; i < centroids.size(); ++i)
        if (double const d = distance2(lab, centroids[i]); d < best_distance)
        {
            best = i;
            best_distance = d;
        }

    return best;
}

// k-means++: each further seed drawn with probability weight × D². Stops early
// once every point is already a seed.
std::vector<oklab> seeds(
    std::vector<weighted_lab> const& points, oklab const& first, std::size_t wanted,
    splitmix64 random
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
            scores[i] = point.weight * distance2(point.lab, chosen[nearest(point.lab, chosen)]);
            total += scores[i];
        }

        if (total == 0.0)
            break;

        double const target = random.next_unit() * total;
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

// Lloyd's algorithm. Moves the centroids; returns each point's cluster.
std::vector<std::size_t> lloyd(
    std::vector<weighted_lab> const& points, std::vector<oklab>& centroids, int max_iterations
)
{
    std::vector<std::size_t> assignment(points.size(), centroids.size());
    for (int iteration = 0; iteration < max_iterations; ++iteration)
    {
        bool changed = false;
        for (std::size_t i = 0; i < points.size(); ++i)
            if (auto const cluster = nearest(points[i].lab, centroids); cluster != assignment[i])
            {
                assignment[i] = cluster;
                changed = true;
            }

        // Exact, so it needs no threshold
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

    std::vector<weighted_lab> points;
    points.reserve(colors.size());
    for (auto const& color : colors)
        points.push_back(
            {.lab = to_oklab(color.color), .weight = static_cast<double>(color.weight)}
        );

    // Ties to the lowest index
    auto const heaviest = static_cast<std::size_t>(
        std::distance(colors.begin(), std::ranges::max_element(colors, {}, &swatch::weight))
    );

    auto centroids = seeds(
        points, points[heaviest].lab, std::min(options.k, colors.size()), splitmix64{options.seed}
    );
    // At least one pass, or nothing is assigned
    auto const assignment = lloyd(points, centroids, std::max(options.max_iterations, 1));

    std::vector<swatch> clusters;
    clusters.reserve(centroids.size());
    for (auto const& centroid : centroids) clusters.push_back({.color = to_rgb8(centroid)});

    // In integers, so the counts are exact
    for (std::size_t i = 0; i < colors.size(); ++i)
        clusters[assignment[i]].weight += colors[i].weight;

    return clusters;
}

}  // namespace arcana::palette
