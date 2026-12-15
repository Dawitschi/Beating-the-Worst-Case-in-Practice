library ( dplyr )
library ( tidyr )
library ( ggplot2 )
 
input_file <- "evaluation/sheet2/exercise1/newGraphs.csv"
output <- "graphGeneration/plots"
bfs <- "evaluation/bfs_newGraphs.csv"

bfs_results <- read.csv(bfs)

bfs_results <- read.csv(bfs)
paired_bfs <- subset(
  merge(
    subset(bfs_results, algorithm == "bfs"),
    subset(bfs_results, algorithm == "bibfs"),
    by = c("graph", "source", "target"),
    suffixes = c("_bfs", "_bbfs")
  ),
  is.finite(search_ms_bfs) & is.finite(search_ms_bbfs) &
    search_ms_bfs <= 10000 & search_ms_bbfs <= 10000
)

graph_times_bfs <- aggregate(
  paired_bfs[c("search_ms_bfs", "search_ms_bbfs")],
  by = list(graph = paired_bfs$graph),
  FUN = mean
)
graph_times_bfs$speedup <- graph_times_bfs$search_ms_bfs / graph_times_bfs$search_ms_bbfs


results <- read.csv(input_file)
degrees <- lapply(trimws(results$degrees), function(x) {
  as.numeric(strsplit(x, "\\s+")[[1]])
})
secondDegrees <- lapply(trimws(results$secondDegrees), function(x) {
  as.numeric(strsplit(x, "\\s+")[[1]])
})
second_degree_ratios <- Map(
  function(second, first) second / first,
  secondDegrees,
  degrees
)
slope <- lapply(
  degrees,
  function(x) {
    thresholds <- quantile(x, c(0.16, 0.84), type = 1)
    y <- sapply(thresholds, function(t) mean(x > t))
    normalized_x <- thresholds / mean(x)
    return(-diff(y) / diff(normalized_x))
  }
)

results$mean_degree <- sapply(degrees, mean)
results$median_degree <- sapply(degrees, median)
results$degree_sd   <- sapply(degrees, sd)
results$secondDegreeRatio <- sapply(second_degree_ratios, mean)
results$slope <- slope

results <- mutate(results, heterogenity = log(degree_sd/mean_degree))

idx <- match(results$graph, graph_times_bfs$graph)
results$speedup <- graph_times_bfs$speedup[idx]

results <- results %>%   mutate(class = sapply(strsplit(graph, "_"), `[`, 1))

ggplot(results, aes(x = heterogenity, y =log(speedup), col = class)) +geom_point() + xlab("heterogenity") + ylab("BfS-Speedup")
