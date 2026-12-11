# MidiGenesis steering

**Status:** the one current steering document. It was rewritten as one cohesive, living document on the owner's direction of 2026-12-10 14:45 EST: "if this is the last round of steering, then rewrite the steering.md as one cohesive document, and implement all the deicions ... we need to move away from using the term rounds and move into using a traditional ever changin backlog of features". It records the agreed direction, the decisions and the order of work. It is not a freeze record, protocol, spec or ledger.

**History:** nothing is lost. The previous texts stay in git:

| Commit (round8/integ) | Holds |
|---|---|
| **3294afcef** | Sections 1-12 of the earlier document: the D08/D06 tables, the freeze review FZ-01..15, the PM one-shot (§10), the documentation-system analysis (§11, the owner's answers §11.10), steering exchange 2 (§12, owner answers §12.4, PM assessment §12.6) |
| **93335f23b** | The last full text, including the complete Claude ↔ ChatGPT exchange §13.R1..13.R12, the closure register CR-01..32 (§13.R12 §12) and the owner-confirmation packet §13.9 |

Older references ("steer.md §10", "11.10 Q2", "FZ-01..03", "13.R10 §1.3", "CR-14", "13.9 item 6") resolve against those commits.

**Authority, highest first:**
1. the owner's own words and authorised amendments;
2. the constitution and CLAUDE.md;
3. the ledger (the only status record) and the living backlog;
4. frozen experiment contracts and research rules in their own domain;
5. this document.

Peer messages are never owner approval. Spending, registration, publication, allocation, CLAUDE.md and config changes need the owner's own words (CLAUDE.md changes in the lead session). Nothing in this document authorises any of them by itself.

## 1. Roles

- **Owner:** decides spending, registration, publication, allocation and governing-rule amendments.
- **PM session:** coordinates steering and the evidence period.
  - Sends scoped briefs: owner, input SHA, scope, prohibitions, evidence, acceptance.
  - Relays owner decisions verbatim with EST times.
  - Keeps the tracker and a 30-minute heartbeat.
  - Does no engineering, and edits no engineering or research paths except this file.
- **Engineering lead:**
  - implementation, specs, the ledger (the only writer), slots, tokens, gates and merges;
  - the paid-lane operation (wrappers, key ring, fences);
  - the coverage index;
  - certificate A.
- **Research lead:**
  - protocols, rulings, deviation wording, evidence verdicts, certificate B;
  - doc-only, and never implements product changes.
- **ST and RT** (independent statistical and red-team reviewers): non-writer PASS on every closure that needs independent proof.

## 2. Where things stand (2026-12-10 ~15:00 EST)

- **RC1 is exploratory** (owner 2026-12-09 12:05 EST).
  - The MG-769 freeze is 3190b5597 (record 3b30d4a9b), and the frozen bin-root is re-hashed before every line.
  - Gates, builds and agents never touch the bin-root, the freeze worktree, the reserve binaries or the MidiGenesis-out run folders.
- **Paid window:** until **Sat Dec 12 23:59 EST**, when the keys expire. The owner's aim is to use all available funds, within the approved caps only. Lanes:

  | Lane | Key / build | Cap and size | Kind | State |
  |---|---|---|---|---|
  | Frozen ring: T1b lines, RR rounds, then P3 (RR-6+, seeds 33-36) | key 3, then key 5 after its release | T1b 120; RR supplement ≤150; P3 60 | Exploratory, never pooled | T1b line 2 complete (30 cells, 12.19 USD); RR-1a/1b ended clean |
  | O, then P5, then P2 (O extension, ~50 new-brief pairs) | key 5, optimised build v2 65bcd68d7 | O 305 (incl. P5's +5); P5 5 (cost/API only); P2 60 | O and P2 exploratory; P5 cost and process only | O running; P5 and P2 protocols pending |
  | P1 MIDI production | key 4, v2 + p1-stream patch 0a05f7f21 | 195 (owner console reading "0 of 200", 14:35) | **Product output, never evidence** | Running since 14:41:58; about 1.46 USD per song, so about 130-135 songs, not ~280 |

- **Lane rules:**
  - Each lane uses only its own keys. Key 3 never rolls onto key 4.
  - Key 5 is released to the frozen ring only after O, P5 **and** P2 have ended and been reconciled, with research's four facts (§84).
  - A spend refusal on a lane's last key stops that lane, and its remaining items are recorded "not run (funds)".
  - A 429 is operational: never a spend refusal and never a key switch.
  - P4 is not approved. Leftover money stays unspent without the owner's words.
- **Quiet window:** one window (E06/E29/E41/E46/E49) after the paid lane, with nothing else on the machine. Every driver must check the PAUSE marker at its boundaries (today only P1's does), and every lane must log "paused" before the window starts.
- **Holdout:** E43/E63 stay not_run, holdout_sealed. The holdout and its backup are never opened, listed, hashed or searched.
- **MidiGenesis-out** (private results repo), owner 14:53 EST:
  - licence CC BY 4.0 for data, MIDI and docs, and MIT for code, applying only to the extent copyright exists in AI output;
  - no history rewrite;
  - README with a folder map, evidence labels, and holdout and backup rules, without "rounds" wording.
  - Its 15-minute backup fails closed on any holdout path. It was restarted at 14:52 after a transient stop.

## 3. Standing rules

- **Never pool** frozen-build songs, optimised-build songs, P-line outputs and RC1 records. P-line cost and process fields may be used only as a labelled scale reference from a pre-fixed field list, never to tune a design.
- **No-send probes:** never use `real_validation fullsong --dry-run`; use wrapper dry runs only.
- **Platforms:** Windows x64 MSVC is the only platform for runs of record. Linux and macOS are development platforms, and all three CIs stay green on main. mg_core stays Qt-free and network-free.
- **Product limits:**
  - offline by default, with consented providers and no silent fallback;
  - no human-participant study; owner-only listening within its limit;
  - no copied songs, no artist imitation, no neural music training.
  - **No manual DAW steps:** REAPER work is automated only.
- **Repository hygiene:**
  - no force pushes, no rebase in the shared checkout, no `git clean -x`;
  - never delete `.autonomy/evidence` (backed up at each heartbeat) or key files;
  - never rewrite frozen records;
  - nothing reaches main without a passing gate, and a failed required gate blocks its whole batch.
- **Token pacing:** the total already used comes first. The only exception for extra agents is a steering exchange.

## 4. From rounds to a living backlog (owner 2026-12-10 14:45 EST)

There are no more rounds. Work is one living backlog of features.
- **Status:** `.autonomy/ledger.json` is the only status record.
- **View:** `docs/lab/engineering/backlog.md` is its generated view, with an "unallocated" section for proposals that have no id yet.
- **Allocation:** new work gets the next MG id only through the ledger procedure, in the owner's allocation window.
- **Branches:** named `feat/mg-NNNN-<slug>`.
- **No silent reopening:** a converged feature is never reopened; later work gets a new id or `amendments/NNN.md`.
- **History:** the ledger's round2..round8 blocks, the round plans under docs/lab/engineering/rounds/, frozen and dated records, and the registration paths of tools/ledger/repath.cpp keep their names.

**Engineering execution** (lead; about 8-10 h after the first batch gate, split in three):
1. a generated backlog view (`mg_ledger backlog --write`, with a governance check that fails when it is stale);
2. `mg_ledger allocate`, plus id binding from the backlog (bind.cpp today globs round plans);
3. the CLAUDE.md "Authoritative scope" wording and the governance re-pin (tests/governance/r8/authority.json:19). **The CLAUDE.md wording needs the owner's words in the lead session.**

Research moves its six living docs and its CLAUDE.md section to backlog terms in terminology-only commits; no folder renames.

**Consolidation into main** (owner 2026-12-10 13:20 and 14:45 EST): the round8/* branches merge into main through batch gates beside the paid runs, which keep priority. Gates pause in quiet windows.

| Gate | ETA (EST, estimate) | Contents |
|---|---|---|
| First | about 23:00 tonight | After the waiver chore and anchor fix (§6) |
| Second | Fri Dec 11 morning | Merge-only |
| Third | Fri Dec 11 afternoon | Merge-only |

- After each gate, a branch is deleted only after `git merge-base --is-ancestor <branch> main`, with `git branch -d`; the remote is deleted only after that check.
- A branch whose work has not merged is renamed `feat/mg-NNNN-<slug>`.
- The lane-binary sources (k4/p1-stream, run/*, chore/reserve-*) stay until their lanes end.

## 5. Owner decisions confirmed 2026-12-10 14:58 EST (13.9: "all recommended")

1. **Study floor: n_G ≥ 100 pairs, 120 preferred,** dated now, before any pricing.
   - 100 pairs needs U ≤ 1,500,000 micro-USD; 120 needs ≤ 1,250,000.
   - No waiver after pricing. If no GEN path fits, the study is a no-go: a new prospective design or the money is retained.
2. **Documentation:**
   - one manual (Sphinx, MyST, Sphinx-Needs in a separately locked docs environment, never a CMake target or gate step);
   - fewer than 40 maintained documents in total (research 19), the nine-file manual, honest categories, protected readers kept;
   - a zero-deletion pilot first. Spec Kit and `specs/` stay unchanged; the manual holds a read-only projection. Wave 0 is activated separately.
3. **Ledgers:** separate MG and RP ledgers, with a shared read-only native validator after the consolidation merge and a reader audit. The eight Spec Kit skills are unchanged; no compact pilot.
4. **MG-1135:** bounded offline parity of the selected handlers once GEN is fixed, needed only for "MCP" wording. Reserved until allocated.
5. **RC1:** finish the internal first draft and review now. Registration, the dated 400 USD cap, keys and publication each need separate later authority, after F0, MG-1096 and design review.
6. **First gate record set:**
   - record **29 features plus MG-1017**:
     - MG-1000..1009 and 1011;
     - MG-1013..1021, with 1017 recorded with the claim "citations.py retained; deletion is a post-X06 step under MG-1084";
     - MG-1023..1025, 1036..1038, 1051, 1052, 1102, 1110.
   - Amendment-window changes:
     - **MG-1010** narrows to AC04: AC05 becomes a DAW residual after MG-1090; AC06 becomes a post-X06 research receipt;
     - **MG-1012's** master-plan acceptance is written, with its receipt the first post-X06 two-build compare;
     - **MG-1053** narrows to AC01-04 and AC06: AC05's live run moves under MG-1099; the spec's wrong successor reference is fixed through `amendments/NNN.md`.
   - MG-1086, 1087 and 1108 stay held until X06; their code may merge.
7. **Key switching per lane:** the generic "2→3→4→5" rule gives way to the lane map in §2. The CLAUDE.md text is changed in the lead session with the owner's words.
8. **Allocation plan,** in the next allocation window:
   - allocate the GEN adapter, FS-D, NE5' and NE6', and the missing residuals of §7;
   - fold MG-1079b into MG-1079;
   - defer the rest with named triggers;
   - apply the agreed acceptance criteria to unpassed specs.

## 6. Engineering programme

**Contracts** (specified; allocated in the window, decision 8):

| Contract | Agreed shape |
|---|---|
| GEN adapter | Slices G1 census with projected-schema and handler digests; G2 serialized caps 16/20/24/16 and result/turn bounds; G3 read-only context consumer; G4 ReadOnly and transitive-metric refusal; G5 replay with no cross-cell cache; G6 complete mock F16 (15/16 windows is not complete); G7 receipts into the MG-1134 log |
| FS-D | One identical validation call inside the existing fullsong window loop, after every draft, in both arms. Not a GEN tool or a second route |
| NE5' | An independent endpoint that never links mg_core product code. Independent SMF multiset, five-origin lineage, wire receipts, instrument-error classes, frozen version |
| NE6' | The pair driver, after MG-1079 FR-002: sealed order, fresh workspace, block reservation through the 1079 API, own PID with kill and restart keeping the hold, operator log without Q values |

**Acceptance criteria added to unpassed features:**
- **MG-1079:** one durable journal (§9).
- **MG-1127:**
  - a conservative bound on the exact serialized request bytes;
  - all priced classes and the whole-song total;
  - refusal when no bound can be computed;
  - a global strict-argument allowlist.
- **MG-1134:** window-outcome records; a tool-result log with digests and safe retention; a five-origin lineage sidecar.
- **MG-1133:** identical canonical facts and F16 requirements in both arms; a read-only snapshot; hidden-state, stale and literal-leak negatives.
- **MG-1096:** predecessors 1056, 1066, 1073, 1060, 1041, 1077, 1092, 1045.

**Effective order** (graph plus start labels; no divergence notes):
- **Soft edge:** the MG-1043→MG-1078 soft edge is suppressed (tools/ledger/commands.cpp:1423-1429). 1043 records as the mock registry only; live authorisation waits for 1078 (X06).
- **MG-1096:** 58 effective pending ancestors (with 1047, 1078 and the 1088-1091 chain), so it sits behind X06 and Windows host work, and before any prospective study pilot (not before P5).
- **Order:**
  1. first gate;
  2. PRE closers in dependency order: 1028→1029→1030; 1042→1043 (mock); 1039→1040→1041; 1044→1045→1047→1048; 1054→1055/1056/1057; 1059→1060→1061→1062/1063; 1068, 1072, 1074-1076;
  3. WIN ids (1022, 1027, 1058, 1090, 1091, 1095) after the paid window;
  4. the X06 chain: 1078→1079→1101→1127→1133/1134; 1081→1082→1083-1085; 1086, 1087, 1108, 1109;
  5. 1077 after 1091, then 1073, then 1096;
  6. T6 ids (1129, 1136-1142).
- **Proposed:** mg_order reads start labels through the backlog view, so a graph-closed id with a blocked label is never offered as recordable.

**Second and third gates are merge-only for now.** Their records wait on the causes below (V at the branch tips):

| Cause | Items |
|---|---|
| Unfinished | 1022 T014; 1027 T009 and T011-T013; 1109; 1046 T021; 1056 T015; 1059 T031; MG-1083 slices (X06) |
| Stale ticks, code present | 1027 T010; 1076, 1077 (5 local commits to push); 1129 (records only after T6) |
| Deferred by design | 1026 T016, after 1004/1021 record |
| Done elsewhere | MG-1079's five boxes, done under 1079b |
| Path drift | 1140's spec folder vs the ledger path; 1079b's folder prefix 1111 collides with MG-1111 (never rename after a gate) |
| Conflicts | the famd branch on three governance TSVs |

**Gate integrity:**
- **The one-gate EBR-007 waiver** needs a mechanism that does not exist yet. It is one chore:
  - one exact test name, no regex, valid only with a waiver file committed at the gated sha (the owner's words, time, gate feature, commit, test);
  - an inventory check before the run (the name matches exactly once) and after it (executed = inventory − 1; zero tests refused);
  - waiver and inventory fields in the manifest and state; resume refuses any changed selection;
  - `mg_ledger` refuses any waived or skipped test as evidence, and refuses a reused waiver file;
  - about 13 negative fixtures.
- Later gates run EBR-007 until a fresh post-X06 record exists.
- **The anchor fix:** evidence dispositions cite a quoted anchor instead of a CLAUDE.md line number.
- **MG-1142, real skips:** the check driver turns rc 77 into the marker `MG_REPO_CHECK NOT RUN`, and CTest's `SKIP_REGULAR_EXPRESSION` makes it Skipped, never Passed (CMake 3.25 cannot pass rc 77 through FATAL_ERROR). Until 1142 passes, the baseline makes no host claims, and earlier unrun tests are not grandfathered.

## 7. Scope reconciliation

- **Entries:** the consolidated backlog has 281 primary entries (64 + 10 + 26 + 40 + 7 + 102 + 32) and 50 red-team lines (48 scored plus 2 notes).
- **The coverage index:** one living index, `docs/lab/engineering/backlog/coverage-index.tsv`, written only by the lead.
  - **Columns:** source id, requirement, split/alias, canonical id or contract, disposition, acceptance, role, evidence status, predecessors, start label, owner approval.
  - **Check:** a governance check matches its counts. It does not exist yet.
- **Residuals that need a feature** (allocation window):

  | Residual | Home |
  |---|---|
  | Undoable section operations | after MG-1066 |
  | REAPER take-lane alignment | DAW stage after the sandbox and MG-1090 |
  | REAPER stems and mix reconstruction | DAW stage after the sandbox and MG-1090 |
  | Provider capability fingerprints | after MG-1031 |
  | Untrusted musical-text and tool-output boundary | typed data, no side effects |
  | Reproduction labels | beside R19-11 |
  | Album stage contract | after MG-1111 |
  | DAW sandbox and writer receipt | before any host claim |

- **Partly covered, closed by acceptance criteria:**

  | Residual | Feature |
  |---|---|
  | Incremental note diff | MG-1095 |
  | Per-test resource locks | MG-1034, after the 1009 census |
  | Strict arguments | MG-1127 |
  | Export loss and checkpoints | MG-1041 |
  | Playability | MG-1055 |
  | Context | MG-1061 |

- **Deferred with triggers:**
  - routing and audition, the conflict matrix, cache and batch accounting;
  - native repair (after the study);
  - FluidSynth packaging (rights only, after X06);
  - E44 profiling and the 11 corpus reruns (offline diagnostic; no effect on frozen records);
  - the shared validator (decision 3).

## 8. Research programme

- **B1, study method: open.** It closes only with all of:
  1. the lead's both-arm F0b-4 synthetic receipt at the same ceiling (G1: at most 4 of 40 paths stop on the ceiling **in each arm**, denominator and domain fixed before pricing, RT-reviewed);
  2. ST's independent re-run of d* (research's new code shows d* − d bounded by the larger arm's cap-stop share, at most 0.046 where G1 holds);
  3. the same-ceiling mock;
  4. the decision-table hash;
  5. the owner's floor record (decision 1).
- **Pilot rules:**
  - G2: no-go at ≥2 of 8 ceiling stops in either arm or any instrument failure; a pooled band of 2..14 of 16;
  - a no-go ends the design, and there is no automatic second pilot;
  - one identical 16-cell block at the main C, U and N, with 16U ≤ 40,000,000.
- **G3:**
  - estimand: the at-cap assigned workflow;
  - above 20% cap-stops in either arm, or a gap over 10 points: a caveat and no categorical claim;
  - a saturation flag below 0.10 or above 0.90.
- **Red-team lines:** all 50 stay open until the v6 text and a non-writer PASS with citations, including the 16 inherited b82/b89 rows.
  - Q9 needs independent reference provenance and a bounded domain, with a uniform descriptive fallback fixed before freeze.
  - Q10 needs the lineage sidecar and the independent multiset.
  - Q11 is uniform or fixed prospectively.
  - The 12 F0 subchecks stand at 9 FAIL and 3 BLOCKED/UNKNOWN.
- **Statistics:** method-8 bytes and results stay frozen, and RC1 text says method 8. Method 10 is independent and checked against Newcombe Table III (MG-1129, after T6).
- **RC1 internal closeout** is separate from any prospective study, registration, publication or new spending. Receipts 1-4, M-28/M-29, the 20 placeholders and REV-17 wait for T6. E44-r2 is class D final in its own row, with no rerun.
- **Research order after T6 ($0):**
  1. T1/T2 reports;
  2. metric-falsification residue;
  3. local-Qwen critique calibration;
  4. metamorphic residue;
  5. seed sensitivity;
  6. declared vs realised structure;
  7. context-aware regeneration;
  8. N1, N3, N5;
  9. REAPER comparisons;
  10. local Qwen and formats;
  11. album continuity;
  12. symbolic checks.

## 9. Money safety (B2: open)

**Quantities:**

| Symbol | Meaning |
|---|---|
| S | Settled uncached-equivalent charge (not billed) |
| H | Unresolved worst case |
| R | Unspent reservation |
| Billed | Kept separately |
| κ | Proven ratio for every price class |
| ρ | Cumulative rounding and fee allowance |
| C | Allowance |
| U | Funded capacity, U = ⌈κC⌉ + ρ |

The invariant, per pot: κ(S + H) + R ≤ Cap, and the sum over pots ≤ 400,000,000 micro-USD.

**The journal** (MG-1079 FR-002 and PB-36):

| Area | Rule |
|---|---|
| Arithmetic | Integer micro-USD; rational prices; checked arithmetic, rounding up |
| Containment | At the block |
| Lock | One writer per canonical journal path (a lock held across check, append and flush) |
| Durability | The reservation is flushed before dispatch. Any failed open, short write, flush failure or full disk halts the lane, fixing today's silent drop at tests/tools/real_validation.cpp:254 |
| Crash recovery | At four points; an uncertain request is held and never resent or released |
| Settlement | Exactly once; unknown usage held at its worst case |
| Corruption | A partial line is quarantined until a person reconciles |
| Prices | A dated price-table hash per reservation; a change stops before send |
| 429 | Never a spend refusal |
| Contingency | Inside the 400 |
| Provider limits | Defence in depth only |

- At N = 4 a song can make up to 192 dispatches (144 at N = 3), so ρ, W, U, n_G and the fixture domain are recomputed.
- **B2 closes only with** the lead's exact-binary Windows fixtures with zero sends (competing processes, cap boundaries, crashes, partial writes, disk full, corrupt journal, killed child, price change, overflow, refusal vs 429) and an independent ST/RT proof.
- **Until then** NE6', F0b-3, F0 exit, registration and any prospective pilot stay blocked.

## 10. Open items (from closure register CR-01..32, at 93335f23b)

| Area | Open now | Who |
|---|---|---|
| First gate | Waiver chore and fixtures; anchor fix; record set 29 + 1017; amendment-window ACs for 1010/1012/1053 | lead |
| Second and third gates | The unfinished and stale items in §6; famd conflicts; pushes | lead |
| Order and drift | Start labels in mg_order; 1140 path; 1079b fold; 1053 successor | lead |
| Gate integrity | MG-1142 skip semantics (after T6); EBR after X06 | lead |
| Scope | Coverage index; residual allocation (decision 8) | lead, research, owner window |
| Research | B1 evidence; 50 red-team PASSes; Q9-Q11; 12 F0 receipts; RC1 receipts after T6 | research, ST, RT, lead |
| Money | B2 journal and proofs; lane accounting fixes | lead, ST, RT |
| Lanes | PAUSE marker in every driver; P5 + MG-1101 probe protocol (its funding stated); P2 protocol; key-5 release facts | lead, research |
| Backlog move | Backlog view, `allocate`, CLAUDE.md wording (owner's words); merge and retire branches; research terminology commits | lead, research |
| Owner, later | Registration, the dated 400 cap, keys, publication; REAPER install and any licence purchase; the Lua wording; Wave 0; the archive tag and spec-folder retirement after X06 | owner |

**Status categories:** steering and planning are closed by this document. Engineering implementation, independent verification, recording eligibility, research readiness, operational readiness and publication readiness each close only on their own evidence, never on this text.

## 11. Idea inventory and discovery dialogue (owner 2026-12-11 ~11:30 EST)

**Owner's direction**, PM session 2026-12-11, in brief:
- Review every planning document from round 1 to round 8 in full, before any of them is deleted, so that no good idea is lost in the cleanup.
- Inventory every idea that was never implemented and never reached the ledger.
- Hold a 10-round steering dialogue between Claude and ChatGPT to flesh those ideas out, then a decision discussion with the owner, then turn every accepted item into Spec Kit features on the backlog.
- After that, a further 15-round dialogue is planned.
- This document stays the living roadmap for engineering and research. It is rewritten into one cohesive text after each dialogue series, keeping everything in it plus the new discoveries.

### 11.1 Scope

Every file in each of these folders is read in full:

| Folder | Files | Size | Inventory owner |
|---|---|---|---|
| `docs/lab/engineering/rounds/` | 690 | 13.6 MB | lead (engineering-owned) |
| `docs/lab/round6/` | 56 | 3.6 MB | research |
| `docs/lab/round7/` | 10 | 85 KB | research |
| `docs/lab/round8/` | 2 | 9 KB | research |

The work runs in this order:
1. **Round 8 planning first:** `docs/lab/engineering/rounds/round8/` and `docs/lab/round8/`.
2. **Then round 7, round 6, and rounds 3-5.**
3. **Then everything else** in those folders.

Every round-number reference counts too. Grepped across the whole repo, the inventory includes ideas already named for the cleanup:
- refactoring and simplification;
- removing the r6/r7 test directions;
- renaming "rounds" out of code, source, file names and tests;
- the plain-English readability bar (CLAUDE.md 2026-12-10).

**Owner amendment, 2026-12-11 ~12:20 EST (PM session):** the scope is the **whole `docs/` folder**, not only the four round folders, and **ChatGPT reads the documents itself**. Owner's words: "is this dialoague focusing on a finding all missin items from all rounds and all docs in the doc folder? not just the ones already scanned? i want chatgpt to scan and read these documents too".

**Full scope at main `5e0a91746`:** 3,594 files, 72.9 MB. The four round folders above come first, already in progress. The rest is inventoried by the same method, in this order:

| Order | Folder | Files | Size |
|---|---|---|---|
| 1 | `docs/lab/engineering/` outside `rounds/` (plans, backlog, steer history, research register, reports, release, security) | about 1,215 | about 6.5 MB |
| 2 | `docs/lab/research-review-audit/` | 670 | 13.0 MB |
| 3 | `docs/lab/paper/` | 573 | 29.0 MB |
| 4 | `docs/lab/eng-support/`, `reference/` and `process/` | 122 | 4.0 MB |
| 5 | the smaller `docs/lab/` folders (cycles, design, agents, songs, songs2, ep-pilot, mg621-sentence, history-words, prompt-kit, params, p1, owner, cookbook, catalog) | about 160 | – |
| 6 | the public docs: `docs/architecture`, `guides`, `cli`, `mcp`, `mgl`, `metrics`, `catalog`, `samples`, `licenses` | – | – |

- **Not idea sources:** images, PDFs and other binaries get a coverage row (path, bytes, sha256) with ideas only from captions or nearby text. Generated files are marked as generated and traced to their generator. `docs/lab/idea-inventory/` is output, not input.
- **Holdout:** still pruned before any traversal.

**Two independent readers.** The agents' inventory is one reader. ChatGPT is a second, independent reader with direct access to the repository:
1. Each round, ChatGPT reads the source files of that round's folders itself, **before** consulting the agents' rows.
2. It writes down every idea it finds, then compares its list with the inventory.
3. It reports the ideas the agents missed, each with path:line.

- **Where full reading isn't possible:** if the volume is beyond a round, ChatGPT reads in full the planning-heavy files (plans, backlogs, review and audit reports, steering material), reads the rest by a stated, reproducible sample, and lists exactly what it did not read.
- **No inflated coverage:** unread files are never counted as reviewed.
- **Carry-over:** coverage that doesn't fit in the 10 rounds carries into the planned 15-round second dialogue.
- **Gate on deletion:** nothing is deleted until both readers have covered it and the owner decides.

### 11.2 Inventory method (agents; extra agents allowed, as for any steering round)

**Coverage manifest:** one row per file, giving path, bytes, sha256 at the read commit, read in full (yes/no) and the number of ideas found. Every file in scope appears, so a missing row is a defect.

**Idea rows:** one row per distinct idea:
- id (`IDEA-NNNN`);
- source `path:line`;
- a one-line plain-English summary;
- kind: feature, refactor, simplification, test, tooling, research, documentation or process;
- status (see the table below);
- evidence for that status: an MG/RP id, a file:line in code, or a commit.

| Status | Meaning |
|---|---|
| implemented | in code or tests, with file:line |
| ledgered | has an MG or RP id (open, parked or passed) |
| partly done | some of it exists; the gap is stated |
| missing | no code and no id |
| rejected or superseded | with the decision that did it |

Everything is checked against both ledgers (`.autonomy/ledger.json`, `docs/lab/paper/ledger.json`), `docs/lab/engineering/backlog.md`, the Round 8 allocation (MG-1143..1204, RP-188..238) and the code. Duplicates across rounds are merged into one row that lists every source.

**Output:**
- engineering: `docs/lab/engineering/idea-inventory/`;
- research: `docs/lab/idea-inventory/`;
- each side writes `coverage.tsv`, `ideas.tsv` and `missing.md`, the missing and partly-done items grouped by theme with a short rationale each.

**Rules:**
- No deletion, move or rewrite of any reviewed file.
- Frozen records, the registration paths (tools/ledger/repath.cpp) and the holdout stay untouched, and searches prune `out/r6-holdout`.
- No new MG or RP ids during the inventory; allocation comes only after the decision discussion (§11.4).

### 11.3 Discovery dialogue, 10 rounds (PM drives; ChatGPT ↔ Claude)

**The dialogue is written in this document, and each model commits its own turns** (owner 2026-12-11 ~11:45 and ~11:55 EST). Claude (the PM session) and ChatGPT both read and commit to this file on `main`, one after the other.

**Protocol:**
1. **Turns alternate:** Claude, then ChatGPT, round by round. Each turn is appended at the end of §11.6 under the heading `#### 11.6.R<N> Claude` or `#### 11.6.R<N> ChatGPT`, with the date and time (EST).
2. **Read before you write:**
   - Before writing, fetch the latest `main` and read the other side's newest turn in full.
   - A turn answers every question put to it, then gives its own analysis and its questions for the other side.
3. **One turn, one commit:**
   - **What a commit touches:** this file only, and only by appending the new turn and updating the status row in §11.5.
   - **Its message:** `steer.md §11.6.R<N> <Claude|ChatGPT>: <short summary>`.
   - **Never:** edit, reword or delete an earlier turn, or any other section. Never force-push or rebase `main`. If `main` moved while you were writing, fetch, re-apply the append and commit again.
4. **The owner relays the handoff:**
   - After committing, each side gives the owner a short prompt for the other side: the commit sha, the turn's heading and what to do next.
   - The owner pastes it into the other session.
5. **What the PM adds to Claude's turns:**
   - Claude's turns carry the inventory batches (§11.2) and engineering's and research's answers, collected by the PM.
   - ChatGPT may ask for any file or figure; the PM answers in the next Claude turn with path:line evidence.
6. **No decisions inside the dialogue:**
   - The dialogue never allocates ids, changes code, specs, ledgers or CLAUDE.md, or deletes anything. Proposals stay proposals until the owner's decision discussion (§11.4).
   - Peer turns are never owner approval.
7. **After round 10:**
   - The PM rewrites this document into one cohesive text, weaving every point from §11.6 into the right section and losing nothing. The full dialogue stays in git history at the last pre-rewrite commit, which the rewrite names.
   - The 15-round series then continues the same way.

### 11.4 After the 10 rounds

1. **Decision discussion with the owner:** accept, park or reject each candidate.
2. **Spec Kit features:** every accepted item becomes a Spec Kit feature through the normal procedure, with all eight skills and ids from the allocation window, on the engineering or research ledger. The steering result itself is written up as one Spec Kit feature, "missing items from the round 1-8 review", which lists them.
3. **Rewrite:** this document is rewritten as one cohesive text: everything in it now, plus the discoveries and decisions.
4. **Second dialogue:** a further 15-round dialogue follows (planned), with another rewrite after it.
5. **Deletion:** the reviewed round documents are deleted only after both dialogues, after every idea has a disposition on a ledger or backlog, and only on a separate, explicit owner decision. Until then nothing in §11.1 is deleted.

### 11.5 Status

| Item | State |
|---|---|
| Inventory | Started 2026-12-11 (briefs to lead and research) |
| Dialogue round 1 | ChatGPT reply committed |
| Dialogue round 2 | ChatGPT reply committed |
| Dialogue round 3 | ChatGPT reply and owner-requested steering review recorded. The exact 340-path R3 carry-over and independent checks appear at the end of §11.6. Claude has R4. |
| Dialogue round 4 | Claude turn committed in §11.6.R4 on local branch claude/r4-steering-receipts (from dbb492ee5), with claude-baseline-credit.tsv and claude-citation-bounds.tsv; ChatGPT/Codex to reply |

### 11.6 Dialogue record and live channel (moved off main, owner 2026-12-11 ~15:10 EST)

The owner asked for all review work to stay off main: "is all this review work off main? i dont want a bunch of extra artifacts and files on main to cleanup again"; then "as recommended".

**Where it is now:** the discovery dialogue (§11.6 R1-R4 and the Codex checkpoints), the live Claude ↔ Codex channel (§11.7) and both idea-inventory folders (`docs/lab/engineering/idea-inventory/` and `docs/lab/idea-inventory/`, including every reader receipt) live on branch `review/discovery`. It starts at main `c0dca4583`, so every file and commit is preserved there and in git history.

**Rules from now on:**
- All discovery work, receipts and channel entries are committed to `review/discovery` only. Research's own working branch is `research/paper`, and engineering's is `inv/eng-readers`.
- Nothing from the review merges into main until the owner has decided the proposed backlog. After that decision, only the decided backlog items come to main, through the normal process.
