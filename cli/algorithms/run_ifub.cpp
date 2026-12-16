#include <CLI11.hpp>

#include "framework/bbfs.hpp"
#include "framework/graph.hpp"

#include <algorithm>
#include <exception>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <stdexcept>
#include <string>
#include <vector>

namespace fs = std::filesystem;

int main(int argc, char** argv) {
    CLI::App app{"Compute exact graph diameters with iFUB"};

    std::string graph_directory;
    std::string output_file = "results.csv";

    app.add_option("graph_directory", graph_directory,
                   "Directory containing .gr graph files")
        ->required()
        ->check(CLI::ExistingDirectory);

    app.add_option("-o,--output", output_file, "Output CSV filename");

    CLI11_PARSE(app, argc, argv);

    try {
        std::vector<fs::path> graphs;

        for (const auto& entry :
             fs::recursive_directory_iterator(graph_directory)) {
            if (entry.is_regular_file() &&
                entry.path().extension() == ".gr") {
                graphs.push_back(entry.path());
            }
        }

        std::sort(graphs.begin(), graphs.end());

        if (graphs.empty()) {
            throw std::runtime_error("No .gr files found");
        }

        std::ofstream file(output_file);
        if (!file) {
            throw std::runtime_error("Could not open output CSV");
        }

        file << "graph,graph_nodes,graph_edges,diameter,bfs_runs\n";

        for (std::size_t index = 0; index < graphs.size(); ++index) {

            // Load the graph 
            const fs::path& graph_file = graphs[index];

            std::cout << "[" << index + 1 << "/" << graphs.size()
                      << "] " << graph_file.filename().string()
                      << std::endl;

            Graph G(graph_file);

          
            if (G.n() == 0) {
                std::cerr << "Skipping: empty graph\n";
                continue;
            }

            const std::string graph_name =
                graph_file.lexically_relative(
                    fs::path(graph_directory)).generic_string();

            std::string graph_csv = "\"";
            for (char c : graph_name) {
                if (c == '"') graph_csv += '"';
                graph_csv += c;
            }
            graph_csv += '"';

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
            std::string diameter = "inf";

            if (center_eccentricity != G.n()) {
                unsigned lower_bound = std::max(sweep.eccentricity, center_eccentricity);
                std::vector<std::vector<node>> layers(center_eccentricity + 1);
                for (node v = 0; v < G.n(); ++v) {
                    layers[distance[v]].push_back(v);
                }

                //Two vertices in the remaining layers are at most 2*layer apart.
                for (unsigned layer = center_eccentricity;
                     layer > lower_bound / 2; --layer) {
                    for (node v : layers[layer]) {
                        lower_bound = std::max(lower_bound, bfs_farthest(G, v).eccentricity);
                        ++bfs_runs;
                    }
                }
                diameter = std::to_string(lower_bound);
            }

            file << graph_csv << ',' << G.n() << ',' << G.m() << ','
                 << diameter << ',' << bfs_runs << '\n';

            file.flush();
            if (!file) {
                throw std::runtime_error("CSV flush failed");
            }
        }

        file.close();
        if (!file) {
            throw std::runtime_error("Could not finish writing CSV");
        }

        std::cout << "Results saved to " << output_file << "\n";
    } catch (const std::exception& error) {
        std::cerr << "Experiment failed: " << error.what() << "\n";
        return 1;
    }

    return 0;
}
