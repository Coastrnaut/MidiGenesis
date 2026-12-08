# RP-031 exploratory paid pilot: protocol (DRAFT, not frozen; research lead, 2026-12-06)

Status: draft. Nothing in it has run, and no provider has been contacted. It is frozen by a dated row in `deviation-log.md` that carries this file's sha256 and the evidence-build commit. That row is written after MG-769 passes and the two route items in section 7 are settled, and before step 0. After the freeze, the protocol changes only through a new dated deviation-log row, and never after any real output has been seen.

## 1. Authority

- Owner, 2026-12-06 (research session): "Exploratory, evidence build" and "Newest Opus, smaller n". Hard stop 40 USD within the combined Round 6 cap (research share).
- Steering 60c2814eb, Phase C, line 70: about six briefs x three arms, one repair, local Qwen where feasible; no significance test; outside the 17-primary family; no substitution for missing recordings.
- Owner via the PM, 2026-12-06 evening: "Keep: right after freeze (Recommended)". Step 0 runs on the frozen build, and the real run follows as soon as MG-769 passes.
- Purpose: measured cost per cell and failure rates, which Round 7 sizing waits on (`docs/lab/round7/study-draft.md` section 4). It is not a confirmatory test and moves no claim.

## 2. Build, route and model

- **Build.** The MG-769 evidence build, at the commit named in `docs/lab/engineering/rounds/round6/evidence-build.json`. Binaries come from that record's products and are not rebuilt.
- **Build change proposed 2026-12-08 (needs the owner's confirmation in his own words).** The five keys expire on Dec 13, before the evidence build exists. The owner said in the lead session: "i will have to execute both with the current keys". So the paid generation runs on one pinned main commit P, which the lead builds once after the C27 preflight. The same build serves X38 Phase B and the supplement. The run finishes by 2026-12-12 23:59 EST. RP-031 is stage 1 of the paid supplement (`paid-supplement-draft.md` section 4) and follows `paid-supplement-prefreeze.md`. The run stays exploratory as before. It replaces the owner's 2026-12-06 wording "Exploratory, evidence build" only for the build, and that replacement takes effect once the owner confirms it.
- **Route.** The paid route on that build is `real_validation` (tests/tools), using its existing safeguards:
  - a wire log line before and after every call;
  - a durable spend ledger that charges the worst case until a result exists;
  - checkpoint replay with no resend of an uncertain request.

  Commands used: `bench` for arms A and B, and `aisong` for arm C. See section 7 for the two open route items.
- **Model.** The newest Opus listed by the official model list at run time, selected through `connect`. The pinned id is passed to every Claude command (`--model <id>` for `bench` and `aisong`; `connect --pin-model <id>` records it), with no fallback. The requested and served model ids are recorded per call.
- **Local lane.** Qwen in LM Studio on loopback (qwen/qwen3.8-27b), run only when engineering is not using LM Studio. It is a separate stratum at 0 USD and is never pooled with Claude.

## 3. Units and arms

- **Briefs.** P001-P006, the first six prompts of `docs/lab/engineering/protocol/prompts/tuning.json` (the development tuning set, the source of `scripts/experiments/prompt_attributes.json`). Each has at least three attribute verdicts that are not null. `bench` takes the first N prompts of that file in order (`--prompts 6`), and arm C gets the same prompt texts through `--brief`. Nothing from `holdout_attributes.json`, the sealed holdout or its backup is read.
- **Arms.** Run within brief, one seed (1) per cell:

| Arm | What it is | Command |
|---|---|---|
| A, one-shot | Claude writes the whole MGL plan in one request; engines realise it | `bench --arms claude-direct-mgl,claude-tools --prompts 6 --seeds 1 --repairs 1 --a4 no --model <pinned id>` (one call for A and B) |
| B, plan with tools | Claude writes the MGL plan using the two read-only MGL tools | (same call as A) |
| C, plan-first product route | The studio's AI song route: MG-593 plan (at most one repair turn), approval, MG-218 coordinator with role tools, final song | `aisong` |
| R, offline reference (0 USD) | The engine-only arm A0 from the parsed prompt; no LLM | `midigenesis_ws studio lab arm --arm A0 --prompt <text> --seed 1` |

- **Repairs.** At most one repair request per Claude cell in arms A and B (`--repairs 1`). Arm C uses its built-in limit of one plan repair turn.
- **Order.** Arms A and B run in one `bench` call, in the route's own prompt and arm loop order, which is recorded from its output. Arm C then runs brief by brief, P001 to P006. Arm order cannot be rotated within `bench`, so arm C always runs last. That is noted as a limitation, since provider-side drift over the run is confounded with arm C.

## 4. Budget and stops

- The research hard stop is 40 USD on Claude charges, enforced by the route's cap and spend ledger (section 7 item 1).
- **Preflight.** Before the first call, worst-case cost per cell is computed from the route's `worst_usd` for every arm. If 6 briefs x 3 arms exceeds 40 USD at worst case, the number of briefs is cut to the largest n that fits, in the fixed brief order. That n is recorded before any call.
- **80% line.** When charged plus reserved spend passes 32 USD, no new arm C brief is started. Only complete briefs (all three arms) are analysed. Partial briefs are listed.
- **Calls.** An uncertain request is never resent. It is recorded as `real.uncertain`, and that cell counts as failed.
- **No silent switch.** A provider or model failure stops the cell. The run never falls back to the offline route, Qwen or another model inside a Claude cell.
- **Key rollover.** Rollover is announced in the run log before any call on the next key, under the MG-871 rules (section 7 item 1).

## 5. Outcomes (descriptive only)

Per cell and per arm, with no p-values and no tests:

1. Cost: charged USD, input, output and cache tokens, calls, repairs and wall time, from the wire log.
2. Validity: the plan parses, compiles and realises (yes or no), plus the failure code when it does not.
3. Brief adherence: the share of the brief's non-null attribute verdicts (key tonic, mode, tempo, metre, genre) met on the realised song. It is checked with the same attribute rule as E63 (`prompt_attributes.json` rule and version) on realised notes, not on declarations.
4. The arm R reference for the same brief, for context only.

These are reported as medians and ranges per arm over the complete briefs, plus the cost per cell that Round 7 uses. Intention to treat: a failed or uncertain cell counts as failing adherence. Per-protocol figures are reported beside it.

## 6. Custody and reporting

- Raw outputs, wire logs, songs (.mid, .mgl, .mgproj) and the run record go to the private MidiGenesis-out repository under `runs/rp031/<utc>/`. This repository keeps only paths and sha256 values, in a report `docs/lab/paper/v2/rp031-report.md`.
- No prompt or answer text is committed. Credentials are never read, printed or stored by research. The key is passed only as the route requires.
- The paper cites RP-031 as an exploratory pilot (context for cost and feasibility), never as evidence for a reason, and never as a substitute for a missing recording.

## 7. Open route items (must be settled before the freeze row)

1. **Cap and key ring.**
   - On origin/main, `real_validation` clamps every `--cap` to `kHardCapUsd = 91.711733` (`tests/tools/real_validation.h:12`, the Round 5 total). It reads one key file. It does not use the MG-871 key ring (`include/midigenesis/ai/key_ring.h`, combined cap 491.711733) or its announced rollover.
   - The studio CLI refuses cloud providers (`studio.provider.unavailable_in_cli`).
   - So no scripted paid route on main enforces the Round 6 cap with rollover. Unless the shared spend ledger has at least 40 USD of headroom under 91.711733, step 0 would show the pilot cannot run.
   - Engineering decides the fix and its timing. Any change to the route after the freeze is a build-input change, so it must land before MG-769 or be handled under the evidence-window rules.
   - **Status, 2026-12-06 late:** accepted by the engineering lead as chore C15, landing before MG-769. It uses the key ring and ledger with the combined cap and a 40 USD research sub-cap, announces rollover before the first call on the next key, and keeps worst-case charging, the wire log and no-resend unchanged, with mock tests. C15 also adds a read-only ledger `total` command. The headroom is checked with it before the freeze row is written. The PM reports, 2026-12-06 late evening, that C15 seeds the ledger with a worst-case opening balance of 91.711733 USD (the full Round 5 cap counted as spent) unless the owner gives a measured figure. A `spend-total` command shows the balance. The older shared spend file (`--spend-file`) is not on this disk, so the ledger's opening total must account for spend already made under earlier caps (see the condition sent to the lead).
2. **Arm C cost.** `aisong` runs a coordinator with role tool loops, so its worst case per cell may dominate the budget. The preflight rule in section 4 handles that by reducing n. If even one brief does not fit, arm C is dropped before any call and the pilot runs A and B only. That decision is recorded in the freeze row.

## 8. Step 0: mock dry run on the frozen build (before any real call)

Run with `--mock yes` on the evidence-build products, into a scratch output folder that is not MidiGenesis-out:

1. Every arm completes one brief, and its record is labelled mock.
2. With a scripted cap set just below one cell's worst case, the route refuses the cell before sending. The exit code and refusal are recorded.
3. An injected uncertain request (dispatch without result) is not resent on resume.
4. Rollover: a scripted rollover is announced in the log before the next call (only once item 1 gives a route with rollover).
5. The wire log has exactly the documented fields and no prompt or answer text.

Any defect found goes to engineering before money is spent. Mock results never count as model evidence.
