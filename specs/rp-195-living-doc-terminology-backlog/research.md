# Research: RP-195 living-doc terminology

## D1. Scope test
- Decision: the five-condition editable-file test of the spec, applied by joining RP-189 (owner research, class living,
  empty protected reason, code readers 0, not .py) with RP-233 live text rows; then dropping allow-list, registration,
  owner/, engineering/ and wave-1.txt paths.
- Rationale: both inventories were made at the same walk commit 23c675bff and none of the candidates changed since
  (`git diff --stat 23c675bff HEAD` on them is empty at the wave's start).
- Alternatives: a fresh walk (rejected: duplicates RP-233).

## D2. Planning use vs kept use
- Decision: only a round word that places pending or future work is changed. Names of the frozen study ("Round 6
  registration", "Round 6 runs of record"), document titles ("Round 8 plan"), dated statements, quotes, ids, paths, the
  frozen "round-level" statistic and other meanings (iteration rounds, literature review rounds, rounding) stay.
- Rationale: RP-195 acceptance allows past-tense names of frozen records; O-18:15 "frozen kept"; changing dated statements
  would alter records.
- Alternatives: replace every "Round 6" with "the registered experiments" (rejected: rewrites record names, and the
  result would still need the old name for traceability).

## D3. Line-preserving edits
- Decision: replacements stay inside their line; markdown table cell counts stay the same.
- Rationale: files such as findings-backlog.md and paper-code-mismatches.md are cited by line number.

## D4. b103 section B files out of scope
- Decision: manuscript.md (6 code readers), eng-support/opportunities.md (engineering-owned),
  research-review-audit/rc1-disclosure-register.md (allow-listed dated-record folder), CLAUDE.md (never edited here),
  b98 and 400 USD study drafts (dated records under research-review-audit/) are not edited; candidate-studies.md is named
  in rp-223/wave-1.txt and is skipped.
- Rationale: the brief's exclusions.

## D5. Pre-run and dated living files
- Decision: files that state they were fixed before the runs of record or are dated snapshots (narrative-plan.md,
  limitations-prerun.md, sections-5-7-draft.md, reproduction-plan.md, handoff.md, clean.md, baseline.md) are not edited
  (`fixed-record`).
- Rationale: their wording was fixed before results; editing it after results exist would blur that record.
