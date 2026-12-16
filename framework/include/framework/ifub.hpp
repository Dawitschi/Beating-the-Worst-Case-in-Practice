#pragma once

#include <cstddef>
#include <optional>

#include "graph.hpp"

struct IfubResult {
    std::optional<unsigned> diameter;
    std::size_t bfs_runs;
};

// Measure the exact diameter in edges. Empty and disconnected graphs have no finite diameter.
IfubResult measure_graph(const Graph& G);
