# RC1 exploratory runs: Introduction (draft, written before any result was read)

**Label: exploratory, not evidence.** This introduction belongs with `docs/lab/paper/v2/rc1-methods-draft.md`,
`docs/lab/paper/v2/rc1-limitations-draft.md` and `docs/lab/paper/v2/rc1-related-work-draft.md`. It holds no result,
no count of rows run, no money spent and no expected direction for any comparison.

Status: draft, research, 2026-12-11 EST, written on research/paper. Doc-only: nothing was built, run or sent; no token;
0 USD. Written only from the four drafts above, `docs/lab/paper/v2/how-to-read-the-rc1-reports.md`,
`docs/lab/paper/assertionoutline.md` and the root `README.md`. No report, run output, log or ruling file was opened.
Terms such as lane, line, segment, MGL and ITT are defined once, in the glossary (section 8) of
`docs/lab/paper/v2/how-to-read-the-rc1-reports.md`.

## What MidiGenesis is

MidiGenesis is an open-source (MIT), local-first program that composes original, editable multitrack MIDI. It has a
Qt-free C++20 core, a command-line tool, a Qt 6 studio and a local MCP server. The built-in engines compose offline and
deterministically: the same request and seed give the same MIDI on the same build. A language model is optional. When
one is used (Claude over the official API, or a local model), it writes a plan in MGL, the project's checked plan
language, and the engines turn that plan into notes. The model can also call a set of read-only musical tools, within
consent, budget and audit limits. (`README.md`, opening paragraphs and "What it does")

## The question the RC1 runs ask

The runs ask how the in-app Claude API makes MIDI songs with MidiGenesis's own tools and settings, on the
release-candidate build (RC1) and on two unfrozen builds. Each lane asks a narrower version of that question:

- whether the product's plan-first song route follows a brief's stated attributes differently from simpler ways of
  asking the same model (RP-031 stage 2, the registered run of the paid evidence supplement);
- how tool-iteration limits, role answer length and role turns relate to accepted output and failures (T1, T1b, T2);
- how far RP-031's samples and T1's contrast hold up on new seeds (RR-1..RR-5, P3);
- how the optimised build, with and without role tools, behaves on the same briefs, and what a song costs (lanes O,
  P2 and P5);
- and, outside any study, complete songs for the owner's own use (P1, cited only as a labelled scale reference).

(`docs/lab/paper/v2/rc1-methods-draft.md`, sections 1-4)

Related work has studied general language models writing symbolic music directly, and harnesses that plan, check and
repair (`docs/lab/paper/v2/rc1-related-work-draft.md`, sections (a) and (b)). The project's first claim, C01, is that
an explicit checked plan realised by a deterministic program could meet stated musical constraints better than direct
note writing; its outline records the limits of that claim (`docs/lab/paper/assertionoutline.md`, C01). The RC1 runs
are not a test of C01. If they show anything, it is how this one product's route behaved in one window.

## Why the runs are exploratory

On 2026-12-09 the owner ruled the RC1 freeze runs (RP-031 and its supplement) exploratory; every other paid line of
the window carries the same label under its own protocol. Three reasons stand behind the label: the 30 briefs used by
most lanes are the development briefs that tuned the prompt kit; every paid line was designed to run on one Windows
host, one key ring and one stretch of provider time, with arms in fixed orders, so drift and arm cannot be separated;
and several lines were added after their parent line or the registered study started, and the key rule changed during
the window. So no claim grade moves, no RC1 row counts in any later study's
sample, and RC1 is never pooled with the next study. Its role is to give design inputs (whether the machinery works,
cost per row, how much results vary) for the later 400 USD study, which as planned today is itself exploratory.
(`docs/lab/paper/v2/how-to-read-the-rc1-reports.md`, sections 1 and 7; `docs/lab/paper/v2/rc1-limitations-draft.md`, L1)

## What the report contains

