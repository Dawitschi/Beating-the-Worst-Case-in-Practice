#include <CLI11.hpp>
#include <random>
#include <vector>
#include <chrono>
#include "framework/locality.hpp"
#include "framework/graph.hpp"
namespace fs = std::filesystem;

int main(int argc, char** argv) {
    CLI::App app{"Locality options"};

    std::string graph_directory;
    std::string output_file = "test.csv";
    //unsigned sample_count = 0;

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

        std::sort(graphs.begin(), graphs.end(), [](const fs::path& a, const fs::path& b) {
            return std::stoull(a.stem().string()) < std::stoull(b.stem().string());
        });

        if (graphs.empty()) {
            throw std::runtime_error("No .gr files found");
        }

        std::ofstream file(output_file);
        if (!file) {
            throw std::runtime_error("Could not open output CSV");
        }

        std::vector<Locality*> locality;

        //TODO: build all locality classes
        auto *g = new GlobalClusteringCoeff();
        auto *l = new LocalClusteringCoeff();
        auto *d = new DetourDistance();

        locality.push_back(g);
        locality.push_back(l);
        locality.push_back(d);
        file << std::setprecision(12);
        file << "graph,graph_nodes,graph_edges,"
                "localityMeasure, locality,time_ms\n";
        
        for (std::size_t index = 0; index < graphs.size(); ++index) {
            const fs::path& graph_file = graphs[index];
            Graph G(graph_file); 

            const std::string graph_name =
                graph_file.lexically_relative(
                    fs::path(graph_directory)).generic_string();

            std::string graph_csv = "\"";
            for (char ch : graph_name) {
                if (ch == '"') graph_csv += '"';
                graph_csv += ch;
            }
            graph_csv += '"';

            for (Locality* loc : locality) {
               
                file << graph_csv
                    << "," << G.n()
                    << "," << G.m()
                    << "," << loc->localityName()
                    << "," << loc->computeLocality(G)
                    << "\n";

                if (!file) {
                    throw std::runtime_error("CSV write failed");
                }
            }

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

    }catch(const std::exception& error) {
        std::cerr << "Experiment failed: " << error.what() << "\n";
        return 1;
    }
    return 0;
 }
