# Data model: Exact section repeat share metric

- **Section content**: `bar lengths` (list of ticks) and `notes` (ordered set of track index, relative start, duration,
  pitch). Empty when no pitched note starts in the section.
- **Transition**: sections i-1 and i in start-bar order. `compared` when either content is non-empty; `repeat` when bar
  lengths are equal and contents are equal and not empty.
- **Metric value**: registry value with raw = normalized = repeats / compared, confidence min(1, compared / 6), or unknown
  with a reason. Nothing is stored.
