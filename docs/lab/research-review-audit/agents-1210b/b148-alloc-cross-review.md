# b148: research cross-review of alloc-eng.md (MG-1143..1183) and edits from the lead's review of alloc-research.md

Doc-only, 2026-12-10 evening EST. Inputs: C:/GIT/MidiGenesis-tmp/alloc-eng.md, alloc-research.md, alloc-research-review.md;
spot checks: steer 844e3741f lines 209-213, lane wrapper names/PAUSE references in C:/GIT/MidiGenesis-tmp,
tests/governance/coverage_index.cmake at 4a617437b. Outcome-blind; no holdout path, ledger, money or commit.

## A1. Mapping of research table B (B1-B30)

| B# | Eng home | Verdict |
|---|---|---|
| B1-B6 | MG-1152; 1145-1147; 1148-1149; 1150-1151; 1144; 1153 | mapped |
| B7 | MG-1134 AC (H1-H5) | mapped (accepted form) |
| B8 | lane wrappers pause-lib.sh, *.pause.sh (outside the repo) | covered, see A2-3 |
| B9 | governance.coverage_index_counts (4a617437b) | covered, see A2-4 |
| B10 | MG-1162 | mapped, see A2-5 |
| B11, B12 | MG-1156..1159; MG-1161 | mapped |
| B13 | MG-1164 | mapped, see A2-6 |
| B14 | MG-1170 (+ MG-1082/1083) | mapped, see A2-7 |
| B15 | MG-1166 + MG-1115..1120 | partly; repoint ids are PARKED (A2-8) |
| B16 | MG-1126 | covered, but PARKED (A2-9) |
| B17 | MG-1053, 1113, 1006 | covered; MG-1113 PARKED (A2-9) |
| B18-B24 | MG-1171..1181, 1086 amendment (all PARKED) | mapped; matches research's PARKED rows |
| **B25** | none (MG-1165 test names, MG-1028 repo_check names, MG-1033 layout touch parts) | **unmapped**: folder renames tests/r6, tests/r7 and the frozen-fixture allow-list have no id |
| **B26** | none (MG-1113/1115..1120 are PARKED and doc-consolidation scoped) | **unmapped** |
| **B27** | none | **unmapped** (no "no live rounds" check anywhere in the draft) |
| **B28** | none (chore/cr19-living-backlog gives the backlog view and allocate, not the round6 plan generator or bind.cpp's round-plan glob) | **unmapped** |
| **B29** | none (MG-1170 is readability, not round names) | **unmapped** |
| **B30** | table E row 1 covers only the "Authoritative scope" paragraph | **unmapped** as a row; needs owner words |

Count: 24 of 30 mapped or covered (B7 as MG-1134 AC); **6 unmapped: B25-B30** (added after the eng draft's B1-B24
fold). Proposal: allocate after MG-1183 (MG-1184.. B25, B26, B27, B28, B29; B30 to table E as owner-words only), or
widen MG-1165 to B25 (folder + name renames with the B27 allow-list) and add B26-B29 as new ids; B27 should precede
RP-235's acceptance and share one allow-list file with RP-233.

## A2. Acceptance against research's need (mapped rows)

1. B1/MG-1152, B2/1145-1147, B3/1148-1149, B4/1150-1151, B5/1144, B6/1153, B11/1156-1159, B12/1161: acceptance
   meets the B row as written (G1 rule, 16/16 mock, no mg_core link, five-origin lineage, kill/restart hold, one
   identical validator call, E >= billed); existing ACs (MG-1079 003 fixtures, 1127, 1101) also fit. No change.
2. B7/MG-1134: H1-H5 "remaining windows not_attempted, Q = 0" is present. Add "in ctest" by name (e.g.
   `fullsong.window_outcomes` lists the H1-H5 cases) so RP-200 #12 has a receipt to cite.
3. B8: covered only by out-of-repo wrappers. Of the drivers listed, PAUSE is referenced by o/p1/rr/t1bseg pause
   variants, p1*, p2, p5, rp031-s2*, t1* scripts; offline-run.sh, offline-run2.sh, offline-run3.sh and o-run.sh do not
   reference it. RP-206 needs one "paused" log per lane and driver: ask the lead for a lane-to-wrapper list (incl.
   the offline driver) before the quiet window. No repo change requested.
4. B9: the check counts by family (R19-, REG:, RP-) with -D arguments; research's need was "fails when counts differ
   from 281 + 50". Confirm which family holds the 50 red-team lines and that the registered ROWS/R19/REG/RP values
   equal steer §7 (281 + 50); otherwise add it as an AC.
5. B10/MG-1162: vocabulary differs. Research needs the outcome label exact / tolerance / unavailable per leg; the
   draft emits leg types (same-host W, WSL, macOS, patched, not_run). Add: "each leg also carries exactly one of
   exact / tolerance / unavailable; planted tolerance leg never labelled exact". Predecessor MG-1115 is PARKED: drop
   it or the row cannot start before the next RC.
6. B13/MG-1164: add research's "same test set selected before and after (list diff = 0)" to the acceptance.
7. B14/MG-1170: research asked byte-identical outputs on dev, **synthetic and planted** inputs (CLAUDE.md Round 7
   rule); the draft says dev fixtures only. Add the two.
8. B15/MG-1166: add "every check that reads docs/lab documented in English (what it reads, what fails)". Reader
   repoints under PARKED MG-1115..1120 cannot serve RP-223 (P2, now): name a non-parked home or mark RP-223 waves
   as waiting.
9. B16/B17: MG-1126 and MG-1113 are PARKED. RP-189 (P1, now) can count without the check; RP-223 needs a working
    dangling-reader check before the first wave: confirm MG-1053 + MG-1006 fail on a dangling docs/lab reader, or
    unpark only the check part.

## A3. Rows that could touch research-owned, frozen or registered files, the paper pin, or quiet/paid windows

- MG-1164: acceptance scans "CLAUDE.md and maintained docs" for `-R`. Exclude docs/lab research docs (RP-227 owns
  them) and every frozen or dated record (experiments-r6.md, deviations.md, rulings, preregistration.json text);
  CLAUDE.md research section changes only via RP-236.
- MG-1165: renamed test names are cited by frozen records, the paper (pin 6e97dd06, Table A1), deviations.md and
  research docs. The map keeps old names resolvable; add "0 diffs in frozen/registered files and the paper pin;
  research docs reworded under RP-235".
- MG-1166: tools/ includes tools/ledger/repath.cpp. Add "the 23 registration paths byte-identical; repath.cpp list not
  edited, even path-only" (same rule as MG-1180).
- MG-1169: "maintained docs" must list engineering-owned docs only; research docs join through RP-224; one shared
  glossary with a named owner.
- MG-1170: scripts/experiments includes scripts hashed in *frozen.json and used by running lanes. Add "no edit to a
  file named in any *frozen.json or the registration list; no change reaches a running lane's binaries or scripts".
- MG-1153: reads recorded usage. Limit inputs to planted fixtures plus pre-fixed cost fields of lanes that have
  ended; no outcome fields (steer §3).
- MG-1145/1147/1152 (census, mock, receipt runs) and MG-1079 003 fixture runs: execution, not the doc-only S1/S2
  specify, must pause in quiet windows (E06/E13/E29/E41/E46/E49) and never touch the frozen bin-root.

## A4. Predecessors that should include a research RP row

| Eng row | Add | Why |
|---|---|---|
| MG-1152 | RP-191, RP-190 (domain) | RP-191 must be dated before any F0b-4 price receipt; domain and denominator come from the design |
| MG-1170 | RP-226 | the scope cites RP-226 findings |
| MG-1165 (and B25-B29 ids) | RP-233 | shared frozen allow-list |
| MG-1176 / MG-1177 | RP-230 | research inputs to the needs layers (then drop B22 from RP-230's predecessors to avoid a cycle) |
| MG-1180 | RP-232 (pin inventory part) | pinned folders must be known before the catalog (drop B24 from RP-232's inventory part) |
| MG-1174 | RP-228 (criteria) | pilot acceptance criteria fixed before the pilot runs (drop B19 from RP-228) |
| MG-1149, MG-1134 AC | RP-198 / RP-199 rule text and cases as **input artifacts**, not ledger edges | a ledger edge would cycle with RP-198 <- MG-1149 and RP-199 <- MG-1134 |

## A5. Scope and money

- MG-1154/1155/1160/1157-1159 trace to steer 844e3741f lines 209-213; MG-1163..1183 to the owner's 18:11 words (PM
  relay); MG-1163/1167/1168 rest on the Round 8 master plan, not steer: the owner window should name them.
- Money: no row adds spend; REAPER licence, pilot spend, MG-1101 funding and registration stay in table E.

## B. Lead's review points -> proposed edits to alloc-research.md

| # | Lead point | Proposed edit |
|---|---|---|
| 1 | RP-188..232 free in all three ledger copies | §0 add "RP-188..237 free (lead check covered ..232; RP-233..237 re-check at allocation)" |
| 2 | RP-188..195 reused as labels in b70/b73/b102/b103/b104 | §0 add one line naming those files as superseded label uses |
| 3 | RP-194 rescopes R19-37; refresh REG:L-07 and R19-37 rows | RP-194 Folds: "rescopes R19-37 (topic merge packet); refresh index rows REG:L-07 and R19-37 when allocated (research supplies text, lead writes the index)"; RP-209 acceptance adds those two refreshed rows |
| 4 | b16 lines 309/315 use "RP-196" as a worked example | §0 note: "b16's RP-196 is an example, not this RP-196" |
| 5 | B1-B12 eng homes | table B: add column "Eng home" (MG-1152; 1145-1147; 1148-1149; 1150-1151; 1144; 1153; MG-1134 AC; wrappers; coverage_index_counts; 1162; 1156-1159; 1161) |
| 6 | B13-B24 homes | same column: 1164; 1170+1082/1083; 1166+1115..1120; 1126; 1053/1113/1006; 1172/1173; 1174; 1174; 1175; 1176-1178/1181; 1179; 1180/1086/1181 |
| 7 | B8, B9 covered | RP-206 predecessor "eng: B8" -> "lane wrappers (CR-23, lead-owned)"; RP-209 "eng: B9" -> governance.coverage_index_counts |
| 8 | Eng predecessor ids per RP (§3 of review) | replace each "eng: Bn" in Predecessors with ids: RP-195 backlog view merge; 197 MG-1145; 198 MG-1134 AC, 1149; 199 MG-1134 AC; 200 per-receipt ids; 201 MG-1152, 1147; 202 MG-1079 (003), 1127, 1150/1151; 203 MG-1096; 204 MG-1101; 208 MG-1129; 218 MG-1156, 1090; 220 MG-1161; 222 MG-1162; 223 MG-1183, 1053/1113, 1099 am. 002; 224 MG-1169; 226 feeds MG-1170; 227 MG-1164, 1166; 228-232 MG-1174/1176/1177/1181/1175/1182/1180/1086 |
| 9 | RP-201/202 reviewers are non-writers of MG-1079 003 and MG-1152 | add to both acceptances |
| 10 | RP-206: research verifies, lead owns wrappers | RP-206 scope wording |
| 11 | RP-209 never writes coverage-index.tsv | acceptance: "0 research commits to coverage-index.tsv" |
| 12 | RP-207 P1 fields pre-fixed (steer §3) | already present; add "(steer §3)" |
| 13 | RP-189/194 cite MG-1099/1121/1122/1125/1126 and the one-home rule | add to both scopes |
| 14 | RP-212/219 local-only on existing binaries | add "released/bin-root binaries; no build" |
| 15 | RP-225 small, byte-identical; no repath.cpp paths or frozen tools | add "tools/ledger/repath.cpp paths" explicitly |
| 16 | RP-223 waves skip PARKED sources (MG-1183) | add to acceptance |
| 17 | RP-203 never triggers registration or spend | acceptance: "0 registration, 0 USD" |
| 18 | Builds needed first / 0 USD offline rows | §C note: RP-197..202, 208, 218, 220, 222 wait on eng builds; RP-210..217, 219, 221 run released binaries, new commands go as proposals |

Outside the lead's review (it stops at RP-232/B24): RP-233..237 and B25-B30 have no engineering review yet (A1).

## Counts

- Task A: 30 B rows: 24 mapped or covered, **6 unmapped (B25-B30)**; 9 acceptance notes (A2: 8 need edits:
  2-9); 7 file/window flags (A3); 7 predecessor additions (A4, 3 need cycle flips, 1 input-only);
  0 money additions, 1 scope note (MG-1163/1167/1168 outside steer).
- Task B: 18 lead points, 18 proposed edits (incl. the RP-194 / REG:L-07 / R19-37 refresh).
