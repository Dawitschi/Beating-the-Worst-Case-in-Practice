#include <filesystem>

#include "CLI11.hpp"
#include "framework/graph.hpp"

int main(int argc, char **argv) {
    CLI::App app{"Compare BFS and bidirectional BFS across all the graphs"};

    std::string graph_directory;
    std::string output_file = "results.csv";
    unsigned sample_count = 0;
    std::uint32_t seed = 42;

    app.add_option("graph_directory", graph_directory,
                   "Directory containing .gr graph files")
            ->required()
            ->check(CLI::ExistingDirectory);

    app.add_option("-n,--nodes", sample_count,
                   "Number of distinct nodes sampled per graph")
            ->required()
            ->check(CLI::Range(2u, 1000000000u));

    app.add_option("-o,--output", output_file, "Output CSV filename");
    app.add_option("--seed", seed, "Random seed");

    CLI11_PARSE(app, argc, argv);

    try {
        std::vector<std::filesystem::path> graphs;

        for (const auto &entry:
             std::filesystem::recursive_directory_iterator(graph_directory)) {
            if (entry.is_regular_file() &&
                entry.path().extension() == ".gr") {
                graphs.push_back(entry.path());
                }
             }

        if (graphs.empty()) {
            throw std::runtime_error("No .gr files found");
        }

        std::ofstream file(output_file);
        if (!file) {
            throw std::runtime_error("Could not open output CSV");
        }

        file << std::setprecision(12);
        file << "graph, vertices, edges,numberBFS, diameter\n";


        for (std::size_t index = 0; index < graphs.size(); ++index) {
            // Load the graph
            const std::filesystem::path& graph_file = graphs[index];

            std::cout << "[" << index + 1 << "/" << graphs.size()
                      << "] " << graph_file.filename().string()
                      << std::endl;

            Graph G(graph_file);

            //TODO implementation

        }
    } catch (const std::exception& error) {
        std::cerr << "Experiment failed: " << error.what() << "\n";
        return 1;
    }

    return 0;
}

