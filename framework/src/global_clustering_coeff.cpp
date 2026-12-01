#include "framework/locality.hpp"
#include <vector>

double GlobalClusteringCoeff::computeLocality(const Graph& G, unsigned /*sampleNodes*/, unsigned /*seed*/) {

    const unsigned n = G.n();

    long long total_3_tuples = 0;
    for (node v = 0; v < n; ++v) {
        long long deg = G.degree(v);
        if (deg >= 2) {
            total_3_tuples += (deg * (deg - 1)) / 2;
        }
    }

    if (total_3_tuples == 0) {
        return 0.0;
    }

    long long closed_3_tuples = 0;
    std::vector<bool> is_neighbor_of_u(n, false);

    for (node u = 0; u < n; ++u) {
        const auto& neighbors_u = G.neighbors(u);

        for (node w : neighbors_u) {
            is_neighbor_of_u[w] = true;
        }

        for (node v : neighbors_u) {
            if (G.degree(v) < G.degree(u) || (G.degree(v) == G.degree(u) && v < u)){
                for (node w : G.neighbors(v)) {
                    if (is_neighbor_of_u[w]) {
                        closed_3_tuples++;
                    }
                }
            }
        }

        for (node w : neighbors_u) {
            is_neighbor_of_u[w] = false;
        }
    }

    return static_cast<double>(closed_3_tuples) / static_cast<double>(total_3_tuples);
}


std::string GlobalClusteringCoeff::localityName() {
    return "GlobalClusteringCoeff";
}