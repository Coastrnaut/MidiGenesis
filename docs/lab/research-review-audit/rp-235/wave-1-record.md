# RP-235 wave 1 (= RP-195): round words in research living docs

Research agent, 2026-12-10 (EST), worktree `research/paper` at b5f1fae94, not committed. Spec:
`specs/rp-195-living-doc-terminology-backlog/`. Inventory: RP-233 (walk commit 23c675bff, full table
`out/rp-233/inventory.tsv`); none of the files below changed between 23c675bff and b5f1fae94.

Owner basis (2026-12-10, PM relay, verbatim): 18:14 "its needs to remove all mentions of rounds and things from tests
and source code and documentation. we dont work in rounds anymore, its just current engineering work and the feature
backlog, that is a big part of the refactor and simplification"; 18:15 "All live files; frozen kept (Rec.)".

## How files were chosen

A file was in this wave when all of these hold: RP-189 says owner `research`, class `living`, no protected reason and
0 code readers, and it is not a `.py` file; it is not under `docs/lab/owner/` or `docs/lab/engineering/`, not a file or
folder entry of the RP-233 allow-list, not on the RP-189 registration list, not the rulings file; it is not named in
`rp-223/wave-1.txt` (read before every edit); and RP-233 gives it at least one live row. That is 41 files, of which 5 are
named in `rp-223/wave-1.txt` and were skipped, leaving 36.

Only a round word that places pending or future work ("planning use") was changed. Each change stays inside its line, so
every line count is the same and line-number citations elsewhere still work. Every date, id, hash, path and quotation is
unchanged.

## Changed files (4)

| File | Live rows | Lines changed (git diff --numstat) | Lines before | Lines after | Change |
|---|---:|---:|---:|---:|---|
| docs/lab/paper/README.md | 7 | 3 | 123 | 123 | "Round 8 replaces both scripts" and "until a Round 8 tool" now name a C++ port / C++ tool in the feature backlog |
| docs/lab/paper/reviews.md | 17 | 2 | 568 | 568 | open-items table, "Waits on" cells of items 14 and 18: "Round 8" now "Feature backlog: MG-1102, MG-1103" and "Feature backlog (current engineering work)" |
| docs/lab/paper/argument-map.md | 4 | 1 | 187 | 187 | heading "the evidence round must address" now "the evidence work must address" |
| docs/lab/paper/findings-backlog.md | 74 | 1 | 803 | 803 | FB-030 placement "Later round" now "Feature backlog, later" |
| **Total** | 102 | **7** | | | |

Findings backlog check: 22 "First raised in" lines and the same FB id list before and after (FR-007).

## Unchanged files and why their round words stay (32)

