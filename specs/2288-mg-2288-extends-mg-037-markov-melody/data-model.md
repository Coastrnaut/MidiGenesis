# Data model: MG-2288

markovMotifComparison: order (1), baseline {sequences (5), intervals (int)}, rows[] in plan motif order.
Row: id (string; "melody" when the song has no motif), source ("notes" | "degrees" | "melody"), intervals (int[]),
reason (null | "no_intervals"), baseline {mean_log2 (6 decimals), seen_share (6 decimals)}, project ({mean_log2,
seen_share} | null), project_reason (null | "no_motif" | "project_too_short"), closer_to ("baseline" | "project" | "tie" |
null when either side is missing).
