# B16: research ledger and Spec Kit, research's own design input

Draft by a research agent, 2026-12-10 (EST). Doc only. It changes no ledger, tool, test, spec or CLAUDE.md.
It is research's independent view for the review of steering question D (the ChatGPT §13.R3 prompt,
`docs/lab/research-review-audit/steer14/chatgpt-prompt-research-plan.md`, section D). ChatGPT answers the same question
separately; this file was written without reading that answer.

Checked on `research/paper` at df7eb9823. No path containing "holdout" was opened, listed or searched.

---

## 1. Facts this design rests on

### 1.1 The research ledger (`docs/lab/paper/ledger.json`)

- Schema `midigenesis.paper.ledger.v1`. Top keys: `schema`, `scope`, `baseline`, `current`, `next_action`,
  `features`, `baseline_note`, `history`.
- 181 features (RP-001..RP-157, RP-164..RP-187). 180 `done`, 1 open (RP-031). Status words are free text
  (`done`, `in_progress`, earlier `blocked`). There is no `pass` and no gate.
- Fields per feature: `id`, `title`, `acceptance`, `status`, `evidence` (free-text list) on all 181; `kind`,
  `priority` and `spec` on 144; `progress` on 123; `blockers` on 154. `kind` has 13 values (evidence, argument,
  redteam, engineering-support and others) and 37 features have none.
- 210 `history` events, written by hand. 220 commits touched the file.
- **No tool, test or script reads it.** A repository search for `paper/ledger` finds only docs, briefs and
  `specs/rp-*` text. No CTest checks its shape, its ids or its evidence paths.
- It drifted. The 2026-12-09 audit (`docs/lab/research-review-audit/ledger-audit-2026-12-09.md`) found no history
  entry after 2026-12-05 and no feature for REV-16, reviews.md, the 400 USD study, the doc cut or the findings
  backlog. It proposed RP-189..RP-195 and left the allocation to the lead.
- The A9 merge map (`docs/lab/research-review-audit/agents-1210/a9-paper-merge-map.md`, row `ledger.json`) deletes
  the file and replaces it with a closeout record in the paper README. It lists no reader.

### 1.2 The engineering ledger (`.autonomy/ledger.json`, `mg_ledger`)

- Schema `midigenesis.ledger` v1, 993 features (931 pass, 59 pending, 3 blocked). Fields per feature: `id`, `name`,
  `phase`, `predecessors`, `slug`, `spec_path`, `scope`, `acceptance`, `state`, `attempts`, `source_revision`,
  `started_utc`, `updated_utc`, `checks` (configure/build/test logs with sha256), `evidence` (a gate manifest),
  `blocker`, `divergence`, `notes`, `real_validation`, `next_action`. Round blocks `round2`..`round6_amendments` and
  `path_repins` sit at top level.
- `mg_ledger` commands: `validate`, `roundtrip`, `record ID MANIFEST`, `set ID STATE`, `wording`, `repath`,
  `registration-unchanged`, `lint`, `extend --round N`, plus `bind`, `evidence`, `owner-review`, `premerge`,
  `baseline`, `ci-evidence`, `generated-files`.
- The tool assumes MG ids. `tools/ledger/ledger.cpp` parses ids with the `MG-` prefix; `tools/ledger/validate.cpp`
  checks that planned ids are contiguous `MG-` numbers; `tools/ledger/premerge.cpp` finds a feature's folder with the
  pattern `specs/NNN-mg-NNN-`. A `pass` needs a gate manifest with build and test checks.
- Writes are serialized through one helper. After every write the lead regenerates
  `docs/lab/engineering/reports/feature-evidence.md` and `docs/lab/engineering/rounds/round2/owner-review.md`;
  CTest `governance.owner_review` fails when the second is stale.
- Round 8: until the X06 closeout, Round 8 allocations live on `round8/integ`; main's ledger gets no Round 8 change
  until the merge after the experiments (CLAUDE.md, freeze transition).

