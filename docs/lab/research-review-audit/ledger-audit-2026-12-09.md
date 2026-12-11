# Research ledger audit against tonight's commits (2026-12-09)

Research, 2026-12-09 (EST). Checks `docs/lab/paper/ledger.json` against the commits on `research/paper` from
`git log --since="2026-12-09 12:00"`, up to 523bef346 (20:24 EST). Only committed work counts. Uncommitted edits in
the worktree at audit time (manuscript.md, x06-research-closeout-checklist.md) were not read and do not count.
Nothing under `out/` was opened or searched.

## 1. What the ledger showed before the audit

- 181 features, RP-001..RP-157 and RP-164..RP-187. 180 done, 1 blocked (RP-031).
- Last history entry: 2026-12-05. No entry for any of tonight's work.
- No feature for: REV-16, reviews.md, the 400 USD study, the funding triggers, the RC1 disclosure register, the
  supplement ranked package, the doc cut or the findings backlog.

## 2. Ledger edits made

| Feature | Before | After | What changed |
|---|---|---|---|
| RP-031 Provider experiments | blocked, no evidence | **in_progress** | Evidence pointers to the commits below; `progress` (done / open); the 2026-12-06 blockers moved to `blockers_history`, `blockers` now empty; history entry. Not done: stage 2, analysis and the filled report are open. |
| RP-028 Experiment inventory | done | done | One post-done evidence pointer: experiments.md rebuilt (88ef63c85, d0266fbfe; draft a20ebd4bc, discrepancies 99621d858); history entry. |
| RP-034 Draft | done | done | One post-done evidence pointer: REV-16 split and placement, fact-check, technical report pass; history entry. Status left done: the new work belongs to RP-188 (proposed). |
| `current` / `next_action` | null / RP-179 chores | unchanged / RP-031 stage 2, then allocation of the proposals below | `current` left null. |

RP-031 evidence used:

- Step 0 and pre-call records: 474afb218 (n=6, k=10 before any call), e6a53c632, b42cdd2b0, a3c34cad1, b26c8bcbb
  (freeze 3190b5597, record 3b30d4a9b).
- Stage 1 rulings: 17a498cd8, 150c29276, 2e1657a0d.
- Stage 2: 50ee0f937 (n = 30, cap 499.00), 1386e257b (rc 3 refusal is a failed brief), fcb838c67 (truncated answers).
- Pre-analysis rulings before any adherence value: 15883d90a, dd710290c.
- Report skeleton, no results: 22c03a4ec, c0727899d, 407ecb21c, 92b2a0b4e, b73c8de7f, 80cbdef5a.
- Linked supplement records (proposed as RP-193): 354312a48, 943095e2f, fe52db931, 791c068f9, 312d14308, 12cb97f8d.

Why not pass: the acceptance needs the provider experiment analysed. The report says "SKELETON, no results" and
stage 2 was still running at its last command-file commit.

Status files: RP-031, RP-028 and RP-034 have no `spec` folder, so there is no status.md to update.

Not edited, though tonight's commits touched their files: the argument features for C03, C05, C07-C09, C12, C17-C20
(REV-09 narrowings ce69d9197, C05/C20 narrowing 9a074da35, C17 years 1cb810f3d) and the register files. Those edits
are outside this audit's listed scope. They are done features and keep their status.

## 3. Checks

- `python -I -c "import json; json.load(open('docs/lab/paper/ledger.json', encoding='utf-8'))"`: parses. 181
  features (180 done, 1 in_progress), 210 history entries. CRLF line endings kept on every line.
- Ledger checker: none. `docs/lab/paper/tools` holds build_sources.py, citation_health.py, downloads.py,
  integrate.py, oa.py, reread_audit.py and test_integrate_redteam.py. None of them reads ledger.json, and no file
  under tests/, tools/, scripts/, cmake/ or .specify/ names `paper/ledger.json`. Nothing was run.

## 4. Proposed new features (not added; the lead allocates)

Numbering follows the ledger: the last id is RP-187. RP-158..RP-163 were never used and are not reused.

