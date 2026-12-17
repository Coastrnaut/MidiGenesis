# Data model: MG-3645
- Guide: notes from `registry.run(id, section input)`; register [lo, hi] = edited notes' min..max widened to 12.
- Onset group: edited notes with equal start, ordered by pitch then input order; group of k maps guide group of m by
  index round(r*(m-1)/(k-1)) (k > 1); k = 1 takes the guide pitch nearest the original (ties lower).
- Guide group for onset t: guide notes with start <= t < end; else those at the latest guide onset <= t; else at the
  first guide onset > t.
- In-place contract row: `<id>` + param `in_place`; fp_min = chord lane, fp_default = line lane, fp_max `-`; effect.