### 1.3 Research Spec Kit today

- 152 `specs/rp-*` folders. The sample `specs/rp-187-commit-repoint` has `spec.md` (201 lines, with Clarifications,
  user stories, FR/SC), `plan.md`, `research.md`, `data-model.md` (19 lines), `quickstart.md` (14 lines),
  `tasks.md`, `status.md` and two checklists (`requirements.md`, `review.md`, reviewer-owned, all ticked).
- Research already runs all eight skills (memory rule "Full Spec Kit workflow", MG and RP alike).
- CLAUDE.md lists "specs" among the things research never implements. The steer prompt reads this as "MG specs".
  This should be stated once in writing, because a strict reading forbids `specs/rp-*`.

### 1.4 Rules that bound any choice

- Docs cap 39 (owner counting rule, `doc-cut-decision-packet.md` §2): every tracked file under `docs/` counts;
  `specs/`, test fixtures and tool config do not. `.autonomy/` is outside `docs/`. Research's share is 19 files
  (A9 map). So `docs/lab/paper/ledger.json` would be a 20th file if it stays.
- OD-R8-5 (Round 8 master plan): full Spec Kit on feature branches; active specs count as docs; the ledger cites the
  exact reachable spec commit; active specs are removed before merge; no `specs/` on main after a safe migration.
- Steer 11.10 Q5: keep the eight skills and the canonical folders; the manual gets a read-only shadow projection; any
  change to Spec Kit output needs a pilot and its own owner amendment.
- Steer 11.10 Q6: historical spec folders retire only after X06 and an explicit amendment, in signed waves, readers
  first, bytes and commit preserved. Unresolved or live-pinned folders stay (for example `specs/rp-184-*/plan.md`
  pins the sha256 of `v2/decision-rules.md`).
- Registration files (`tools/ledger/repath.cpp`, 23 paths, and every `*frozen.json`) never change, not even a path.

---

## 2. Options

### Option A: keep the separate research ledger

Research keeps `docs/lab/paper/ledger.json` (RP ids, free statuses, hand-written history). Nothing in engineering
changes.

Pros
- No engineering work, no new tests, no Round 8 MG ids.
- No contention with engineering's serialized ledger writes. Research commits on `research/paper` and merges between
  gates, as now.
- No build gate for doc-only work. Research's `done` means "acceptance met and evidence named", which fits
  writing, review and literature tasks.
- Freeze and registration rules are untouched: the file is not a registration path and no frozen file names it.
- The 210 history events and 181 features stay one readable audit trail for the paper's process appendix.

Cons
- No validation. Nothing checks ids, statuses, evidence paths or spec links. The 2026-12-09 audit shows the result:
  four days of work were not recorded.
- `done` is self-declared. No log, no sha256, no reviewer. A referee cannot tell a checked `done` from a claimed one.
- The file is under `docs/`, so it counts toward the cap (research would have 20 files, not 19), or it is deleted
  under A9 and research loses its tracker for post-RC1 work (R19-xx, the 400 USD study).
- Cross-references to engineering are prose. An RP finding handed to engineering as MG-1110 is found only by reading.

### Option B: research features in `.autonomy/ledger.json` under an RP lane

RP (or new) research features become entries in the engineering ledger, written with `mg_ledger`.

Pros
- One tool, one validator, one evidence report, one owner-review page.
- Research `pass` gets the same rigour as MG: a recorded manifest, log sha256, `source_revision`.
- The file is outside `docs/`, so it costs nothing against the cap.
- Predecessors can name MG and RP ids in one graph (for example, an analysis waits on an evidence command).

Cons
- **Gates and CTest start to apply.** `mg_ledger record` needs a gate manifest. Research would either run a gate
  (forbidden: research runs no builds and only token-wrapped `governance|docs` ctest), or the tool needs a gate-free
  record path, which is a weaker rule inside the strict ledger.
