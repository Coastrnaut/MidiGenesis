# Round 5 handoff and next steps (MG-643)

Written 2026-12-03 during the Round 5 campaign and brought current 2026-12-04 at the close of Round 5 (full songs and
albums with Claude and Qwen, MG-612..MG-643, plan
[round5-plan.md](round5-plan.md)). The Round 4 handoff stays the record of Round 4: [docs/lab/engineering/rounds/round4/handoff.md](../round4/handoff.md).
`mg_repo_check round5-handoff` (CTest `docs.round5_handoff`) checks this page against the live ledger:
every Round 5 ID has exactly one row with an allowed status, and no row says `pass` unless the ledger records pass.
Rows the ledger has overtaken since this was written are reported as information. Current numbers always come from the
ledger and the generated reports ([final reconciliation](../../release/final-reconciliation.md),
[release readiness](../../../../../tests/resources/generated/engineering/release/release-readiness.md)), not from this page.

## Status

- **MidiGenesis is a research preview.** Version 0.1.0, native Windows x64. Brought current on source revision
  `b55f8e41` (main after the batch gate 20261204T031622Z records of MG-621, MG-638 and MG-639, 2026-12-04).
- **Release: HOLD.** Owner decision OD-4 (2026-11-30, reaffirmed 2026-12-01 and in the Round 5 plan): no tag, no
  release, no publication.
- Ledger: 643 records. The 32 Round 5 records were appended pending by `ledger.py extend --round 5` (MG-612). 31 of
  32 are recorded pass (MG-612..MG-642, batch gates 20261203T162753Z, 20261203T181655Z and 20261204T031622Z); MG-643 is
  this feature, in progress until the lead runs the final gate and records it last. The owner froze the Round 5 scope
  on 2026-12-04: Round 5 closes on what is merged. Allowed statuses below: `pass` (ledger records pass),
  `merged, record pending`, `pending merge`, `owner hold`, `blocked`, `in progress`.
- No musical-quality claim: metrics are guards, not judgements; only the owner's blind listening judges quality.

## What changed in Round 5

- Song flow: the five generation specialists run per track in the AI song flow inside the shared 32-call budget
  (MG-614); the prompt kit and the songwriter guide reach the product prompts, versioned, with A/B protocols defined and
  no benefit claimed (MG-625, MG-628); a refused plan's MGL text is kept as a local draft (MG-624).
- MGL and engines: THEMEs count as project motifs (MG-615), `IN <SECTION> { THEME ... }` overrides and whole-melody
  metrics (MG-617), FOLLOW HARMONY themes and a theme-loop warning (MG-620), chord snap and DENSITY modes in the melody
  engines with the owner's chord_snap addendum (MG-621), plan lint (MG-619), every gate reason listed (MG-618), per-section engine fallback with an
  announcement (MG-636), a repaired example corpus (MG-616).
- Measurement: anti-gaming melody guards (MG-622), song-level metrics (MG-623), cross-track album metrics (MG-630), a
  two-order pairwise LLM judge with a flip rate (MG-631), the owner's blind A/B preference loop (MG-632,
  `docs/lab/owner/listening-loop.md`).
- Agents over MCP: compile a candidate from MGL text, keep refine results, export an approved candidate (MG-626); MCP
  usability fixes (MG-627).
- Albums and range: an album layer with a bible, arc sequencing and folder export (MG-629); prompt aliases with an
  announced fallback and analysis weights for every preset (MG-634,
  `docs/guides/engines.md#reference-prompt-aliases-which-words-choose-a-preset`, moved by RP-186); five genre presets with cited conventions (MG-635).
- Governance: Round 5 tooling bootstrap (MG-612, `docs/lab/engineering/rounds/migrations.md`), research register and design note
  (MG-613, `docs/lab/engineering/research/studio-research-notes.md`), and the Round 5 summary in the final reconciliation plus
  this checked handoff (MG-643).

## Round 5 features

Status as of the revision named under Status. Summaries come from the features' specifications, merge commits and
ledger records.

