#include "framework/locality.hpp"
#include "framework/bbfs.hpp"

#include <algorithm>
#include <limits>
#include <random>
#include <utility>
#include <vector>

namespace {

bool has_common_neighbor(const Graph& G, node u, node v) {
    const auto& nu = G.neighbors(u);
    const auto& nv = G.neighbors(v);
    std::size_t i = 0, j = 0;

    while (i < nu.size() && j < nv.size()) {
        if (nu[i] == nv[j]) return true;
        if (nu[i] < nv[j]) ++i;
        else ++j;
    }
    return false;
}

double estimate_avg_non_adj_distance(const Graph& G, unsigned num_pairs, std::mt19937& rng) {
    const unsigned n = G.n();
    if (n <= 2) return 0.0;

    std::uniform_int_distribution<node> dist_node(0, n - 1);
    long long sum_dist = 0;
    unsigned valid_pairs = 0;
    const unsigned max_attempts = num_pairs * 10;

    for (unsigned attempt = 0; attempt < max_attempts && valid_pairs < num_pairs; ++attempt) {
        node u = dist_node(rng);
        node v = dist_node(rng);

        if (u == v || G.has_edge(u, v)) {
            continue;
        }

        SearchResult res = bibfs(G, u, v);
        if (res.path_length >= 3) {
            sum_dist += static_cast<long long>(res.path_length - 1);
            valid_pairs++;
        }
    }

    if (valid_pairs == 0) return 0.0;
    return static_cast<double>(sum_dist) / static_cast<double>(valid_pairs);
}

int get_detour_distance(const Graph& G, node u, node v) {
    SearchResult res_detour = bibfs_without_edge(G, u, v);
    if (res_detour.path_length >= 3) {
        return static_cast<int>(res_detour.path_length - 1);
    }
    return -1;
}

} // namespace

double DetourDistance::computeLocality(const Graph& G, unsigned sampleNodes, unsigned seed) {
    const unsigned n = G.n();
    const unsigned m = G.m();
    if (n <= 2 || m == 0) {
        return -1.0;
    }

    std::mt19937 rng(seed);

    const double avg_non_adj = estimate_avg_non_adj_distance(G, sampleNodes, rng);
    const double denom = avg_non_adj - 2.0;

    if (denom <= 1e-9) {
        return -1.0;
    }

    std::vector<std::pair<node, node>> edges;
    edges.reserve(m);
    for (node u = 0; u < n; ++u) {
        for (node v : G.neighbors(u)) {
            if (u < v) edges.emplace_back(u, v);
        }
    }

    const unsigned edge_samples = std::min(100u, static_cast<unsigned>(edges.size()));
    std::shuffle(edges.begin(), edges.end(), rng);

    double sum_locality = 0.0;

    for (unsigned i = 0; i < edge_samples; ++i) {
        auto [u, v] = edges[i];

        if (has_common_neighbor(G, u, v)) {
            sum_locality += 1.0;
            continue;
        }

        if (G.degree(u) <= 1 || G.degree(v) <= 1) {
            continue;
        }

        int detour_dist = get_detour_distance(G, u, v);
        if (detour_dist != -1) {
            sum_locality += 1.0 - (static_cast<double>(detour_dist) - 2.0) / denom;
        }
    }

    return sum_locality / static_cast<double>(edge_samples);
}

std::string DetourDistance::localityName() {
    return "DetourDistance";
}