- **`governance.owner_review` staleness.** Each research write changes `owner-review.md` and `feature-evidence.md`.
  Research would have to regenerate them (needs the built `mg_ledger`, which research does not run outside the token),
  or engineering's helper does it for every research event. Either way the two generated pages churn and gates fail on
  stale pages.
- **Merge conflicts.** Engineering writes the ledger through one helper on main, and Round 8 writes on `round8/integ`.
  Research works on `research/paper` and merges between gates. One JSON file with three writers conflicts often, and
  a bad merge of the ledger can fail `governance.ledger_validator` and block a batch gate.
- **Freeze and registration.** `governance.r6_spec_frozen_at_gate` would freeze RP spec folders at the "gate" of a
  doc-only feature, and the "never edit a gated spec" rule would apply to living documents such as the claim matrix
  notes. RC1 rules (no main ledger change for Round 8 until the merge) would also hold research items back.
- **Schema and tool work.** The MG-only id parser, the contiguity check, the `specs/NNN-mg-NNN-` pattern and the
  owner-review layout all change. That is several Round 8 MG features and many test updates (section 5), for no
  product gain.
- **Audit trail.** The 181 RP records and 210 history events must be migrated or left behind. Migration rewrites
  research history in an engineering file; leaving them splits the trail in two.
- **Role boundary.** Research must not write MG ids or engineering status. A shared file blurs who owns which line.

### Option C: hybrid, research ledger plus mirrored ids

Research keeps its own ledger file and id space, but:
1. the file moves out of `docs/` (proposed: `.autonomy/research-ledger.json`, a separate file, never the engineering
   ledger), so it does not count toward the cap;
2. the schema gets a version 2 with fixed status words, a required `spec_commit`, a required `closed_by` evidence
   block (commit, files, sha256 of each evidence file) and a `links` list (`{"mg": "MG-1110", "relation":
   "handed-off|depends-on|verifies"}`);
3. the engineering ledger mirrors only the link: an MG entry that came from research names its RP id in `notes`
   (already the practice in prose, now one fixed form `source: RP-NNN`);
4. later, once Round 8 has merged, engineering may add one read-only check (`mg_ledger research-validate` or a
   `mg_repo_check` check) that validates the research file's schema and links. Research still writes the file by hand
   or with its own short procedure, never with `mg_ledger set` or `record`.

Pros
- No build gates for research; `done` stays "acceptance met", but now with a commit and file sha256 a referee can check.
- No staleness of `owner-review.md` (the research file is not an input to it) and no writer contention with the
  serialized engineering ledger.
- Costs 0 against the docs cap.
- Freeze and registration rules are untouched; neither file is a registration path, and RP specs are not frozen by an
  MG gate.
- Hand-offs become checkable both ways (RP links name MG ids; MG notes name RP ids).
- Keeps the 181-feature history as is; v2 applies from the next new feature (R19-xx), with v1 records kept verbatim.

Cons
- Still two files and two id spaces; a reader must know both.
- Moving the file is a path change that touches about 40 docs and spec texts that cite `docs/lab/paper/ledger.json`
  (historical citations stay; only live readers move, none of them code).
- The read-only check is engineering work (one small MG id in Round 8 or later). Until then the v2 rules are kept by
  discipline and by the checklist, as today.
- `.autonomy/` is engineering's folder. Placing a research file there needs the owner's and engineering's OK. The
  fallback is to keep the file in `docs/lab/paper/` and accept 20 research files (cap total 35 or 36, still under 39).

---

## 3. Spec Kit for research

### 3.1 Which of the eight skills fit doc-only research

All eight fit, and CLAUDE.md and the 11.10 Q5 rule keep all eight. What differs is the weight of what each produces.

