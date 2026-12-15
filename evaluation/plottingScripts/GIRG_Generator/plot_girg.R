library(dplyr)
library(ggplot2)
library(patchwork)

args <- commandArgs(trailingOnly = TRUE)
girg_csv   <- if (length(args) >= 1) args[1] else "girg_results.csv"
sheet1_csv <- if (length(args) >= 2) args[2] else NA_character_

girg <- read.csv(girg_csv, na.strings = c("NA", "NaN")) %>%
  mutate(
    het_log10       = log10(cv_deg),
    rel_kernel_size = largest_comp / orig_n,
    bibfs_cost_exp  = ifelse(
      !is.na(bibfs_exam) & bibfs_exam > 0 & orig_m > 1,
      log(bibfs_exam) / log(orig_m),
      NA_real_
    )
  ) %>%
  filter(is.finite(het_log10), is.finite(locality))

girg_cfg <- girg %>%
  group_by(ple, T) %>%
  summarise(
    het_log10       = mean(het_log10, na.rm = TRUE),
    locality        = mean(locality, na.rm = TRUE),
    bibfs_cost_exp  = mean(bibfs_cost_exp, na.rm = TRUE),
    rel_kernel_size = mean(rel_kernel_size, na.rm = TRUE),
    .groups = "drop"
  )

# =====================================================================
top_labels  <- girg_cfg %>% filter(T == min(T))
left_labels <- girg_cfg %>% filter(ple == max(ple))

p_fig3 <- ggplot(girg_cfg, aes(x = het_log10, y = locality)) +
  geom_path(aes(group = ple), color = "#4daf4a", linewidth = 0.6) +
  geom_path(aes(group = T),   color = "#4daf4a", linewidth = 0.6) +
  geom_point(color = "#2b7a2b", size = 2.4) +
  geom_text(
    data = top_labels,
    aes(label = paste0("ple=", ple)),
    angle = 35, hjust = -0.1, vjust = -0.3, size = 2.8, color = "#1b4d1b"
  ) +
  geom_text(
    data = left_labels,
    aes(label = paste0("T=", T)),
    hjust = 1.15, size = 2.8, color = "#2b7a2b"
  ) +
  coord_cartesian(xlim = c(-0.85, 1.25), ylim = c(0, 1.02)) +
  labs(
    title = "GIRG Parameter Space",
    x = "heterogeneity",
    y = "locality"
  ) +
  theme_bw(base_size = 11)

ggsave("girg_params_space.png", p_fig3, width = 8, height = 6.5, dpi = 200)

# =====================================================================
vivid_palette <- c("#440154", "#414487", "#2a788e", "#22a884", "#7ad151", "#fde725")
p_bibfs <- ggplot(girg_cfg, aes(x = het_log10, y = locality, color = bibfs_cost_exp)) +
  geom_point(size = 3.0) +
    scale_color_gradientn(
      colours = vivid_palette,
      limits = c(0.2, 1.0),
      oob = scales::squish,
    name = "exponent x"
  ) +
  coord_cartesian(xlim = c(-0.7, 1.2), ylim = c(0, 1)) +
  labs(
    title = "GIRG Generator - BiBFS ",
    x = "heterogeneity",
    y = "locality"
  ) +
  theme_bw(base_size = 11)

p_vc <- ggplot(girg_cfg, aes(x = het_log10, y = locality, color = rel_kernel_size)) +
  geom_point(size = 3.0) +
  scale_color_gradientn(
    colours = vivid_palette,
    limits = c(0, 1),
    name = "kernel/n"
  ) +
  coord_cartesian(xlim = c(-0.7, 1.2), ylim = c(0, 1)) +
  labs(
    title = "GIRG Generator - Vertex Cover",
    x = "heterogeneity",
    y = NULL
  ) +
  theme_bw(base_size = 11)

if (!is.na(sheet1_csv) && file.exists(sheet1_csv)) {
  s1 <- read.csv(sheet1_csv, stringsAsFactors = FALSE) %>%
    mutate(het_log10 = log10(cv_deg)) %>%
    filter(is.finite(het_log10), is.finite(locality))

  s1_xlim <- range(c(girg_cfg$het_log10, s1$het_log10), na.rm = TRUE)

  p_s1_bibfs <- ggplot(s1, aes(x = het_log10, y = locality, color = bibfs_cost_exp)) +
    geom_point(size = 2.6, alpha = 0.9) +
    scale_color_gradientn(colours = vivid_palette, limits = c(0.2, 1.0), oob = scales::squish,
                          name = "exponent x") +
    coord_cartesian(xlim = s1_xlim, ylim = c(0, 1)) +
    labs(title = "Sheet 1 — BiBFS", x = "heterogeneity", y = "locality") +
    theme_bw(base_size = 11)

  p_s1_vc <- ggplot(s1, aes(x = het_log10, y = locality, color = rel_kernel_size)) +
    geom_point(size = 2.6, alpha = 0.9) +
    scale_color_gradientn(colours = vivid_palette, limits = c(0, 1), name = "kernel/n") +
    coord_cartesian(xlim = s1_xlim, ylim = c(0, 1)) +
    labs(title = "Sheet 1 — Vertex Cover", x = "heterogeneity", y = NULL) +
    theme_bw(base_size = 11)

  combined <- (p_bibfs + coord_cartesian(xlim = s1_xlim) | p_vc + coord_cartesian(xlim = s1_xlim)) /
              (p_s1_bibfs | p_s1_vc) + plot_layout(guides = "collect")
  ggsave("girg_sheet1_perf.png", combined, width = 12, height = 8.5, dpi = 200)
} else {
  combined <- (p_bibfs | p_vc)
  ggsave("bibfs_vc_girg.png", combined, width = 11.5, height = 5.0, dpi = 200)
}

cat("Done.\n")