- **Methods** (`rc1-methods-draft.md`): the builds, the keys per lane, each lane's design, the shared rules (labels,
  seven row classes, balance line, rounding, per-segment rule), the cost and funds rules, and the offline follow-ups
  planned after T6.
- **Lane reports**, each filled only after the outcome-release point T6:
  - RP-031 and the paid evidence supplement (stage 2; arms A, B, C, D and the offline reference R):
    `docs/lab/paper/v2/rp031-report-v2.md`;
  - the MIDI-lane studies T1 and T2: `docs/lab/research-review-audit/lanes/t1-t2-reports.md`, under the rules of
    `lanes/t1-t2-analysis-plan.md`;
  - the lane closeouts, process facts only, for the frozen ring (RR-1..RR-5, T1b, P3) and lanes O, P2 and P5:
    `docs/lab/research-review-audit/lanes/exploratory-closeouts.md`. Operational pauses, reboot-cancelled cells and
    their reruns are reported as `docs/lab/paper/v2/rc1-operational-rules.md` §1, §2 and §5 state.
- **Limitations** (`rc1-limitations-draft.md`, L1-L11) and **Related work** (`rc1-related-work-draft.md`,
  sections (a)-(e)).
- A plain-language reading guide for the owner (`how-to-read-the-rc1-reports.md`).

## What the report does not claim

The report does not say that any arm, build or setting is "better", "improved" or "caused" anything, or that "the
model can" or "cannot" do something. It makes no judgement of musical quality, and no one listened to the songs. It
pools no rate across lanes, builds, keys or segments, except three labelled descriptive views that the plans define,
none a verdict: the closeouts' O + P2 sensitivity row, RR-1's pooled T1 + RR-1 view and P3's pooled sensitivity row
(`rc1-methods-draft.md`, sections 4.2 and 5). The only comparisons across builds are those a lane's own protocol
defines (lane O's F vs O; the production-batch halves), reported as cross-build contrasts. Missing values and RP-031's
intention-to-treat (ITT) line: `docs/lab/paper/v2/rc1-operational-rules.md` §7. It says nothing about the sealed holdout. A wide interval that
includes zero would mean "not distinguishable with this many rows", never "no difference". Any number in it should be
read as a pointer for planning the next study, not as a finding.
(`docs/lab/paper/v2/how-to-read-the-rc1-reports.md`, sections 3, 5 and 6; `docs/lab/paper/v2/rc1-methods-draft.md`,
section 7)

## Consistency fixes (2026-12-11)

From `docs/lab/paper/v2/rc1-sections-consistency-check.md` (written for the other four drafts; applied here so the
five agree); outcome blind, wording only.

- Glossary link added; terms are defined once, in section 8 of the reading guide.
- N-1: "RP-031 stage 2, the registered run of the paid evidence supplement"; report list names "RP-031 and the paid
  evidence supplement (stage 2)".
- C-2 and G-3: the ruling covers the RC1 freeze runs (RP-031 and its supplement); "designed to run on one Windows
  host"; "added after their parent line or the registered study started, and the key rule changed during the window".
- G-1 and G-2: the only cross-build comparisons are those a lane's protocol defines, reported as cross-build contrasts.
- X-2: the shared ITT sentence ("No value is imputed. The one exception ...") added.
- Section 6 of the check: the closeouts' listing of operational pauses and reboot-cancelled cells, stated as a rule.

## Consistency fixes round 2 (2026-12-11)

From the "Re-check" section of `docs/lab/paper/v2/rc1-sections-consistency-check.md`; outcome blind, wording only.

- R-N1 and R-N7: the restated pause and rerun rule in the report list and the copy of the ITT sentence replaced by
  pointers to the single source, `docs/lab/paper/v2/rc1-operational-rules.md` (§1, §2, §5 and §7).
- R-N3: the cited plans define RR-1's pooled T1 + RR-1 view and P3's pooled view, so "pools no rate across lanes"
  now names them beside the O + P2 row, with the Methods sections that cite the plans.
