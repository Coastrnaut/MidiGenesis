# Outside converge: MG-3380 (non-chord tones classified in the adherence segments)

Date: 2026-12-24 · Commit: fc642405e1 · Batch: batch-04 (outside converge, decision 446 A3, 5b)
Outcome: converged · Gaps: 0

Entry points:
- CLI `studio adherence --segments`: addAdherenceCommand src/cli/studio/studio_adherence.cpp:174 -> cmdAdherence :52 ->
  :92-93 analysis::addChordFitSegments (src/analysis/chord_fit_span.cpp:156) -> classifyNonChordParts :167
  (src/analysis/non_chord_class.cpp:110) -> segment keys chord_fit_span.cpp:98-101, track counts :168-169, text :210.
- MCP `evaluate.adherence` with `segments`: registered src/mcp/tools/evaluation_tools.cpp:1016 (param :1015) ->
  adherence :749 -> :756, :782 addChordFitSegments (same chain).
N = src/analysis/non_chord_class.cpp.

Tests: S = evaluation.chord_fit_segments (tests/core_standalone/chord_fit_segments_check.cpp, through the real CLI
command and MCP tool; tier_gate; Passed); C = evaluation.non_chord_class (tests/core_standalone/non_chord_class_check.cpp;
tier_gate; Passed); MG-3375: evaluation.chord_fit_span (tier_gate; Passed).

| Item | Caller from entry point | Gate test | User-facing text | Gap |
|---|---|---|---|---|
| FR-001 class, reason, flag, resolves_to | CLI and MCP chains; chord_fit_span.cpp:98-101 | S (check.cpp:130-142); C | reason texts N:8-34; S checks the suspension reason verbatim (check.cpp:133) | none |
| FR-002 order of classes, step, strong beat, rewritten chord | N:110 and the rules N:60-95 | C (suspension, unexplained, bassLines, approachedAndLeft, edges, rewritten, plants) | reasons incl. "accented, "; checked by C | none |
| FR-003 advisory vs flagged | chord_fit_span.cpp:101 | S (check.cpp:132, :142) | "advisory" / "flagged"; checked by S | none |
| FR-004 non_chord counts, flagged, text ", flagged F" | chord_fit_span.cpp:168-169, :210 | S (check.cpp:136, :143-144, :153-154) | ", flagged 1"; checked by S | none |
| FR-005 MG-2039 rules; MG-3375 output unchanged | chord_fit_span.cpp; studio_adherence.cpp:82 (no-segments path) | evaluation.chord_fit_span; S (off run has no segments) | default output; checked | none |
| FR-006 MCP same keys | evaluation_tools.cpp:782 | S (MCP chord_fit equals the CLI's, check.cpp:243-248) | same | none |
| FR-007 common-practice classes only, no metric row | N | C | none | none |
| SC-001 fixture A one suspension, 0 flagged | CLI chain | S (check.cpp:132-136) | as above | none |
| SC-002 fixture B 1 flagged | CLI chain | S (check.cpp:142-144) | ", flagged 1" | none |
| SC-003 walking bass 4 passing, 0 flagged; root-fifth 0 | CLI chain; N | S (check.cpp:153-154); C (bassLines) | none | none |
| SC-004 without --segments unchanged | studio_adherence.cpp:82 | S; evaluation.chord_fit_span | none | none |

No gaps. Docs: docs/cli/README.md and docs/mcp/README.md name the classes (T006).
tasks.md unchanged. This file replaces the 2026-12-23 inside read.
