library(ggplot2)

args <- commandArgs(trailingOnly = TRUE)
ifub_csv <- if (length(args) >= 1) args[1] else "evaluation/csvFiles/AlgoValues/ifub_results.csv"
structure_csv <- if (length(args) >= 2) args[2] else "evaluation/csvFiles/graphValues/graph-summary.csv"
output <- if (length(args) >= 3) args[3] else "evaluation/results/plots/ifub_bfs_percentage.png"

if (!file.exists(ifub_csv) || file.size(ifub_csv) == 0) {
  stop("No iFUB results in ", ifub_csv, ". Use the CSV from a completed run.")
}

ifub <- read.csv(ifub_csv, strip.white = TRUE)
structure <- read.csv(structure_csv, strip.white = TRUE)
ifub <- subset(ifub, is.finite(as.numeric(diameter)) & graph_nodes > 0 & bfs_runs > 0)
ifub$bfs_percent <- with(ifub, 100 * bfs_runs / graph_nodes)

data <- merge(structure[c("graph", "locality", "heterogeneity")],
              ifub[c("graph", "bfs_percent")], by = "graph")
data <- subset(data, is.finite(locality) & is.finite(heterogeneity))
if (nrow(data) == 0) {
  stop("No connected graphs with matching iFUB results and structure measurements.")
}

plot <- ggplot(data, aes(x = locality, y = heterogeneity, color = bfs_percent)) +
  geom_point(size = 2) +
  scale_x_continuous(breaks = seq(0, 1, 0.1)) +
  scale_color_gradientn(
    colors = c("#DFFF40", "#E6DF00", "#ECA000", "#EF7950", "#CE3D7E", "#921C8B", "#50148B", "#001087"),
    name = "BFS runs used",
    trans = "log10",
    labels = function(percent) paste0(percent, "%")
  ) +
  labs(title = "Graph structure and iFUB search cost",
       x = "Estimated locality", y = "Degree heterogeneity") +
  theme_bw(base_size = 14) +
  theme(panel.grid.major = element_line(color = "grey85", linetype = "dotted", linewidth = 0.4),
        panel.grid.minor = element_blank(),
        plot.title = element_text(face = "bold", hjust = 0.5),
        plot.subtitle = element_text(hjust = 0.5))

dir.create(dirname(output), recursive = TRUE, showWarnings = FALSE)
ggsave(output, plot, width = 10, height = 8, dpi = 140)
