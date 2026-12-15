# Command-line programs

Run all examples from the project root. Build with:

```console
rtk cmake -S . -B release -DCMAKE_BUILD_TYPE=Release
rtk cmake --build release -j4
```

To rebuild only one program, use e.g.
`rtk cmake --build release --target bbfs -j4`.

## Original framework programs

| Program | Example | Behavior |
| --- | --- | --- |
| `run` | `rtk proxy ./release/cli/run instances/dolphins` | Loads a graph, extracts its largest connected component, and prints its node/edge counts and timings. |
| `convert_to_edgelist` | `rtk proxy ./release/cli/convert_to_edgelist instances/dolphins` | Loads a supported graph and writes an edge list beside it, replacing its extension with `.el`. |
| `graph_generator` | `rtk proxy ./release/cli/graph_generator -n 1000 -o generated.gr` | Generates a GIRG using the source's fixed model parameters and writes its largest connected component. Its final node count may be smaller than `-n`. |

These programs and `bbfs` accept `--help`. The conversion and generation
programs overwrite their output files.

## BFS and bidirectional BFS experiment

```console
rtk proxy ./release/cli/bbfs instances/graphs --nodes 10 --seed 42 --output evaluation/bfs_results.csv
```

| Argument | Meaning |
| --- | --- |
| `graph_directory` | Required directory; the CLI recursively collects `.gr` files and sorts their paths. |
| `-n`, `--nodes` | Required number of distinct sampled nodes per graph, at least 2. Uses all nodes if the graph is smaller. |
| `--seed` | Random seed, default `42`. Reproduces sampling with the same graph collection/order and runtime environment. |
| `-o`, `--output` | CSV output path, default `results.csv`. The R scripts expect `evaluation/bfs_results.csv`, so specify that path explicitly. |

For `k` sampled nodes, there are `k(k-1)/2` unordered pairs and twice that many
algorithm runs. Each pair is measured first with `bibfs`, then with `bfs`.

The framework `Timer` measures each call, including search initialization and
path reconstruction, in **milliseconds**. Graph loading has a separate timer;
CSV writing is outside the search timer. Timers accumulate, so each row records
the difference between the timer totals before and after that call.

CSV fields:

| Fields | Meaning |
| --- | --- |
| `graph`, `graph_nodes`, `graph_edges` | Relative graph filename and loaded graph size. |
| `sampled_nodes`, `seed`, `source`, `target`, `algorithm` | Sampling and query identity; algorithm labels are `bfs` and `bibfs`. |
| `load_ms`, `search_ms` | Graph loading and individual search duration. `load_ms` repeats for the graph's rows; do not sum it across queries. |
| `found` | `1` for a nonempty returned path, `0` otherwise. |
| `path_length`, `path` | Number of **nodes** and the space-separated node IDs. For a found path, edge distance is `path_length - 1`. |
| `expanded_nodes` | Nodes removed from the search queue(s), including an endpoint/meeting node popped before stopping. Not a count of distinct discovered vertices. |
| `examined_edges` | Neighbor entries examined. An undirected edge can contribute in both directions, and BBFS counts both searches. |

Each CLI run overwrites its CSV. The output directory must already exist.
An unsuccessful run can leave a partial experiment CSV. The ordinary BFS path
currently runs target-to-source; BBFS returns source-to-target.

The algorithm implementations and `SearchResult` are in
[`framework/src/bbfs.cpp`](../framework/src/bbfs.cpp) and
[`framework/include/framework/bbfs.hpp`](../framework/include/framework/bbfs.hpp).
BBFS alternates complete layers. The work-balanced variant from sheet 1 is
not implemented yet. Both searches currently use sets/maps for discovery state.

## Legacy graph-property overview

The `graph_properties` program has been removed. The legacy R scripts still
require its `evaluation/plots/graph-summary.csv`; an existing summary can be
reused. The `degrees` CSV has a different schema and cannot replace it directly.
See [evaluation/README.md](../evaluation/README.md) for property definitions.

## Vertex cover

Run dominance reduction on every `.gr` file directly inside a directory, writing
`dominance_log.csv` in the current working directory:

```console
./release/cli/run_dominance instances/graphs/
```

For a single graph, results are printed to the console:

```console
 ./release/cli/run_dominance instances/graphs/1.gr
```

Compare Array, Hash Table, and Sorted Lists implementations on a directory,
writing `variants_log.csv` in the current working directory:

```console
./release/cli/run_dominance_with_diff_var instances/graphs/
```

Both batch commands overwrite their CSV. See
[evaluation/README.md](../evaluation/README.md#vertex-cover) for plotting the logs.


## Locality Metrics - Local Cluestering Coefficient - Global Cluestering Coefficient -  Detour Distance

```bash
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build -j

./build/cli/run_locality <graph_directory> -o results/locality.csv -n 100 --seed 42

# Pairwise locality comparisons colored by Dominance reduction ratio (c / n)
Rscript scripts/plot_local_vs_global.R locality_results.csv dominance_log.csv
Rscript scripts/plot_local_vs_detour.R locality_results.csv dominance_log.csv
Rscript scripts/plot_global_vs_detour.R locality_results.csv dominance_log.csv
```
## GIRG Generator
`run_girg_exp` generates graph from GIRGs model across specified `ple` and `T` parameter ranges, computes their structural properties (`heterogeneity`, `locality`) alongside the performance metrics of the Vertex Cover dominance rule and the BiBFS algorithm, and logs all results into a single CSV file.

```console
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --target run_girg_exp -j
./build/cli/run_girg_exp -N 20000 -k 10 -d 2 -r 5   --ple 2.1 2.25 2.4 2.55 2.75 3 3.35 3.9 5.1 25   --temp 0 0.4 0.53 0.62 0.7 0.76 0.82 0.88 0.94 0.9999   --bibfs-nodes 15 --loc-samples 200 -o girg_results.csv
```