| ID | Name | Status | Summary |
|---|---|---|---|
| MG-612 | Round 5 tooling bootstrap | pass | Round 4 plan archived, Round 5 plan active, ledger extended with 32 pending records, migration audit, Spec Kit binding, readiness area `round5`. |
| MG-613 | Song craft research register | pass | Round 5 design note tracing MG-612..MG-643 to registered sources or lab measurements with limits; sources S1100..S1128; research checker; recorded on batch gate 20261203T181655Z. |
| MG-614 | Specialist roles in the AI song flow | pass | Form, melody, bass, rhythm and orchestrator roles run per track with their MG-611 tool sets inside the shared 32-call budget; recorded on batch gate 20261203T181655Z. |
| MG-615 | Theme recurrence for MGL songs | pass | Compiled THEMEs and PHRASEs become project motifs; theme recurrence reports unknown when no note is tagged; recorded on batch gate 20261203T181655Z. |
| MG-616 | Example corpus repair | pass | Every melodic engine track of the corpus gets a REGISTER; lint-clean plans; re-pinned fixture hashes recorded with reasons; recorded on batch gate 20261203T181655Z. |
| MG-617 | Whole-melody metrics | pass | Melody metrics over all melody tracks; section THEME overrides; schema revision change recorded; recorded on batch gate 20261203T181655Z. |
| MG-618 | Gate failure reasons | pass | Every gate failure reason listed; ranges from role and PROGRAM named with their source and REGISTER; MCP gate lists every range error. |
| MG-619 | MGL plan lint | pass | `mgl validate --lint` and an MCP lint tool for registers, bands, theme and loop lengths, bar sums, chords, names and channels; recorded on batch gate 20261203T181655Z. |
| MG-620 | Harmony-aware themes | pass | Theme-loop warning and FOLLOW HARMONY (snap or transpose) on THEME tracks; recorded on batch gate 20261203T181655Z. |
| MG-621 | Chord-aware melody engines | pass | Reopened 2026-12-03 for the owner's chord_snap addendum for AI- and template-written leads (merged 4e812be1); recorded on batch gate 20261204T031622Z (1e7fa694). Earlier: merged (opt-in chord snap, DENSITY sustain mode, 3/4 cadence fix, whole-number parameters) and the phrase_sentence redesign (`docs/lab/mg621-sentence/README.md`) merged 2026-12-03; recorded on batch gate 20261203T181655Z. |
| MG-622 | Anti-gaming guards | pass | Versioned melody guard table (interval entropy floor, range ceiling, soft alarms) as guard objectives in search and ranking; recorded on batch gate 20261203T181655Z. |
| MG-623 | Song-level metrics | pass | Hook recurrence and distinctiveness, melody-chord fit, section contrast and energy curve with known-answer fixtures. |
| MG-624 | Refused plan retention | pass | A refused plan's MGL text kept as a local-only draft beside its reasons; archives leave it out by default; recorded on batch gate 20261203T181655Z. |
| MG-625 | Prompt kit in the product | pass | Plan, melody and critic prompts on the lab prompt kit with a lint repair turn; A/B protocol defined, no benefit claimed; recorded on batch gate 20261203T181655Z. |
| MG-626 | MCP authoring and keeping work | pass | Compile a candidate from MGL text, keep refine results, export a person-approved candidate as an MGL/MIDI blob; recorded on batch gate 20261203T181655Z. |
| MG-627 | MCP usability | pass | Activity map, styles list, metric scope, compact output, score labels, named failing gene, roman numerals; recorded on batch gate 20261203T181655Z. |
| MG-628 | Songwriter guide in role prompts | pass | Versioned, hashed role prompt text with the songwriter guide and model-reference rules; plan-quality A/B defined; recorded on batch gate 20261203T181655Z. |
| MG-629 | Album layer | pass | Album bible, track list with arc slots, arc-template sequencing, durable storage and folder export with a manifest; recorded on batch gate 20261203T181655Z. |
| MG-630 | Cross-track album metrics | pass | Album motif recurrence (four forms) and energy, tempo and density curves across the track list; recorded on batch gate 20261203T181655Z. |
| MG-631 | Two-order LLM judge | pass | Every pairwise A/B asked in both orders; disagreement becomes a tie or an escalation; flip rate per provider (mocks labelled); recorded on batch gate 20261203T181655Z. |
| MG-632 | Owner preference loop | pass | Balanced blind A/B packages and listening sheets, Bradley-Terry ratings, consistency rate; answer key outside the folder; recorded on batch gate 20261203T181655Z. |
| MG-633 | Provider batch campaigns | pass | Song stages for N briefs (Qwen for volume, Claude at leverage points) inside the budget reservation, with checkpoint and resume and no automatic resend; recorded on batch gate 20261203T181655Z. |
| MG-634 | Prompt aliases and analysis profiles | pass | Prompt words map to presets with an announced fallback; analysis weights for every preset; recorded on batch gate 20261203T181655Z. |
| MG-635 | Genre presets | pass | Pop, rock, lofi/hip-hop, R&B and trap presets with cited conventions, calibrated bands and one original gate-passing fixture each; recorded on batch gate 20261203T181655Z. |
| MG-636 | Engine robustness per section | pass | Per-section engine fallback with exactly one announcement per failing cell; engine limits in the catalogue; recorded on batch gate 20261203T181655Z. |
| MG-637 | Plan directive realization | pass | Plan directives realised or marked as having no effect (section TENSION and harmony CADENCE realised, also on the song-engine path); recorded on batch gate 20261203T181655Z. |
| MG-638 | Whole-mix register planner | pass | Merged 04f828da (2026-12-03); recorded on batch gate 20261204T031622Z (1e7fa694). |
| MG-639 | Build cache and project count | pass | Merged 0293acdd (2026-12-03); recorded on batch gate 20261204T031622Z (1e7fa694). |
| MG-640 | Song and album guide | pass | Song and album guide with checker; merged; recorded on batch gate 20261203T181655Z. |
| MG-641 | Round 5 scripted journeys | pass |  Scripted Round 5 journeys (song, album, campaign, offline fallback) over the shipped binaries; recorded on batch gate 20261203T162753Z. |
| MG-642 | Real song production check | pass | Real production run 2026-12-03 under the owner cap (Claude 0.93 USD, local Qwen): brief done, song exported; one held S5b request (schema fix 08241a1d) retried once by the owner-approved resolve; recorded with the real sub-gate. |
| MG-643 | Round 5 integration and reconciliation | pass | This handoff, the checker and the Round 5 summary in the final reconciliation; recorded on the final Round 5 gate 20261204T045912Z (af022205). |

