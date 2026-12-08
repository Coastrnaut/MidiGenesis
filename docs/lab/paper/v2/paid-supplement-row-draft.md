# Paid evidence supplement: draft registration-row text for the frozen build (research lead, 2026-12-08)

Status: DRAFT for the owner's approval in his own words. Nothing has run. Research does not place the row: it is
appended to `deviation-log.md` by whoever records registration. It is written before the MG-769 candidate SHA, and
so before any paid call.

Basis: owner, 2026-12-08 (eng session), "do 1 and 3, if we hit the freeze early enough, then lets finish the python
tests to c++ and freeze after". The candidate SHA is targeted for Thu Dec 10, and the paid runs go on the frozen
evidence build up to the key-ring stop on Sat 2026-12-12 23:59 EST. The keys expire at the provider on Sun Dec 13.

## Row text (proposed)

> **2026-12-0N, paid evidence supplement registered (preregistered, own family; owner-approved wording).**
> The study in `docs/lab/paper/v2/paid-supplement-draft.md` (sha256 `<draft>`) is registered with
> `docs/lab/paper/v2/rp031-protocol.md` (sha256 `<rp031>`) as its stage 1, before any paid call.
>
> *Key source and build.* Claude calls use the five owner-imported keys (key-1..5) through the key ring, Evidence
> share (`--share research`). Rollover is announced, an uncertain request is never resent, and nothing is switched
> silently. Every paid call ends by 2026-12-12 23:59 EST. Every call and every offline step (realisation at 5 engine
> seeds, the arm D ranker and adherence scoring) runs on the MG-769 evidence build named in
> `docs/lab/engineering/rounds/round6/evidence-build.json`. No slot, gate-worktree or other build is used.
>
> *Class.* A preregistered supplement with tests in its own Holm family (m = 3: C vs A, C vs B, C vs D; one-sided
> exact Wilcoxon signed-rank tests on per-brief adherence, with Hodges-Lehmann shifts and bootstrap CIs), as the
> owner chose on 2026-12-07 ("Tests, own family"). It is not a Round 6 entry. It changes no frozen entry, no
> entry in `frozen.json`, neither the 17-primary family nor the v2 decision rules, and it moves no claim grade. It is
> reported beside the graded evidence and never pooled with it. Stage 1 (RP-031) stays exploratory for its cost and
> validity readout. Its briefs also count as units of the study, and adherence is computed only after the whole
> study ends.
>
> *Fixed before the first call.* Model `claude-opus-5-5` (pinned, no fallback), effort medium in every Claude arm,
> the arm commands and parameters in draft section 8, k for arm D (from the dry-run worst case, so that D's median
> USD per brief is about arm C's), and the brief order P001..P030 of `protocol/prompts/tuning.json`.
>
> *n rule.* After stage 1 (P001-P006), n is the largest prefix of the fixed brief order that meets both conditions
> below. It is recorded before stage 2 and is never raised after outcomes are seen.
> - **Cost:** its worst case, from stage 1's measured cost per brief x 2, fits the Evidence share left after X38 and stage 1.
> - **Time:** its projected wall time, from stage 1's measured time per brief x 1.5, ends by Sat Dec 12 18:00 EST.
>
> If n < 12, the tests are not run and the study is reported as exploratory (effect sizes and intervals only).
> If the evidence build is not ready by Sat Dec 12 08:00 EST, only stage 1 runs, as exploratory.
>
> *Budget.* Within the Evidence 500 USD share: X38 Phase B up to 80 USD (owner 4A), stage 1 40 USD, and stage 2
> the remainder. The hard stop is at the share.
>
> *Custody.* As in draft section 9 (MidiGenesis-out, sha256 index after each block).
