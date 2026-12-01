#include "framework/locality.hpp"
#include <vector>

double LocalClusteringCoeff::computeLocality(const Graph& G, unsigned /*sampleNodes*/, unsigned /*seed*/) {
    const unsigned n = G.n();
    if (n == 0) return 0.0;

    double sum_local_c = 0.0;
    std::vector<bool> is_neighbor(n, false);

    for (node v = 0; v < n; ++v) {
        const auto& neighbors = G.neighbors(v);
        const size_t deg = neighbors.size();
        if (deg < 2) continue;

        for (node u : neighbors) is_neighbor[u] = true;

        long long doubled_edges = 0;
        for (node u : neighbors) {
            for (node w : G.neighbors(u)) {
                if (is_neighbor[w]) doubled_edges++;
            }
        }

        for (node u : neighbors) is_neighbor[u] = false;

        sum_local_c += static_cast<double>(doubled_edges) /
                       static_cast<double>(deg * (deg - 1));
    }

    return sum_local_c / static_cast<double>(n);
}


std::string LocalClusteringCoeff::localityName() {
    return "LocalClusteringCoeff";
}