## Owner holds

Nothing here has been performed by automation. Round 4 owner checks (Narrator, high contrast, Axe.Windows, listening,
MIDI device, GPU console, clean VM, power cut, Ableton import) stay listed in the Round 4 handoff and the final
reconciliation's Round 4 summary.

| Item | Hold | Action |
|---|---|---|
| OD-4 | release hold | no tag, release or publication until the owner authorizes one separately; MG-135 stays blocked |
| MG-642 | real song production run under the 91.711733 USD hard cap | done and recorded pass with its real sub-gate (Claude 0.93 USD plus local Qwen, 2026-12-03); any further real run needs a new owner-approved cap; the spend ledger `.autonomy/evidence/real-runs-20261201/spend.jsonl` stays authoritative for spend (run record `docs/lab/engineering/rounds/round3/performance/measured-results.md`) |
| MG-621 | chord-aware melody engines (was held until the phrase_sentence redesign merged) | hold released: redesign and chord_snap addendum merged, recorded pass on batch gate 20261204T031622Z |
| MG-609 | native screenshot review (Round 4) | feature pass; its owner sub-gate (visual review of the native screenshots) stays owner-pending until the owner records the review |
| REAL-SONG-R5 | real song and album run (MG-642 sub-gate) | the MG-642 sub-gate is recorded pass from real evidence; the reconciliation derives this check as passed |
| BLIND-LISTENING-R5 | blind A/B listening of the Round 5 songs | the owner listens with the preference loop (`docs/lab/owner/listening-loop.md`); no ledger sub-gate; owner-pending |
| PROMPT-AB-R5 | real prompt A/Bs (prompt kit, songwriter guide) | only within an owner-approved cap; no benefit claimed before the result; no ledger sub-gate; owner-pending |

## Known follow-ups

1. Lead, at the close: run ONE full gate on clean main with this feature merged, record MG-643 last, change its row
   above to `pass`, then regenerate the final reconciliation, the evidence index and the owner review (exact commands
   in `.autonomy/evidence/MG-643/README.md`). The checker prints an info line while the row still says `in progress`.
2. Write a Round 5 checkpoint under `.autonomy/checkpoints/` that links this handoff with the first resume command.
3. Owner checks BLIND-LISTENING-R5 and PROMPT-AB-R5 and the Round 4 owner sub-gates (including MG-609) stay
   owner-pending until the owner records evidence; nothing in Round 5 performs them.
4. Carry over the Round 4 follow-ups: hosted-CI-only failures and owner checks (`docs/lab/engineering/rounds/round4/handoff.md`).

## Resume

From the repository root in PowerShell (no personal paths needed):

```powershell
git switch main
git pull --ff-only origin main
python scripts/ledger.py validate
python scripts/ledger.py summary
mg_repo_check release-readiness verify
mg_repo_check handoff
mg_repo_check round5-handoff
gh run list --branch main --limit 5
```

## One-shot prompt for the next session

```text
You are the lead agent for MidiGenesis (native Windows x64, C++20, MSVC, CMake presets, Qt 6 Widgets). Read CLAUDE.md,
.specify/memory/constitution.md, .autonomy/ledger.json (current, next_action, every Round 5 feature not in state
pass), the newest checkpoint under .autonomy/checkpoints/, docs/lab/engineering/rounds/round5/handoff.md, docs/lab/engineering/rounds/round5/round5-plan.md,
tests/resources/generated/engineering/release/release-readiness.md and docs/lab/engineering/release/final-reconciliation.md. Round 5 (MG-612..MG-643) is the active
scope. Do not re-append ledger entries or rewrite historical records.

1. Run the resume commands. Round 5 scope is frozen (owner, 2026-12-04); if MG-643 is not yet pass, run ONE gate on
   clean main with scripts/run-gates.ps1 -Steps "configure,build-debug,build-release,test-release,core-configure,
   core-build-release,core-test-release" and record MG-643 from that manifest.
2. No further real provider run without a new owner-approved cap (the MG-642 run is done and recorded).
3. Once MG-643 is recorded, regenerate the final reconciliation, the evidence index and the owner review, update the
   statuses in docs/lab/engineering/rounds/round5/handoff.md and keep python -I scripts/round5_handoff_check.py green.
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
4. Round 3 and Round 4 backlog items still open (`docs/lab/engineering/rounds/round3/handoff.md`, `docs/lab/engineering/rounds/round4/handoff.md`).