| Skill | Fit for doc-only research | What it should hold |
|---|---|---|
| specify | Yes | The question, the files read and written, FR/SC that a reader can check in files |
| clarify | Yes | Autonomous defaults recorded as reversible research-lead decisions |
| plan | Yes, light | Inputs with commit, method, frozen-file list, outcome-blind rule; data-model and quickstart only when the task produces structured data or a repeatable check, else a one-line "not needed" |
| checklist | Yes, the most useful step | The research checklist rules in 3.3, ticked before analyze |
| tasks | Yes | One task per output file or section, each with its own commit |
| analyze | Yes | Cross-check FR to task to evidence; catches FR/Clarification contradictions |
| implement | Yes | The writing, extraction or review itself |
| converge | Yes | Every FR has a named evidence file; anything missing becomes a task |

A "lighter profile" therefore means shorter content, not fewer skills or different outputs. Dropping a skill or
changing a template output is a Spec Kit output change under 11.10 Q5 and needs a pilot and an owner amendment. Research
should not take that route for doc work; the saving is small (the rp-187 extras were 33 lines).

### 3.2 What a research FR and SC look like

FR: a property of the research output, checkable by reading files. Not "write a good section".

- FR-001: Every RC1 number in `docs/lab/paper/manuscript.md` MUST carry the label "exploratory".
- FR-002: Each claim row MUST name its source (primary only), the claim and one limitation.
- FR-003: The analysis rules MUST be frozen (sha256 recorded in the spec) before any outcome file is opened
  (outcome-blind rule).
- FR-004: The files in the frozen list MUST stay byte-identical (sha256 before and after recorded in status).
- FR-005: The feature MUST NOT open, list or search any path containing "holdout".

SC: a count or a hash a reviewer can recompute.

- SC-001: `grep` finds 0 RC1 numbers without the label (command and count in `status.md`).
- SC-002: 0 claim rows without a limitation.
- SC-003: The frozen-file sha256 values before and after are equal.
- SC-004: Checklists have 0 unticked items at close.

### 3.3 Checklist rules for research

Keep the engineering rule (tick before analyze, 100% ticked, reviewer-owned meaning). Add these research items to
every research checklist:

1. The frozen and registration files the task could touch are listed, with sha256, and the plan says they stay.
2. Outcome-blind: rules fixed and hashed before outcomes are read, or "not applicable" with a reason.
3. Holdout: no holdout path is read, and every search under `out/` or the repo root prunes it first.
4. Sources are primary; each has source, claim and limitation; quotes stay under the copyright limit.
5. No fabricated listening or human evidence; one listener is reported as one listener.
6. No paid call, or the owner cap and key are named.
7. Exploratory or confirmatory status of every number is stated.
8. Evidence files for each FR are named, with the commit that will hold them.
9. Hand-offs to engineering name the proposed MG change and its acceptance test; research writes no MG id itself.

### 3.4 Folder count and the shadow-projection rule

- `specs/rp-*` do not count toward the 39 cap under the owner's counting rule. 152 folders cost 0 today.
- OD-R8-5 points the other way for active work: specs count while active on a branch and leave main before merge,
  with the ledger citing the spec commit. If research adopts that pattern, new R19-xx folders live on a research
  feature branch, the research ledger's `spec_commit` keeps them reachable, and they are removed before the merge.
  That matches option C's required `spec_commit` field.
- The 152 historical folders are not touched before X06. Under 11.10 Q6 they retire only after an explicit amendment,
  in signed waves, readers first. Live-pinned folders (rp-184 at least) stay.
- 11.10 Q5: the manual shows a read-only shadow projection of spec folders. Research specs can be projected the same
  way; this needs no change to the skills and no new research files.

---

## 4. Recommendation

**Option C**, staged, with the fallback location if the owner prefers not to place a research file in `.autonomy/`.

Reasons in short:
- Option A keeps the role boundary but has no checks and already drifted; it also collides with the A9 deletion.
- Option B gives rigour but imports gates, staleness, writer contention and freeze rules that do not fit doc work,
  and it needs the most engineering effort and test churn.
