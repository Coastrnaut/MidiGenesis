# Research: MG-141

## Identifier freezing
- **Decision**: the committed JSON stores `preset_ids`, `metric_ids` and `strategy_ids`; `check` regenerates only those, so round-2 additions never break the test while any change to a baseline output does.
- **Alternative**: compare full registries (breaks on every addition).

## Redundancy statistic
- **Decision**: Pearson r over songs where both metrics are known; flag |r| ≥ 0.95 with n ≥ 8; constant metrics reported separately. Rationale: simple, reproducible, matches spec FR-005; Spearman is listed as future work.

## Strategy similarity
- **Decision**: cosine similarity of 12-bin pitch-class and 8-bin log-spaced onset-interval histograms (bins: ≤60, ≤120, ≤240, ≤480, ≤960, ≤1920, ≤3840, >3840 ticks); flag pairs ≥ 0.98 on both within the same primary role. Fingerprint inequality already proves non-aliasing; this audit looks for semantic near-duplicates.

## Number formatting
- **Decision**: `std::snprintf("%.6f")` with `-0.000000` normalised to `0.000000`; avoids platform printf differences in MSVC Debug/Release (same CRT).
