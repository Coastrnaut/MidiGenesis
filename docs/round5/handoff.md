# Round 5 handoff and next steps (MG-643)

Written 2026-12-03 during the Round 5 campaign (full songs and albums with Claude and Qwen, MG-612..MG-643, plan
[round5-plan.md](round5-plan.md)). The Round 4 handoff stays the record of Round 4: [docs/round4/handoff.md](../round4/handoff.md).
`python -I scripts/round5_handoff_check.py` (CTest `docs.round5_handoff`) checks this page against the live ledger:
every Round 5 ID has exactly one row with an allowed status, and no row says `pass` unless the ledger records pass.
Rows the ledger has overtaken since this was written are reported as information. Current numbers always come from the
ledger and the generated reports ([final reconciliation](../release/final-reconciliation.md),
[release readiness](../release/release-readiness.md)), not from this page.

## Status

- **MidiGenesis is a research preview.** Version 0.1.0, native Windows x64. Written on source revision `679a2d61`
  (main after the MG-636 merge and the research lead's paper merge, 2026-12-03).
- **Release: HOLD.** Owner decision OD-4 (2026-11-30, reaffirmed 2026-12-01 and in the Round 5 plan): no tag, no
  release, no publication.
- Ledger: 643 records. The 32 Round 5 records were appended pending by `ledger.py extend --round 5` (MG-612); at writing
  time none is recorded yet. 24 Round 5 features are merged on main and wait for the lead's batch gate and record; 7
  are on their branches (pending merge); MG-643 is this feature. Allowed statuses below: `pass` (ledger records pass),
  `merged, record pending`, `pending merge`, `owner hold`, `blocked`, `in progress`.
- No musical-quality claim: metrics are guards, not judgements; only the owner's blind listening judges quality.

## What changed in Round 5

- Song flow: the five generation specialists run per track in the AI song flow inside the shared 32-call budget
  (MG-614); the prompt kit and the songwriter guide reach the product prompts, versioned, with A/B protocols defined and
  no benefit claimed (MG-625, MG-628); a refused plan's MGL text is kept as a local draft (MG-624).
- MGL and engines: THEMEs count as project motifs (MG-615), `IN <SECTION> { THEME ... }` overrides and whole-melody
  metrics (MG-617), FOLLOW HARMONY themes and a theme-loop warning (MG-620), chord snap and DENSITY modes in the melody
  engines (MG-621, held), plan lint (MG-619), every gate reason listed (MG-618), per-section engine fallback with an
  announcement (MG-636), a repaired example corpus (MG-616).
- Measurement: anti-gaming melody guards (MG-622), song-level metrics (MG-623), cross-track album metrics (MG-630), a
  two-order pairwise LLM judge with a flip rate (MG-631), the owner's blind A/B preference loop (MG-632,
  `docs/guides/listening-loop.md`).
- Agents over MCP: compile a candidate from MGL text, keep refine results, export an approved candidate (MG-626); MCP
  usability fixes (MG-627).
- Albums and range: an album layer with a bible, arc sequencing and folder export (MG-629); prompt aliases with an
  announced fallback and analysis weights for every preset (MG-634, `docs/guides/prompt-aliases.md`); five genre
  presets with cited conventions (MG-635).
- Governance: Round 5 tooling bootstrap (MG-612, `docs/round5/migration.md`), research register and design note
  (MG-613, `docs/round5/research/song-craft-register.md`), and the Round 5 summary in the final reconciliation plus
  this checked handoff (MG-643).

## Round 5 features

Status as of the writing revision. Summaries of merged features come from their specifications and merge commits;
features still on their branches carry no result here.

