#!/usr/bin/env Rscript
# Global Clustering vs. Detour Distance
# Colored by Dominance reduction_ratio = c / n = largest_comp_size / orig_nodes
# Usage:
#   Rscript plot_global_vs_detour-v3.R locality.csv dominance.csv [output_dir]

suppressPackageStartupMessages({
  library(ggplot2)
  library(dplyr)
  library(tidyr)
  library(readr)
})

args <- commandArgs(trailingOnly = TRUE)
locality_csv  <- if (length(args) >= 1) args[1] else "locality.csv"
dominance_csv <- if (length(args) >= 2 && args[2] != "") args[2] else NA
out_dir       <- if (length(args) >= 3) args[3] else "plots"
dir.create(out_dir, showWarnings = FALSE, recursive = TRUE)

loc <- read_csv(locality_csv, show_col_types = FALSE, trim_ws = TRUE)
names(loc) <- trimws(names(loc))

df_wide <- loc %>%
  filter(localityMeasure %in% c("GlobalClusteringCoeff", "DetourDistance")) %>%
  mutate(locality = ifelse(localityMeasure == "DetourDistance" & locality < 0, NA_real_, locality)) %>%
  select(graph, localityMeasure, locality) %>%
  pivot_wider(names_from = localityMeasure, values_from = locality) %>%
  filter(!is.na(GlobalClusteringCoeff), !is.na(DetourDistance))

if (!is.na(dominance_csv) && file.exists(dominance_csv)) {
  dom <- read_csv(dominance_csv, show_col_types = FALSE, trim_ws = TRUE)
  names(dom) <- trimws(names(dom))
  dom <- dom %>%
    mutate(
      graph = basename(filename),
      reduction_ratio = largest_comp_size / orig_nodes
    )
  df_wide <- df_wide %>% inner_join(dom, by = "graph")

  p <- ggplot(df_wide, aes(x = GlobalClusteringCoeff, y = DetourDistance, color = reduction_ratio)) +
    geom_abline(slope = 1, intercept = 0, linetype = "dashed", color = "grey50", linewidth = 0.7) +
    geom_point(alpha = 0.85, size = 2.5) +
    scale_color_viridis_c(limits = c(0, 1), name = "Reduction Ratio (c / n)") +
    coord_fixed(xlim = c(0, 1), ylim = c(0, 1)) +
    labs(
      title = "Global Clustering vs. Detour Distance",
      x = "Global Clustering Coefficient",
      y = "Detour Distance"
    )
} else {
  p <- ggplot(df_wide, aes(x = GlobalClusteringCoeff, y = DetourDistance)) +
    geom_abline(slope = 1, intercept = 0, linetype = "dashed", color = "grey50", linewidth = 0.7) +
    geom_point(color = "#2F855A", alpha = 0.75, size = 2.4) +
    coord_fixed(xlim = c(0, 1), ylim = c(0, 1)) +
    labs(
      title = "Global Clustering vs. Detour Distance",
      subtitle = "Each point is one graph; compares global triangle density against edge detour locality",
      x = "Global Clustering Coefficient",
      y = "Detour Distance"
    )
}

p <- p + theme_bw(base_size = 12) +
  theme(panel.grid.minor = element_blank(), plot.title = element_text(face = "bold"))

ggsave(file.path(out_dir, "global_vs_detour.png"), p, width = 7, height = 6, dpi = 300)
ggsave(file.path(out_dir, "global_vs_detour.pdf"), p, width = 7, height = 6)
message("Saved: ", file.path(out_dir, "global_vs_detour.png"))