- Option C adds the two things A lacks (a checkable close record and explicit RP/MG links), keeps research off the
  engineering ledger's critical path, and costs 0 against the docs cap.

Spec Kit: keep all eight skills unchanged for research features; trim content, not steps; use the research checklist
items in 3.3. Do not pilot a lighter template unless the owner asks, because 11.10 Q5 makes that a separate amendment.

Rejected: B (cost and coupling), A unchanged (no checks, drift), and a research-only template change (needs a pilot
and amendment for a small saving).

---

## 5. Migration steps (for C)

Owner decisions first:
- D1. Approve option C.
- D2. Location: `.autonomy/research-ledger.json` (0 against the cap) or keep `docs/lab/paper/ledger.json` (+1).
- D3. Whether new research specs follow OD-R8-5 (branch-only, removed before merge).

Research work (doc only):
1. Write the v2 schema as a short section in the research README (fields, status words `planned`, `in_progress`,
   `done`, `blocked`, `dropped`; required `spec`, `spec_commit`, `closed_by`, `links`).
2. Allocate the open audit proposals (RP-189..RP-195) and the R19-xx tasks as v2 entries. v1 entries stay byte for byte as
   they are. The top-level schema note names the first v2 id, so entries below it are read as v1.
3. Add one history event that records the switch, with the commit.
4. After D2, move the file with `git mv` in one commit, add a pointer line in the paper README, and update only live
   readers (briefs and the research-lead runbook). Historical citations in `specs/rp-*` and archives stay as written.
5. Under A9, the paper README closeout record then cites the research ledger at its final commit.

Engineering work (proposed MG items, Round 8 or later; research proposes, does not implement):
- E1. One read-only check of the research ledger: valid JSON, v2 fields on new entries, unique ids, every `links.mg`
  exists in `.autonomy/ledger.json`, every `spec_commit` is reachable, every `closed_by` file exists at its commit with
  the recorded sha256. Acceptance: passes on the migrated file, fails on planted copies (bad id, missing link target,
  wrong sha256, unreachable commit).
- E2. A fixed `source: RP-NNN` note form for MG entries that come from research, checked by `mg_ledger lint`.
  Acceptance: lint reports a malformed source note on a planted entry.
- E3. If D2 picks `.autonomy/`: add the path to the evidence-folder backup rule only if it is gitignored (it should not
  be; it is tracked).

---

## 6. Governance tests that would need changes (names only)

Research does not edit these. Names are from `tests/governance/CMakeLists.txt` and `tests/ledger_cpp/CMakeLists.txt`.

For option B (most of the ledger suite):
`governance.ledger_validator`, `governance.r6_ledger_cpp_validate_diff`, `governance.r6_ledger_cpp_bind_diff`,
`governance.r6_ledger_cpp_bind_start_failure`, `governance.r6_ledger_cpp_set_diff`,
`governance.r6_ledger_cpp_record_diff`, `governance.r6_ledger_cpp_evidence_diff`, `governance.r6_ledger_cpp_lint_diff`,
`governance.r6_ledger_cpp_roundtrip`, `governance.r6_ledger_cpp_negative`, `governance.r6_ledger_lint`,
`governance.r6_ledger_repath`, `governance.ledger_wording`, `governance.ledger_extend_negative`,
`governance.ledger_extend_round5_negative`, `governance.ledger_extend_round6`, `governance.round6_amend_sequence`,
`governance.r6_mg_ledger_commands`, `governance.r6_merge_order`, `governance.r6_spec_frozen_at_gate`,
`governance.owner_review`, `governance.r6_generated_files_regenerated`, `governance.gate_evidence`.
Not checked one by one; each reads or writes the ledger and would see new id forms or entries.

For option C:
- New: one research-ledger check (E1), name to be chosen by engineering.
- Changed: `governance.r6_ledger_lint` (E2 source-note form), and possibly `governance.r6_mg_ledger_commands` if E1
  becomes an `mg_ledger` subcommand.