| ID | Name | Status | Summary |
|---|---|---|---|
| MG-612 | Round 5 tooling bootstrap | pass | Round 4 plan archived, Round 5 plan active, ledger extended with 32 pending records, migration audit, Spec Kit binding, readiness area `round5`. |
| MG-613 | Song craft research register | merged, record pending | Round 5 design note tracing MG-612..MG-643 to registered sources or lab measurements with limits; sources S1100..S1128; research checker. |
| MG-614 | Specialist roles in the AI song flow | merged, record pending | Form, melody, bass, rhythm and orchestrator roles run per track with their MG-611 tool sets inside the shared 32-call budget. |
| MG-615 | Theme recurrence for MGL songs | merged, record pending | Compiled THEMEs and PHRASEs become project motifs; theme recurrence reports unknown when no note is tagged. |
| MG-616 | Example corpus repair | merged, record pending | Every melodic engine track of the corpus gets a REGISTER; lint-clean plans; re-pinned fixture hashes recorded with reasons. |
| MG-617 | Whole-melody metrics | merged, record pending | Melody metrics over all melody tracks; section THEME overrides; schema revision change recorded. |
| MG-618 | Gate failure reasons | pass | Every gate failure reason listed; ranges from role and PROGRAM named with their source and REGISTER; MCP gate lists every range error. |
| MG-619 | MGL plan lint | merged, record pending | `mgl validate --lint` and an MCP lint tool for registers, bands, theme and loop lengths, bar sums, chords, names and channels. |
| MG-620 | Harmony-aware themes | merged, record pending | Theme-loop warning and FOLLOW HARMONY (snap or transpose) on THEME tracks. |
| MG-621 | Chord-aware melody engines | merged, record pending | Merged (opt-in chord snap, DENSITY sustain mode, 3/4 cadence fix, whole-number parameters) and the phrase_sentence redesign (`docs/lab/mg621-sentence/README.md`) merged 2026-12-03; spec wording gaps from the checklist review are fixed and re-gated in the next batch. |
| MG-622 | Anti-gaming guards | merged, record pending | Versioned melody guard table (interval entropy floor, range ceiling, soft alarms) as guard objectives in search and ranking. |
| MG-623 | Song-level metrics | pass | Hook recurrence and distinctiveness, melody-chord fit, section contrast and energy curve with known-answer fixtures. |
| MG-624 | Refused plan retention | merged, record pending | A refused plan's MGL text kept as a local-only draft beside its reasons; archives leave it out by default. |
| MG-625 | Prompt kit in the product | merged, record pending | Plan, melody and critic prompts on the lab prompt kit with a lint repair turn; A/B protocol defined, no benefit claimed. |
| MG-626 | MCP authoring and keeping work | merged, record pending | Compile a candidate from MGL text, keep refine results, export a person-approved candidate as an MGL/MIDI blob. |
| MG-627 | MCP usability | merged, record pending | Activity map, styles list, metric scope, compact output, score labels, named failing gene, roman numerals. |
| MG-628 | Songwriter guide in role prompts | merged, record pending | Versioned, hashed role prompt text with the songwriter guide and model-reference rules; plan-quality A/B defined. |
| MG-629 | Album layer | merged, record pending | Album bible, track list with arc slots, arc-template sequencing, durable storage and folder export with a manifest. |
| MG-630 | Cross-track album metrics | merged, record pending | Album motif recurrence (four forms) and energy, tempo and density curves across the track list. |
| MG-631 | Two-order LLM judge | merged, record pending | Every pairwise A/B asked in both orders; disagreement becomes a tie or an escalation; flip rate per provider (mocks labelled). |
| MG-632 | Owner preference loop | merged, record pending | Balanced blind A/B packages and listening sheets, Bradley-Terry ratings, consistency rate; answer key outside the folder. |
| MG-633 | Provider batch campaigns | merged, record pending | Merged; spec wording gaps from the checklist review are fixed and re-gated in the next batch. |
| MG-634 | Prompt aliases and analysis profiles | merged, record pending | Prompt words map to presets with an announced fallback; analysis weights for every preset. |
| MG-635 | Genre presets | merged, record pending | Pop, rock, lofi/hip-hop, R&B and trap presets with cited conventions, calibrated bands and one original gate-passing fixture each. |
| MG-636 | Engine robustness per section | merged, record pending | Per-section engine fallback with exactly one announcement per failing cell; engine limits in the catalogue. |
| MG-637 | Plan directive realization | pending merge | On its branch at writing time; no result claimed. |
| MG-638 | Whole-mix register planner | pending merge | On its branch at writing time; no result claimed. |
| MG-639 | Build cache and project count | pending merge | On its branch at writing time; no result claimed. |
| MG-640 | Song and album guide | merged, record pending |  Song and album guide with checker; merged; spec wording gaps from the checklist review are fixed and re-gated in the next batch. |
| MG-641 | Round 5 scripted journeys | pass |  Scripted Round 5 journeys (song, album, campaign, offline fallback) over the shipped binaries; recorded on batch gate 20261203T162753Z. |
| MG-642 | Real song production check | pending merge | On its branch at writing time; the real run is the lead's, under the owner cap (see Owner holds); no result claimed. |
| MG-643 | Round 5 integration and reconciliation | in progress | This handoff, the checker and the Round 5 summary in the final reconciliation; the lead runs the final gate and records last. |

## Owner holds

Nothing here has been performed by automation. Round 4 owner checks (Narrator, high contrast, Axe.Windows, listening,
MIDI device, GPU console, clean VM, power cut, Ableton import) stay listed in the Round 4 handoff and the final
reconciliation's Round 4 summary.

