# Data model: RP-134 (C17 node)

## Claim node (`docs/lab/paper/argument-nodes/C17.md`)
Heading `### C17 (RP-134) - <short title>`, then six bold-labelled bullets:
| Field | Content rule |
|---|---|
| Claim (final) | 1-2 sentences; brief adherence stated as untested |
| Warrant | "C17, because ..." over R1-R4 |
| Qualifiers | scope limits per reason; circularity |
| Strongest counterargument | register entry + Response (concession and scoped rebuttal) |
| Experiments | X1-X7 each: bears (with result) or does not bear; none tests the claim itself |
| Edges | target claim, relation (supports, depends on, qualifies, sibling, related), one-line justification, status label |

Outside the six fields: **Open items** block and **Check:** pending (lead adversarial check).

## Edge
from C17, to Cxx, relation, justification, status (`confirmed` / `revised` / `new` / `proposed`).

## Trace row (`specs/rp-134-c17-argument/trace.md`)
| node statement | source (work_key + locator, counterarguments.md C17, or experiments.md Xn) | counted / pending re-review |

## State
draft (after RP-102..RP-105) → self-audited (trace complete, word count) → lead adversarial check → merged into
argument-map.md by the lead.
