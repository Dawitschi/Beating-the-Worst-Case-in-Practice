#pragma once
#include "graph.hpp"
struct SearchResult {
    std::vector<node> path;
    unsigned path_length = 0;
    std::size_t expanded_nodes = 0;
    std::size_t examined_edges = 0;
};

struct FarthestResult {
    node farthest;
    unsigned eccentricity;
};

SearchResult bfs(const Graph& G, node source, node target ); 
// Return hop counts, with G.n() for unreachable nodes.
std::vector<unsigned> bfs_distances(const Graph& G, node source);
FarthestResult bfs_farthest(const Graph& G, node source);
SearchResult bibfs(const Graph& G, node source, node target);
SearchResult bibfs_without_edge(const Graph& G, node source, node target);