Reasons: `record-name` (past-tense name of a frozen or dated record or study, such as "the Round 6 registration" or the
"Round 8 plan" as a document title), `dated-fact` (what happened on a stated date), `quote` (quoted words, or a heading
the hash-pinned protocol requires), `other-meaning` (iteration rounds, literature review rounds, the frozen
"round-level" statistic of `v2/decision-rules.md`, rounding a number, the lab's song series), `path`, `fixed-record`
(file fixed before the runs of record or dated as a snapshot; spec Clarifications), `id` (R6-230, OD-R8-1, rules R1-R7,
RP-031 rows R5-R8).

| File | Live rows | Reasons |
|---|---:|---|
| docs/lab/clean.md | 26 | fixed-record (dated proposal, "Date: 2026-12-07", status proposal); record-name, path |
| docs/lab/literature-llm-composition.md | 4 | other-meaning (revision rounds in cited systems) |
| docs/lab/mg621-sentence/README.md | 1 | other-meaning (earlier lab rounds) |
| docs/lab/paper/SOURCES.md | 2 | other-meaning (literature review rounds 1 and 2) |
| docs/lab/paper/adversarial-review.md | 3 | other-meaning (review round heading; rounding of 9.35) |
| docs/lab/paper/argument-nodes/C01.md | 5 | other-meaning (review rounds 7-8); id (CL-R6..R8) |
| docs/lab/paper/argument-nodes/C02.md | 4 | other-meaning (review rounds 4, 5) |
| docs/lab/paper/argument-nodes/C06.md | 3 | other-meaning (revision rounds, multi-round loop) |
| docs/lab/paper/argument-nodes/C10.md | 3 | other-meaning (review rounds 3-5) |
| docs/lab/paper/argument-nodes/C11.md | 3 | other-meaning (review rounds 5-7) |
| docs/lab/paper/argument-nodes/C16.md | 4 | other-meaning (review rounds 4-7) |
| docs/lab/paper/baseline.md | 9 | dated-fact (dated updates of 2026-12-03); path (docs/round3, round2 benchmark); record-name (round-2 holdout) |
| docs/lab/paper/final-audit.md | 1 | other-meaning (rounds to 11) |
| docs/lab/paper/handoff.md | 2 | fixed-record (dated handoff RP-037, 2026-12-03, pinned f30c9b8d) |
| docs/lab/paper/manuscript-node-audit.md | 2 | other-meaning (multi-round loop) |
| docs/lab/paper/novelty-matrix.md | 2 | other-meaning (ComposerX twelve rounds) |
| docs/lab/paper/technical-report.md | 24 | record-name (Round 8 plan, OD-R8 glossary); other-meaning (round-level rule RL-1, multi-round loop, cited four rounds, review section 'Round 2'); path; id; line 31 is the one allowed glossary line |
| docs/lab/paper/v2/README.md | 12 | record-name (Round 6 evidence pack, Round 7 migration); other-meaning (round 2 and round 3 review grades); id |
| docs/lab/paper/v2/factcheck-brief.md | 5 | record-name (Round 6 evidence pack); path; other-meaning (round 2 grade) |
| docs/lab/paper/v2/limitations-prerun.md | 5 | fixed-record ("Written before any Round 6 run of record", 2026-12-06) |
| docs/lab/paper/v2/narrative-plan.md | 10 | fixed-record ("Fixed before any Round 6 run of record"); line 73 "Round 7 priority 2" names the follow-up design note and is a later-wave candidate once the file is released from its pre-run status |
| docs/lab/paper/v2/placeholders.md | 386 | id (365 R6-NNN rows); record-name ("claim grade after Round 6 by rule"); path |
| docs/lab/paper/v2/redteam-brief.md | 5 | record-name (Round 6 results); path |
| docs/lab/paper/v2/regrade-worksheet.md | 22 | record-name ("unmoved by Round 6"); other-meaning (round 2 grade); id |
| docs/lab/paper/v2/reproduction-plan.md | 8 | fixed-record (dated draft 2026-12-06); quote (owner words); path |
| docs/lab/paper/v2/rp031-report.md | 9 | quote ("Cost for Round 7" follows the hash-pinned `v2/rp031-protocol.md` purpose line); path; id (rows R5-R8) |
| docs/lab/paper/v2/sections-5-7-draft.md | 55 | fixed-record ("Drafted before any Round 6 result"); other-meaning (round-level count, RL-1); path (experiments-r6.md) |
| docs/lab/pipeline-map.md | 1 | path (docs/round4/role-toolsets.md) |
| docs/lab/round6/e17-transition-variants/README.md | 3 | path |
| docs/lab/round6/paper-code-mismatches.md | 25 | dated-fact (planning session 2026-12-03 and dated notes; items cited by line number from findings-backlog.md); quote ("Defer past Round 6"); other-meaning (revision rounds) |
| docs/lab/round6/power-recheck.md | 20 | other-meaning (round-level power, the frozen Holm level); record-name (title); path |
| docs/lab/songs2/NOTES.md | 3 | fixed-record (dated lab note "round 2 (2026-12-02)", the lab's own song series) |
| **Total** | 667 | |

36 files, 769 live rows: 102 in changed files (7 lines changed), 667 in unchanged files (the 5 skipped files hold 15 more).

## Skipped: named in rp-223/wave-1.txt (5)

docs/lab/paper/candidate-studies.md (9 rows), docs/lab/songs/TRIAL.md (2), docs/lab/paper/v2/reproduction-C.md (2),
docs/lab/prompt-kit/test-protocol.md (1), docs/lab/prompt-kit/README.md (1). These are another agent's merge sources or
targets; candidate-studies.md "Round 8 §2.3" and "Round 8 master plan" rows are document names (record-name) in any case.

**After RP-223 wave 1 was committed (781a01667, research lead's message):** the merge targets were released for
rewording. Re-read at 781a01667:

- docs/lab/paper/candidate-studies.md (research, living, 0 code readers): now in scope, unchanged. Its round words are
  paths (`rev10-round8-handoff.md`, `round8-plan.md` on `round8/integ`), document names ("Round 8 master plan section
  7.3", "Round 8 §2.3", record-name), a dated owner placement of 2026-12-09 (dated-fact) and "round trip" (other-meaning).
  No planning use.
- docs/lab/paper/experiments.md (8 code readers) and docs/lab/songwriter-guide.md (2 code readers): not edited (read by
  code; later wave with engineering). Their merged sections keep their dated facts verbatim.
- The three files dropped from wave-1.txt (songs2/NOTES.md, round6/power-recheck.md, paper/v2/reproduction-plan.md) were
  not edited.
- The six wave-1 sources are now pointers; their round words left with the merged text.

## b103 part 3 section B files outside this wave

| File | Why not edited here |
|---|---|
| docs/lab/paper/manuscript.md | 6 code readers (RP-189); later wave with engineering |
| docs/lab/paper/technical-report.md | in scope; no planning use found (see above) |
| docs/lab/paper/findings-backlog.md | in scope; changed (see above) |
| docs/lab/eng-support/opportunities.md | engineering-owned; engineering's own change |
| docs/lab/research-review-audit/rc1-disclosure-register.md | allow-listed dated-record folder |
| docs/lab/paper/candidate-studies.md | named in rp-223/wave-1.txt |
| CLAUDE.md research section | outside this brief (never edited by this agent) |
| b98 design and 400 USD study drafts | dated records under research-review-audit/ (allow-listed) |

## Left for later RP-235 waves

Engineering-owned docs/lab files (2,368 RP-233 live rows in 90 files), research Python (36 files, 2,058 lines; B29 and the
C++ port), files with code readers (manuscript.md), the fixed-record files once the research lead releases them, and the
five files skipped above after the RP-223 merge lands.
