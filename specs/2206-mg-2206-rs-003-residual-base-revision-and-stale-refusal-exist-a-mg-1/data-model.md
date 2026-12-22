# Data model: MG-2206

## BarDiffInput
| Field | Meaning |
|---|---|
| base | the song at the base revision (required) |
| edited | the song after the musician's edit (required) |
| baseRevision | "rev_..." id of the base (required, else ai.bar_diff.no_base) |
| headRevision | the branch head when built; set and different from baseRevision gives ai.bar_diff.stale |
| privateTracks | tracks never shared (MG-488) |
| policy | PrivacyPolicy (MG-488/MG-179 toggles) |
| model, system, instruction, maxTokens | the request frame (instruction is the musician's sentence, redacted) |

## BarDiffRequest
| Field | Meaning |
|---|---|
| baseRevision | copied from input |
| changedBar, firstBar, lastBar | 1-based window |
| beforeAvailable, afterAvailable | neighbour sides that exist |
| payload | JSON: base_revision, window, context (window scoped context), changed_bar_before (tracks of the base bar) |
| text | compact canonical JSON of payload (deterministic) |
| request | StructuredRequest: system + one user turn = instruction + text; no tools, no schema |

## Rules
- Exactly one changed bar (else ai.bar_diff.no_change / ai.bar_diff.not_one_bar).
- Only private changes: ai.bar_diff.private_only.
- Send gate: head != baseRevision gives ai.bar_diff.stale; provider not called.
