#include "framework/ifub.hpp"

#include <algorithm>
#include <vector>

#include "framework/bbfs.hpp"

IfubResult measure_graph(const Graph& G) {
    if (G.n() == 0) {
        return {std::nullopt, 0};
    }

    node start = 0;
    for (node v = 1; v < G.n(); ++v) {
        if (G.degree(v) > G.degree(start)) {
            start = v;
        }
    }

    const node endpoint = bfs_farthest(G, start).farthest;
    const auto sweep = bfs_farthest(G, endpoint);
    const auto path = bfs(G, endpoint, sweep.farthest).path;
    const node center = path[path.size() / 2];

    const auto distance = bfs_distances(G, center);
    const unsigned center_eccentricity = *std::max_element(distance.begin(), distance.end());
    std::size_t bfs_runs = 4;
    if (center_eccentricity == G.n()) {
        return {std::nullopt, bfs_runs};
    }

    unsigned lower_bound = std::max(sweep.eccentricity, center_eccentricity);
    std::vector<std::vector<node>> layers(center_eccentricity + 1);
    for (node v = 0; v < G.n(); ++v) {
        layers[distance[v]].push_back(v);
    }

    // Two vertices in the remaining layers are at most 2 * layer apart.
    for (unsigned layer = center_eccentricity; layer > lower_bound / 2; --layer) {
        for (node v : layers[layer]) {
            lower_bound = std::max(lower_bound, bfs_farthest(G, v).eccentricity);
            ++bfs_runs;
        }
    }

    return {lower_bound, bfs_runs};
}
