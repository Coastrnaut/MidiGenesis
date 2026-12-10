# b131: full-text marker fixes applied from b128

Source: agents-1210b/b128-fulltext-checks.md. Line numbers are after the edit. Not committed.

- manuscript.md:908-909 (Laban): "agentic use of generic file and Python tools did not improve results (Laban et al. 2026, abstract)" → "four GPT-family models given a basic harness with file and Python tools degraded documents more than without tools (on average 6% more after 20 interactions; Laban et al. 2026, Section 4.2)"
- manuscript.md:910-911 (Rajesh): "models followed a tool's stated conclusion even when it was wrong and failed more often ... (Rajesh et al. 2026; not checked against full text)" → "five audio-language models followed a tool's stated conclusion even when it was wrong, and most failed more often ... (Rajesh et al. 2026)"
- manuscript.md:1178-1179 (Laban): "agentic use of generic tools did not improve delegated document edits (Laban et al. 2026, abstract)" → "four GPT-family models with generic file and Python tools degraded delegated document edits more than without them (Laban et al. 2026)"
- manuscript.md:1231 (Liu and Tang): "(Liu and Tang 2026; the 0.160 baseline is in the abstract; reranking, ABC and 0.393: full text not checked)" → "(Liu and Tang 2026, Table 3)"
- manuscript.md:1240-1241 (Rajesh): "models followed a tool's stated conclusion even when it was wrong (Rajesh et al. 2026; not checked against full text)" → "five audio-language models followed ... (Rajesh et al. 2026, Section 3)"
- manuscript.md:216 (SeraEdit, Table 1): "Constructed errors (180 invalid patches, not checked against full text)" → "Constructed errors (180 invalid patches, R1 manuscript)"
- technical-report.md:171 (SeraEdit): "rejected (after one detector fix; not checked against full text), including 20 of 20 stale-source and 20 of 20 protected-scope patches" → "rejected (after one detector fix), including 20 of 20 stale-source and 20 of 20 protected-scope patches (R1 manuscript Section 3.2 and the deposit's detection report)"; the version-of-record caveat (lines 174-175) kept
- technical-report.md:1402-1403 (Laban): "agentic use of generic file and Python tools did not improve results (Laban et al. 2026, abstract)" → "four GPT-family models given a basic harness with generic file and Python tools degraded documents more than without tools, by 6% on average after 20 interactions (Laban et al. 2026, Section 4.2)"
- technical-report.md:1403-1404 (Rajesh): "five models followed ... They failed more often ... (Rajesh et al. 2026; not checked against full text)" → "five audio-language models followed ... Most failed more often ... (Rajesh et al. 2026)"

Not changed: TR lines 52-60 Liu and Tang numbers (unmarked; general-LLM qualifier on the metre figure kept; optional "(Table 23)" not added). "No tool checked the content" stays removed.
Counts: 9 places (manuscript 6, technical report 3); markers removed: "abstract" 3, "full text not checked" 1, "not checked against full text" 5; remaining markers 0. Line endings unchanged (manuscript CRLF, technical report LF).
