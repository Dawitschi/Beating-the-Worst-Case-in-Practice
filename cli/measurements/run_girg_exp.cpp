#include <CLI11.hpp>

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <limits>
#include <numeric>
#include <random>
#include <string>
#include <vector>

#include "framework/bbfs.hpp"
#include "framework/component_structure.hpp"
#include "framework/dominance.hpp"
#include "framework/graph.hpp"
#include "framework/graph_generator.hpp"
#include "framework/locality.hpp"
#include "framework/random.hpp"
#include "framework/timer.hpp"

int main(int argc, char** argv) {
    CLI::App app{"GIRG Experiment Runner"};
    int N = 10000;
    double deg = 10.0;
    int dim = 2;
    bool torus = true;
    int reps = 5;
    unsigned bibfs_sample_nodes = 15; 
    unsigned loc_samples = 200;
    unsigned base_seed = 42;
    std::string output_file = "girg_experiments.csv";

    std::vector<double> ple_values = {2.1, 2.3, 2.5, 2.8, 3.0, 4.0, 10.0};
    std::vector<double> T_values   = {0.0, 0.2, 0.4, 0.6, 0.8, 0.9, 0.95, 0.98, 0.99};

    app.add_option("-N,--nodes", N, "Target number of vertices in GIRG");
    app.add_option("-k,--deg", deg, "Target average degree");
    app.add_option("-d,--dim", dim, "Dimension of ground space (default: 2)");
    app.add_flag("--torus,!--no-torus", torus, "Use torus ground space (default: true)");
    app.add_option("-r,--reps", reps, "Repetitions per (ple, T) pair");
    app.add_option("--ple", ple_values, "Space-separated power-law exponents to sweep");
    app.add_option("-T,--temp", T_values, "Space-separated temperatures T = 1/alpha in [0, 1)");
    app.add_option("--bibfs-nodes", bibfs_sample_nodes, "Sampled nodes for BiBFS pairs");
    app.add_option("--loc-samples", loc_samples, "Sample nodes for locality measures");
    app.add_option("--seed", base_seed, "Base random seed");
    app.add_option("-o,--output", output_file, "Output CSV file path");

    CLI11_PARSE(app, argc, argv);

    std::ofstream csv(output_file);
    if (!csv) {
        std::cerr << "Error: Could not open " << output_file << "\n";
        return 1;
    }

    csv << std::setprecision(10);
    csv << "target_N,target_deg,dim,torus,ple,T,alpha,rep,"
        << "orig_n,orig_m,orig_lcc,mean_deg,std_deg,cv_deg,heterogeneity,max_deg,"
        << "local_cc,detour_dist,locality,"
        << "rem_n,rem_m,largest_comp,dom_ms,comp_ms,"
        << "total_pairs,connected_pairs,avg_path_len,"
        << "bibfs_exp,bibfs_exam,bibfs_ms\n";

    Timer::create_timer("dom");
    Timer::create_timer("comp");
    Timer::create_timer("bibfs");

    LocalClusteringCoeff local_cc_metric;
    DetourDistance detour_metric;

    Random::set_seed(base_seed);
    std::mt19937 pair_rng(base_seed);

    const std::size_t total_runs =
        ple_values.size() * T_values.size() * static_cast<std::size_t>(reps);
    std::size_t current_run = 0;

    for (double ple : ple_values) {
        for (double T : T_values) {
            const double alpha =
                (T > 0.0) ? (1.0 / T) : std::numeric_limits<double>::infinity();

            for (int rep = 0; rep < reps; ++rep) {
                ++current_run;
                std::cout << "[" << current_run << "/" << total_runs << "] "
                          << "ple=" << ple << ", T=" << T << ", rep=" << rep
                          << "   \r" << std::flush;

                try {
                    GenOptions opts{N, ple, deg, dim, T, torus};
                    Graph G = GraphGenerator::generateRandomGraph(opts);

                    if (G.n() < 2) {
                        std::cerr << "\nSkipping empty/tiny graph at ple=" << ple
                                  << ", T=" << T << "\n";
                        continue;
                    }

                    ComponentStructure CS_G(G);
                    unsigned orig_lcc = (CS_G.nr_components() > 0)
                                            ? CS_G.n(CS_G.largest_component())
                                            : 0;

                    double sum_deg = 0.0;
                    unsigned max_deg = 0;
                    for (node v = 0; v < G.n(); ++v) {
                        unsigned dv = G.degree(v);
                        sum_deg += dv;
                        if (dv > max_deg) max_deg = dv;
                    }
                    double mean_deg = sum_deg / static_cast<double>(G.n());

                    double sum_sq_diff = 0.0;
                    for (node v = 0; v < G.n(); ++v) {
                        double diff = static_cast<double>(G.degree(v)) - mean_deg;
                        sum_sq_diff += diff * diff;
                    }
                    double std_deg = (G.n() > 1)
                                         ? std::sqrt(sum_sq_diff / static_cast<double>(G.n() - 1))
                                         : 0.0;
                    double cv_deg = (mean_deg > 0.0) ? (std_deg / mean_deg) : 0.0;
                    double heterogeneity = (cv_deg > 0.0)
                                               ? std::log(cv_deg)
                                               : -std::numeric_limits<double>::infinity();

                    unsigned loc_seed = base_seed + static_cast<unsigned>(current_run);
                    double local_cc = local_cc_metric.computeLocality(G, loc_samples, loc_seed);
                    double detour_dist = detour_metric.computeLocality(G, loc_samples, loc_seed);
                    double locality = 0.5 * (local_cc + detour_dist);

                    double dom_before = Timer::time("dom").count();
                    Timer::start_timer("dom");
                    Graph R = reduce_dominance(G);
                    Timer::stop_timer("dom");
                    double dom_ms = Timer::time("dom").count() - dom_before;

                    double comp_before = Timer::time("comp").count();
                    Timer::start_timer("comp");
                    ComponentStructure CS_R(R);
                    Timer::stop_timer("comp");
                    double comp_ms = Timer::time("comp").count() - comp_before;

                    unsigned largest_comp = (CS_R.nr_components() > 0)
                                                ? CS_R.n(CS_R.largest_component())
                                                : 0;

                    // 5. BiBFS
                    std::size_t count = std::min<std::size_t>(bibfs_sample_nodes, G.n());
                    std::vector<node> sampled(G.n());
                    std::iota(sampled.begin(), sampled.end(), node{0});
                    for (std::size_t i = 0; i < count; ++i) {
                        std::uniform_int_distribution<std::size_t> pick(i, sampled.size() - 1);
                        std::swap(sampled[i], sampled[pick(pair_rng)]);
                    }
                    sampled.resize(count);

                    std::size_t total_pairs = 0;
                    std::size_t connected_pairs = 0;
                    double sum_path_len = 0.0;
                    double sum_bibfs_exp = 0.0, sum_bibfs_exam = 0.0, sum_bibfs_ms = 0.0;

                    for (std::size_t i = 0; i < count; ++i) {
                        for (std::size_t j = i + 1; j < count; ++j) {
                            node s = sampled[i];
                            node t = sampled[j];
                            ++total_pairs;

                            double bibfs_before = Timer::time("bibfs").count();
                            Timer::start_timer("bibfs");
                            SearchResult r_bi = bibfs(G, s, t);
                            Timer::stop_timer("bibfs");
                            double t_bi = Timer::time("bibfs").count() - bibfs_before;

                            if (!r_bi.path.empty()) {
                                ++connected_pairs;
                                sum_path_len   += r_bi.path_length;
                                sum_bibfs_exp  += r_bi.expanded_nodes;
                                sum_bibfs_exam += r_bi.examined_edges;
                                sum_bibfs_ms   += t_bi;
                            }
                        }
                    }

                    csv << N << "," << deg << "," << dim << "," << (torus ? 1 : 0) << ","
                        << ple << "," << T << "," << alpha << "," << rep << ","
                        << G.n() << "," << G.m() << "," << orig_lcc << ","
                        << mean_deg << "," << std_deg << "," << cv_deg << ","
                        << heterogeneity << "," << max_deg << ","
                        << local_cc << "," << detour_dist << "," << locality << ","
                        << R.n() << "," << R.m() << "," << largest_comp << ","
                        << dom_ms << "," << comp_ms << ","
                        << total_pairs << "," << connected_pairs << ",";

                    if (connected_pairs > 0) {
                        double denom = static_cast<double>(connected_pairs);
                        csv << (sum_path_len / denom) << ","
                            << (sum_bibfs_exp / denom) << ","
                            << (sum_bibfs_exam / denom) << ","
                            << (sum_bibfs_ms / denom) << "\n";
                    } else {
                        csv << "NA,NA,NA,NA\n";
                    }
                    csv.flush();
                } catch (const std::exception& e) {
                    std::cerr << "\nError at ple=" << ple << ", T=" << T << ", rep=" << rep
                              << ": " << e.what() << "\n";
                }
            }
        }
    }

    std::cout << "\nDone. Saved to " << output_file << "\n";
    return 0;
}