- Unchanged: `governance.owner_review`, `governance.r6_spec_frozen_at_gate`, the bind/set/record diff tests.

For option A: none.

---

## 7. Template: one research feature (R19-xx) end to end

Example id `R19-07` (number as in the §13.R3 task list; the ledger id is the next free RP id, for example RP-196,
with `"plan_id": "R19-07"`).

**Ledger entry at allocation (v2):**
```json
{
  "id": "RP-196",
  "plan_id": "R19-07",
  "title": "Label every RC1 number in the manuscript as exploratory",
  "kind": "writing",
  "priority": "P1",
  "status": "planned",
  "acceptance": "0 unlabeled RC1 numbers in manuscript.md; frozen files unchanged (sha256); checklists 0 unticked",
  "spec": "specs/rp-196-rc1-exploratory-labels",
  "spec_commit": null,
  "predecessors": ["RP-031"],
  "links": [],
  "closed_by": null
}
```

**Steps, one commit each on `research/paper` (or the research feature branch under D3):**
1. Allocate: add the entry; history event `allocated`.
2. `/speckit-specify`: question, inputs with commit, outputs (`docs/lab/paper/manuscript.md` section list), FR-001..005
   and SC-001..004 as in 3.2. Status `in_progress`.
3. `/speckit-clarify`: record defaults as reversible research-lead decisions.
4. `/speckit-plan`: method (search pattern for RC1 numbers, label wording), frozen-file list with sha256
   (`docs/lab/round6/experiments-r6.md`, `docs/lab/paper/v2/deviation-log.md`, `docs/lab/paper/v2/decision-rules.md`
   and any other file the edit could reach), outcome-blind note ("not applicable: wording only, no new outcome read").
5. `/speckit-checklist`: generate, then review every item against spec and plan, add the nine research items (3.3),
   fix the spec for any gap, tick 100%.
6. `/speckit-tasks`: one task per manuscript section; T-last records SC counts and hashes in `status.md`.
7. `/speckit-analyze`: resolve every finding in the spec or plan before implement.
8. `/speckit-implement`: edit the manuscript, one commit per task.
9. `/speckit-converge`: every FR has evidence; any gap becomes a task and is done.
10. If a finding needs product work: write the hand-off (finding, file:line, proposed MG change, acceptance test) to
    engineering; add `{"mg": "MG-NNNN", "relation": "handed-off"}` once engineering allocates the id.
11. If doc-governed files were touched: run `ctest --preset windows-msvc-release -R "^(governance|docs)\." -j 8` only
    through the build token at below-normal priority (`-DMODE=try`; rc=2 on every try means not run, not pass).
12. Close: `status` `done`; `spec_commit` = the commit holding the final spec folder; `closed_by` =
    `{"commit": "<sha>", "files": [{"path": "docs/lab/paper/manuscript.md", "sha256": "<hex>"}], "checks":
    ["SC-001 grep count 0", "SC-003 frozen sha256 equal"]}`; history event `done` with the commit.
13. Under D3 (OD-R8-5 style): remove the spec folder before merging to main; the ledger's `spec_commit` keeps it
    reachable.

---

## 8. Open questions for the owner

1. D1: option C, A or B? (Recommended: C.)
2. D2: research ledger in `.autonomy/research-ledger.json` (0 docs) or `docs/lab/paper/ledger.json` (+1 doc)?
   (Recommended: `.autonomy/`, if engineering agrees to host the file.)
3. D3: do new research specs follow OD-R8-5 (branch-only, removed before merge)? (Recommended: yes, from the first
   R19 feature, once Round 8 has merged into main; historical `specs/rp-*` wait for the 11.10 Q6 waves.)
4. Wording: confirm that "specs" in CLAUDE.md's research section means MG specs, so `specs/rp-*` stay allowed.
