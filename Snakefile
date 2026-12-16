from pathlib import Path

GRAPH_DIR = config.get("graphs", "instances/graphs")
RESULTS = config.get("results", "evaluation/results/structure")
BUILD = config.get("build", "release")
SEED = int(config.get("seed", 42))
GRAPHS = sorted(str(path) for path in Path(GRAPH_DIR).glob("*.gr"))


rule all:
    input:
        f"{RESULTS}/heterogeneity_vs_locality.png"


rule degrees:
    input:
        graphs=GRAPHS,
        executable=f"{BUILD}/cli/degrees"
    output:
        f"{RESULTS}/degree.csv"
    params:
        nodes=int(config.get("degree_nodes", 512)),
        seed=SEED,
        graphs=GRAPH_DIR
    shell:
        "rtk proxy {input.executable:q} {params.graphs:q} --nodes {params.nodes} --seed {params.seed} --output {output:q}"


rule locality:
    input:
        graphs=GRAPHS,
        executable=f"{BUILD}/cli/run_locality"
    output:
        f"{RESULTS}/locality.csv"
    params:
        nodes=int(config.get("locality_nodes", 10)),
        seed=SEED,
        graphs=GRAPH_DIR
    shell:
        "rtk proxy {input.executable:q} {params.graphs:q} --nodes {params.nodes} --seed {params.seed} --output {output:q}"


rule bfs:
    input:
        graphs=GRAPHS,
        executable=f"{BUILD}/cli/bbfs"
    output:
        f"{RESULTS}/bfs.csv"
    params:
        nodes=int(config.get("bfs_nodes", 10)),
        seed=SEED,
        graphs=GRAPH_DIR
    shell:
        "rtk proxy {input.executable:q} {params.graphs:q} --nodes {params.nodes} --seed {params.seed} --output {output:q}"


rule plot:
    input:
        script="evaluation/plottingScripts/heterogeneity_vs_locality.R",
        degrees=rules.degrees.output,
        locality=rules.locality.output,
        bfs=rules.bfs.output
    output:
        f"{RESULTS}/heterogeneity_vs_locality.png"
    shell:
        "rtk proxy Rscript {input.script:q} {input.degrees:q} {input.locality:q} {input.bfs:q} {output:q}"


rule ifub:
    input:
        graphs=sorted(str(path) for path in Path(GRAPH_DIR).rglob("*.gr")),
        executable=f"{BUILD}/cli/run_ifub"
    output:
        f"{RESULTS}/ifub_results.csv"
    threads:
        int(config.get("ifub_workers", 4))
    params:
        graphs=GRAPH_DIR
    shell:
        "rtk proxy {input.executable:q} {params.graphs:q} --workers {threads} --output {output:q}"


rule plot_ifub:
    input:
        script="evaluation/plottingScripts/ifub_bfs_percentage.R",
        results=config.get("ifub_csv", "evaluation/csvFiles/AlgoValues/ifub_results.csv"),
        structure=config.get("ifub_structure", "evaluation/csvFiles/graphValues/graph-summary.csv")
    output:
        f"{RESULTS}/ifub_bfs_percentage.png"
    shell:
        "rtk proxy Rscript {input.script:q} {input.results:q} {input.structure:q} {output:q}"
