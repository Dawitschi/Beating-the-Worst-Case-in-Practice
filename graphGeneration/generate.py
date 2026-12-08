import math
import random
import csv
import networkit as nk


file = open('/Users/antoniaheiming/GIT/WorstCase/Beating-the-Worst-Case-in-Practice/graphGeneration/graphDocu.csv', 'w',newline='')
writer = csv.writer(file)

writer.writerow(['graph', 'nodes', 'edge_prob', 'intra_prb', 'dimension', 'cluster'])
for number in range(0,200):
    nodes = random.randint(1000,10000)
    edge_prob = random.uniform(0.01,0.4)
    intra_prb = random.uniform(0.1,0.8)
    dimension = random.uniform(1.2,2.7)
    cluster = random.randint(1,1000)
    writer.writerow([f"{number}",nodes,edge_prob,intra_prb,dimension,cluster])

    # Normal erdös-Renyi graphs, with n between 1 000 and 10 000 and p between 0.01 and 0.4
    ERD = nk.generators.ErdosRenyiGenerator(nodes, edge_prob).generate()

    nk.graphio.writeGraph(ERD, f"/Users/antoniaheiming/GIT/WorstCase/Beating-the-Worst-Case-in-Practice/graphGeneration/graph/ER_{number}.gr", nk.graphio.Format.SNAP)

    with open(f"/Users/antoniaheiming/GIT/WorstCase/Beating-the-Worst-Case-in-Practice/graphGeneration/graph/ER_{number}.gr", "r+b") as f:
        f.readline()  # Skip first line
        remaining = f.read()
        f.seek(0)
        f.write(remaining)
        f.truncate()
    # Different probability for intra and inter vertex edges. We have between 1000 and 10000 vertices,
    # between 1 and 1000 cluster and inter cluster prob= 0.01-0.4, intra prob= 0.1-0.8
    CRG = nk.generators.ClusteredRandomGraphGenerator(nodes, cluster, intra_prb, edge_prob).generate()
    nk.graphio.writeGraph(CRG, f"/Users/antoniaheiming/GIT/WorstCase/Beating-the-Worst-Case-in-Practice/graphGeneration/graph/CRG_{number}.gr", nk.graphio.Format.SNAP)
    with open(f"/Users/antoniaheiming/GIT/WorstCase/Beating-the-Worst-Case-in-Practice/graphGeneration/graph/CRG_{number}.gr", "r+b") as f:
        f.readline()  # Skip first line
        remaining = f.read()
        f.seek(0)
        f.write(remaining)
        f.truncate()
# The resulting graphs have a power-law degree distribution, small diameter and high clustering coefficient.
    # The model resembles a unit-disk model in hyperbolic space. We use n between 1000 and 10 000
    HYP = nk.generators.HyperbolicGenerator(nodes).generate()
    nk.graphio.writeGraph(HYP, f"/Users/antoniaheiming/GIT/WorstCase/Beating-the-Worst-Case-in-Practice/graphGeneration/graph/HYP_{number}.gr", nk.graphio.Format.SNAP)

    with open(f"/Users/antoniaheiming/GIT/WorstCase/Beating-the-Worst-Case-in-Practice/graphGeneration/graph/HYP_{number}.gr", "r+b") as f:
        f.readline()  # Skip first line
        remaining = f.read()
        f.seek(0)
        f.write(remaining)
        f.truncate()
# following power law, have dimension between 1.2-2.7 as given in the paper, nodes as before and density as with erdos renjy
    # works with global and local optimations for getting all three points
    MOC = nk.generators.MocnikGenerator(dimension,nodes,edge_prob).generate()
    nk.graphio.writeGraph(ERD, f"/Users/antoniaheiming/GIT/WorstCase/Beating-the-Worst-Case-in-Practice/graphGeneration/graph/MOC_{number}.gr", nk.graphio.Format.SNAP)
    with open(f"/Users/antoniaheiming/GIT/WorstCase/Beating-the-Worst-Case-in-Practice/graphGeneration/graph/MOC_{number}.gr", "r+b") as f:
        f.readline()  # Skip first line
        remaining = f.read()
        f.seek(0)
        f.write(remaining)
        f.truncate()

# factors a,b,c,d as used in graph 500 challenge, scale is log_2(1000)-log_2(100000)
    RMAT = nk.generators.RmatGenerator(round(math.log(nodes,2)), 16, 0.57, 0.19, 0.19, 0.05, weighted=False, reduceNodes=0).generate()
    nk.graphio.writeGraph(RMAT, f"/Users/antoniaheiming/GIT/WorstCase/Beating-the-Worst-Case-in-Practice/graphGeneration/graph/RMAT_{number}.gr", nk.graphio.Format.SNAP)

    with open(f"/Users/antoniaheiming/GIT/WorstCase/Beating-the-Worst-Case-in-Practice/graphGeneration/graph/RMAT_{number}.gr", "r+b") as f:
        f.readline()  # Skip first line
        remaining = f.read()
        f.seek(0)
        f.write(remaining)
        f.truncate()
    print(f"created graphs {number}")