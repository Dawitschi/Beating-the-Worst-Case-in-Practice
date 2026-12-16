#include <CLI11.hpp>

#include "framework/ifub.hpp"

#include <algorithm>
#include <atomic>
#include <cstdint>
#include <exception>
#include <filesystem>
#include <fstream>
#include <future>
#include <iostream>
#include <mutex>
#include <stdexcept>
#include <string>
#include <utility>
#include <vector>

namespace fs = std::filesystem;

static std::string graph_csv_row(const fs::path& graph_file, const fs::path& graph_directory) {
    Graph G(graph_file);
    if (G.n() == 0) {
        return {};
    }

    const std::string graph_name = graph_file.lexically_relative(graph_directory).generic_string();
    std::string graph_csv = "\"";
    for (char c : graph_name) {
        if (c == '"') graph_csv += '"';
        graph_csv += c;
    }
    graph_csv += '"';

    const auto [diameter, bfs_runs] = measure_graph(G);
    return graph_csv + ',' + std::to_string(G.n()) + ',' + std::to_string(G.m()) + ','
           + (diameter ? std::to_string(*diameter) : "inf") + ',' + std::to_string(bfs_runs) + '\n';
}

int main(int argc, char** argv) {
    CLI::App app{"Compute exact graph diameters with iFUB"};

    std::string graph_directory;
    std::string output_file = "results.csv";
    std::size_t workers = 1;

    app.add_option("graph_directory", graph_directory,
                   "Directory containing .gr graph files")
        ->required()
        ->check(CLI::ExistingDirectory);

    app.add_option("-o,--output", output_file, "Output CSV filename");
    app.add_option("-j,--workers", workers, "Number of graphs to process in parallel")
        ->check(CLI::PositiveNumber);

    CLI11_PARSE(app, argc, argv);

    try {
        std::vector<std::pair<std::uintmax_t, fs::path>> graphs;

        for (const auto& entry :
             fs::recursive_directory_iterator(graph_directory)) {
            if (entry.is_regular_file() &&
                entry.path().extension() == ".gr") {
                graphs.emplace_back(entry.file_size(), entry.path());
            }
        }

        // Use input file size to start smaller graphs first.
        std::sort(graphs.begin(), graphs.end());

        if (graphs.empty()) {
            throw std::runtime_error("No .gr files found");
        }

        std::ofstream file(output_file);
        if (!file) {
            throw std::runtime_error("Could not open output CSV");
        }

        file << "graph,graph_nodes,graph_edges,diameter,bfs_runs" << std::endl;
        if (!file) {
            throw std::runtime_error("Could not write CSV header");
        }

        std::atomic<std::size_t> next_graph{0};
        std::mutex output_mutex;
        std::size_t completed = 0;
        std::vector<std::future<void>> tasks;
        const auto worker_count = std::min(workers, graphs.size());
        for (std::size_t i = 0; i < worker_count; ++i) {
            tasks.push_back(std::async(std::launch::async, [&] {
                for (;;) {
                    const auto index = next_graph.fetch_add(1, std::memory_order_relaxed);
                    if (index >= graphs.size()) {
                        break;
                    }

                    const auto& graph_file = graphs[index].second;
                    const auto row = graph_csv_row(graph_file, graph_directory);
                    std::lock_guard<std::mutex> lock(output_mutex);
                    if (!row.empty()) {
                        file << row << std::flush;
                        if (!file) {
                            throw std::runtime_error("Could not write CSV row");
                        }
                    }
                    std::cout << '[' << ++completed << '/' << graphs.size() << "] "
                              << graph_file.filename().string();
                    if (row.empty()) {
                        std::cout << " (skipping empty graph)";
                    }
                    std::cout << std::endl;
                }
            }));
        }
        for (auto& task : tasks) {
            task.get();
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
