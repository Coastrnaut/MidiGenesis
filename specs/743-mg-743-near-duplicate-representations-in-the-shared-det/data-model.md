# Data model: Near-duplicate representations (MG-743)

## Representation (enum)
`interval` | `contour` | `onset`. Unit: `steps` (interval, contour) or `bars` (onset).

## Selection
| Field | Meaning |
|---|---|
| track | -1 = every pitched track; otherwise a track index (`simrepr.bad_track` if out of range or not pitched) |
| span | half-open [start, end) ticks; default whole song (`simrepr.bad_span` when end <= start) |
| voices | `all` (default, every MG-687 voice line) or `top` (`top1` only) |

## ReprSet
| Field | Meaning |
|---|---|
| representation, n, unit, version | naming fields (version `mg-743/1`) |
| voices | `all` or `top` |
| grams | sorted distinct symbol sequences (exact) |
| windows | number of windows that produced an element (with repeats) |

## ReprComparison
| Field | Meaning |
|---|---|
| representation, n, unit, version | from the two sets (must agree, else `simrepr.mismatch`) |
| known | false when either set is empty |
| size_a, size_b, shared | set sizes and intersection size |
| resemblance | |A∩B| / |A∪B| (absent when unknown) |
| containment_a_in_b | |A∩B| / |A| (absent when unknown) |
| containment_b_in_a | |A∩B| / |B| (absent when unknown) |

Validation: n 2..16 for steps, 1..8 for bars (`simrepr.bad_n`).
