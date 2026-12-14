#include "framework/graph.hpp"
#include "framework/component_structure.hpp"
#include <CLI11.hpp>
#include <random>
#include <vector>
#include <chrono>
#include <algorithm>
#include <cmath>
#include <filesystem>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <numeric>
#include <random>
#include <stdexcept>
#include <system_error>
#include <unordered_set>
#include <vector>

namespace fs = std::filesystem;

int main(int argc, char **argv) {

    CLI::App app{"Degree options"};

    std::string graph_directory;
    std::string output_file = "evaluation/graphValues/degree.csv";
    unsigned sample_count = 512;
    std::uint32_t seed = 42;

    app.add_option("graph_directory", graph_directory,
                   "Directory containing .gr graph files")
            ->required()
            ->check(CLI::ExistingDirectory);

    app.add_option("-o,--output", output_file, "Output CSV filename");

    app.add_option("-n,--nodes", sample_count,
                   "Number of distinct nodes sampled per graph")
            ->check(CLI::Range(1u, 1000000000u));

    app.add_option("--seed", seed, "Random seed");


    CLI11_PARSE(app, argc, argv);

    try
    {
        std::vector<fs::path> files;
        for (const auto& entry : fs::directory_iterator(graph_directory)) {
            if (entry.is_regular_file() && entry.path().extension() == ".gr") {
                files.push_back(entry.path());
            }
        }
        std::sort(files.begin(), files.end());
        const auto parent = fs::path(output_file).parent_path();
        if (!parent.empty()) fs::create_directories(parent);
        std::ofstream out(output_file);
        if (!out) throw std::runtime_error("Cannot open output CSV");
        out << std::setprecision(15);
        out << "graph,seed,degrees,heterogenity,max,min,std,mean,median\n";

        std::mt19937 rng(seed);

        for (std::size_t i = 0; i < files.size(); ++i) {
            Graph G(files[i]);
            const auto count = std::min<std::size_t>(sample_count, G.n());
            if (G.n() == 0) throw std::runtime_error("Empty graph: " + files[i].string());
            ComponentStructure components(G);
            if (components.nr_components() != 1) {
               throw std::runtime_error("Expected a connected graph: " + files[i].string());
            }
            out << files[i].filename().string() << ','
                << seed << ",\"";
            std::uniform_int_distribution<node> pick_node(0, G.n() - 1);
            std::unordered_set<node> seen;

            std::vector<node> degree; 

            while (seen.size() < count) {
                const node v = pick_node(rng);
                if (seen.insert(v).second) {
                    degree.push_back(G.neighbors(v).size());
                }
            }

            for (unsigned n : degree) {
                out << n << ' ';
            }
            out << "\",";
        
            double sum = std::accumulate(degree.begin(), degree.end(), 0.0);
            double mean = sum / degree.size();

            // Calculate the mean, median, max ettc. 
            std::vector<double> diff(degree.size());
            std::transform(degree.begin(), degree.end(), diff.begin(),
                        [mean](node value) { return value - mean; });
            double sq_sum = std::inner_product(diff.begin(), diff.end(), diff.begin(), 0.0);
            double stdev = std::sqrt(sq_sum / degree.size());
            std::sort(degree.begin(), degree.end());
            const auto middle = degree.size() / 2;
            const double median = degree.size() % 2 == 0
                ? (static_cast<double>(degree[middle - 1]) + degree[middle]) / 2.0
                : degree[middle];
            out << std::log(stdev/mean) << ','
                << degree.back() << ',' << degree.front() << ','
                << stdev << ',' << mean << ',' << median << '\n';
            std::cout << (i + 1) << '/' << files.size() << " graphs" << std::endl;
        }

        out.close();
        if (!out) throw std::runtime_error("CSV write failed");
        std::cout << "Saved " << files.size() << " graph summaries to "
                  << output_file << std::endl;
    }
    catch(const std::exception& e)
    {
        std::error_code ignored;
        std::cerr << e.what() << '\n';
        return 1;
    }    

}