| Proposed id | Title | Tonight's commits | Suggested acceptance | State from the commits |
|---|---|---|---|---|
| RP-188 | REV-16 paper split: manuscript.md and technical-report.md, new text placed, fact-checked | a20ebd4bc, a60297e8e, febaab8dd, a82e5b4a3, 354e86c4b, b2b39e3dc, 441cc25de, 4c1e5b487, 741f97b05, e92fcb86d | All 3 major and 18 minor fact-check fixes applied, and a re-check finds 0 unsupported and 0 contradicted claims; 158 identifiers and the drift constraints hold; no RC1 outcome stated; RC1 slots empty until the runs end | In progress: split and placement done; fact-check fixes applied in 1bda1bbfc; re-check pending |
| RP-189 | Review and experiment records consolidated into reviews.md and experiments.md | 2ad7f4e00, e945fd0a0, 88ef63c85, d0266fbfe, 99621d858 | Every merged finding has a disposition (fixed with commit, deferred with id, rejected with reason); open items 21-22 closed or carried; 42/42 registration hashes match | In progress: 15 audit files merged; open items remain |
| RP-190 | 400 USD study design and protocol (option 3, red team, protocol draft, audit rules, corpus licences, brief kit, T1 grid, readiness) | 7feede747, aa06b19fc, f0037281d, 315f27e97, a75175bcc, 4af3bc467, cabef1cf8, 03e08ce71, f7dbb4411, d00a009aa, abff6b94a, 2c29589e5, ff1444ba3, 85b29e809, f02f927ef, 33805182e, f28633904, ebbacb814, b889f1ced | Protocol frozen in its own file (owner Q6) before any study call; all 16 red-team findings dispositioned; owner questions answered (corpus licences, open kit decisions); readiness tracker with no open prerequisite | In progress: drafts and O01 recorded; corpus licence question and amendment 003 wait on the owner |
| RP-191 | Sealed funding-trigger rule T1-T6 and its amendments | aa9786350, c6c5f71e1, 35c4038c3, cee7b2dd0, ebbacb814 | Rule and amendments 001/002 unchanged (blob hashes); amendment 003 approved or rejected by the owner before A5; the decision is computed only at the sealed decision moment from allowed inputs | Rule sealed; 001 owner-approved; 002 a research ruling; 003 a draft, not in force |
| RP-192 | RC1 per-entry disclosure register and fill sheets (REV-11) | 2eb716696, a5ea7a526, 8aee0a64e, d0ab9a35c, 455aed9b3, 80cbdef5a, e1dd752f3, 613836556 | All 42 entries filled after the runs end with every listed disclosure sentence; guards for E10, E15 and E59 applied; 0 outcome-presupposing sentences | Open: registers ready, outcomes blank by design |
| RP-193 | RC1 exploratory supplement ranked package R-1..R-6 | 354312a48, 943095e2f, fe52db931, 791c068f9, 312d14308, 12cb97f8d | Each block's checks (15-21 per block) recorded by research after the lead's lines; spend within the cap-stop rule; frozen protocol sha256 unchanged | Open: protocol frozen, no block run in a commit |
| RP-194 | X06 documentation cut (XR-04) | 9ed129208, ffb6df472, 77123960a, af657e285, 73b2cdc54, 6154a8f17, 523bef346 | Cut done after the RC1 runs and X06 as the owner decided ("Accept all recommended"): 34 documents under the 39 cap; no frozen record or registration path changed; every reader re-pointed | Decided, not executed |
| RP-195 | Findings backlog upkeep and relay (FB-070..078 and tonight's placements) | c26ed7ecb, 51932a979, a8e1f4222, 7d09de9ae, cb8aa9804, 88ef63c85 | Each FB entry has a placement or disposition with its source; the 6 entries that block the 400 USD study are placed before its pilot | In progress: FB-070..078 written and relay markers set; FB-076 placed as MG-1110 |

Other tonight's work with no feature, outside this audit's listed scope (no id proposed): R08 novelty work
(584b7a542, 5afa9a1eb, 974ff9f07), MG-1106 goldens and amendment (3c4062bd6, 2150399d7, 4e2b21aff), S-6 and S-9/S-11
items (a3e01b71a, 1daa3f7c2, 297361a3a), REV-12/13/15/17/18 audits, the literature sweep (9515a2225, c7f5935b6), the
songwriter guide (2eaf3e6a8, 344a6282a), the paper README and package manifest (7af25ed9d, 2fe6e2583, c758d0b28),
the X06 checklist (d4fd298fd, 901d86792) and the baseline-readiness note addenda.