| Item | Hold | Action |
|---|---|---|
| OD-4 | release hold | no tag, release or publication until the owner authorizes one separately; MG-135 stays blocked |
| MG-642 | real song production run | the lead runs the real Claude and local Qwen song (and album bible if the cap allows) under the owner's 91.711733 USD total hard cap (`.autonomy/evidence/real-runs-20261201/spend.md` is authoritative); no uncertain resend |
| MG-621 | chord-aware melody engines | held until the phrase_sentence redesign is merged; then gate and record |
| MG-609 | native screenshot review (Round 4) | the owner looks at `.autonomy/evidence/MG-609/native-20261203T030258Z` and records the review |
| REAL-SONG-R5 | real song and album run (MG-642 sub-gate) | owner-pending until the MG-642 sub-gate is recorded from real evidence |
| BLIND-LISTENING-R5 | blind A/B listening of the Round 5 songs | the owner listens with the preference loop (`docs/guides/listening-loop.md`); no ledger sub-gate |
| PROMPT-AB-R5 | real prompt A/Bs (prompt kit, songwriter guide) | only within an owner-approved cap; no benefit claimed before the result; no ledger sub-gate |

## Known follow-ups

1. Merge MG-633 and MG-637..MG-642 when their agents report; each row above then moves to `merged, record pending`.
2. MG-621: merge the phrase_sentence redesign (research proposal `docs/lab/mg621-sentence/README.md`), then gate and
   record MG-621.
3. MG-642: run the real song production check under the cap and record its sub-gate with real evidence only.
4. After the batch gate, record every merged Round 5 ID and change its row here to `pass`; the checker prints an info
   line for every row the ledger has overtaken.
5. Regenerate the final reconciliation (it now has a Round 5 summary, MG-643), the evidence index and the owner review
   after the records; the committed reconciliation report is stale until then.
6. Write a Round 5 checkpoint under `.autonomy/checkpoints/` that links this handoff with the first resume command.
7. Carry over the Round 4 follow-ups: hosted-CI-only failures and owner checks (`docs/round4/handoff.md`).

## Resume

From the repository root in PowerShell (no personal paths needed):

```powershell
git switch main
git pull --ff-only origin main
python scripts/ledger.py validate
python scripts/ledger.py summary
python -I scripts/final_reconcile.py verify
python -I scripts/release_readiness.py verify
python -I scripts/handoff_check.py
python -I scripts/round5_handoff_check.py
gh run list --branch main --limit 5
```

## One-shot prompt for the next session

```text
You are the lead agent for MidiGenesis (native Windows x64, C++20, MSVC, CMake presets, Qt 6 Widgets). Read CLAUDE.md,
.specify/memory/constitution.md, .autonomy/ledger.json (current, next_action, every Round 5 feature not in state
pass), the newest checkpoint under .autonomy/checkpoints/, docs/round5/handoff.md, docs/round5/round5-plan.md,
docs/release/release-readiness.md and docs/release/final-reconciliation.md. Round 5 (MG-612..MG-643) is the active
scope. Do not re-append ledger entries or rewrite historical records.

1. Run the resume commands. Merge the Round 5 branches still pending, run ONE gate on clean main with
   scripts/run-gates.ps1 -Steps "configure,build-debug,build-release,test-release,core-configure,core-build,
   core-build-release,core-test-release" and record every merged Round 5 ID from that manifest.
2. MG-642: the real run only within the owner's hard cap; MG-621: only after its redesign is merged.
3. Record MG-643 last, regenerate the final reconciliation, the evidence index and the owner review, update the
   statuses in docs/round5/handoff.md and keep python -I scripts/round5_handoff_check.py green.
4. Keep CI green: inspect gh run list --branch main; fix hosted failures in scoped commits.

Rules that stay in force: offline by default, no provider call without the owner's approval and within the approved
cap, no tag, release or publication (owner decision OD-4: hold), owner-only checks stay owner-pending until the owner
records evidence, no fabricated listening, device, VM or human results, commit per feature, push after every merge and
record commit, never force-push.
```

## Future backlog

Nothing here starts before the owner begins the next round; research proposals arriving during Round 5 stay backlog
unless the owner adds them as an amendment.

1. Owner checks above and in the Round 4 handoff, then the release decision (MG-135, OD-4).
2. Prompt A/Bs (MG-625, MG-628) and the album run with real providers under a new owner cap.
3. Research proposals in `docs/lab/` that are not Round 5 features (for example the engineering proposals of the
   research paper handoff).
4. Round 3 and Round 4 backlog items still open (`docs/round3/handoff.md`, `docs/round4/handoff.md`).
