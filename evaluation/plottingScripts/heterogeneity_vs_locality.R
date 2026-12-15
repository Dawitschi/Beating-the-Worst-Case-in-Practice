library(ggplot2)

args <- commandArgs(trailingOnly = TRUE)

degrees <- read.csv(args[1], strip.white = TRUE)
locality <- read.csv(args[2], strip.white = TRUE)
bfs <- read.csv(args[3], strip.white = TRUE)
names(degrees) <- trimws(names(degrees))
names(locality) <- trimws(names(locality))
degrees$heterogeneity <- degrees$heterogenity / log(10)
locality$graph <- basename(locality$graph)
locality <- subset(locality, localityMeasure %in% c("LocalClusteringCoeff", "DetourDistance") & locality >= 0)
locality <- reshape(locality[c("graph", "localityMeasure", "locality")], idvar = "graph", timevar = "localityMeasure", direction = "wide")
locality$locality <- (locality$locality.LocalClusteringCoeff + locality$locality.DetourDistance) / 2

pairs <- merge(subset(bfs, algorithm == "bfs"), subset(bfs, algorithm == "bibfs"),
               by = c("graph", "source", "target"), suffixes = c("_bfs", "_bbfs"))
excluded <- with(pairs, search_ms_bfs > 10000 | search_ms_bbfs > 10000)
cost <- aggregate(cbind(examined_edges_bbfs, graph_edges_bbfs) ~ graph, pairs[!excluded, ], mean)
cost$exponent <- with(cost, log(examined_edges_bbfs) / log(graph_edges_bbfs))
cost$graph <- basename(cost$graph)
data <- merge(merge(degrees[c("graph", "heterogeneity")], locality[c("graph", "locality")], by = "graph"), cost, by = "graph")

plot <- ggplot(data, aes(x = locality, y = heterogeneity, color = exponent)) +
  geom_point(size = 2) +
  scale_x_continuous(breaks = seq(0, 1, 0.1)) +
  scale_color_gradientn(colors = c("#DFFF40", "#E6DF00", "#ECA000", "#EF7950", "#CE3D7E", "#921C8B", "#50148B", "#001087"),
                        name = "Cost exponent: log(mean examined entries) / log(m)",
                        breaks = seq(0.3, 0.9, 0.1),
                        guide = guide_colorbar(barheight = grid::unit(13, "cm"), barwidth = grid::unit(0.8, "cm"))) +
  labs(title = "Graph structure and BBFS search cost",
       subtitle = paste(nrow(data), "graphs; seeded locality sampling; sampled heterogeneity"),
       x = "Estimated locality", y = "Degree heterogeneity: log10(population SD / mean)",
       caption = paste("Timing filter: either algorithm > 10 s;", sum(excluded), "pairs excluded")) +
  theme_bw(base_size = 14) +
  theme(panel.grid.major = element_line(color = "grey85", linetype = "dotted", linewidth = 0.4),
        panel.grid.minor = element_blank(), plot.title = element_text(face = "bold", hjust = 0.5),
        plot.subtitle = element_text(hjust = 0.5), plot.caption = element_text(hjust = 0.5),
        axis.title = element_text(margin = margin(15, 15, 15, 15)),
        legend.title = element_text(angle = 90, size = 10, hjust = 0.5), legend.title.position = "right")

output <- if (length(args) >= 4) args[4] else "evaluation/results/plots/heterogeneity_vs_locality.png"
dir.create(dirname(output), recursive = TRUE, showWarnings = FALSE)
ggsave(output, plot, width = 10, height = 8, dpi = 140)
