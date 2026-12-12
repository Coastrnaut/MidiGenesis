# REV-16: new text blocks for the manuscript

Research, 2026-12-09 (EST). Draft text only. This file edits nothing else. It holds the four new blocks that the
REV-16 split adds to `docs/lab/paper/manuscript.md`, as listed in [rev16-split-map.md](rev16-split-map.md) (section 3,
"new" rows) and [rev06-16-internal-paper-plan.md](rev06-16-internal-paper-plan.md) (sections 2.1, 2.4, 4 and 5).

Rules used for every block:

- Section numbers are the manuscript numbers **after** the split (split map section 5.1). "Section N" is the
  manuscript; "technical report Section N" is `docs/lab/paper/technical-report.md`. Sections 3.x, 5.1-5.12 and 9 keep
  their numbers; old Section 2.1-2.6 text is in technical report Sections 1.1-1.6; old Appendix A is technical report
  Section 4.
- Literature is cited author-year, as in the manuscript's References list. Every cited work is already in that list and
  in `docs/lab/paper/sources.json`.
- No RC1 outcome is stated or anticipated. No HTML comments, no `r6:` markers, no `[@key]` citations, and no line that
  starts with `#` inside the figure (drift test constraints, split map section 4.1).
- Anchors are given as quoted text, not line numbers, because the manuscript is being edited now.

Two reversible lead decisions:

1. The evidence-label table is **unnumbered**. It appears in Section 1, before the closest-work Table 1, and the split
   map numbers tables by order of appearance with Table 1 in Section 2. A number would shift every later table.
2. The plan's list of banned words is **not** reproduced in the manuscript text. Quoting it would put those words in the
   paper. The table keeps the per-label "Never" column, which uses none of them.

---

## Block (a): evidence-label table

**Destination.** Manuscript Section 1 (Introduction), split map section 3 row "Evidence-label table (plan 2.1)".

**Insertion anchor.** Insert after the paragraph that begins `**Status of results.**` and ends "Section 9 lists the
claims this report does not make." Insert before the paragraph that begins "This report covers a system and an offline
audit."

**Text to insert:**

---

**Evidence labels.** Every paragraph of this report carries one of six labels, written in the text ("Observed:",
"Product test:" and so on). The label says what kind of evidence stands behind the paragraph. The last column gives
one example from this report.

| Label | Meaning | Verbs used | Never used | Example in this report |
|---|---|---|---|---|
| **Observed** | A run record or log shows it happened, with a count and a denominator | ran, produced, refused, matched, failed | "shows that the design works" | All 183 accepted X8 plans realised byte-identically on rerun (Section 5.8) |
| **Product test** | A repository test, gate or by-construction check passes; the property holds by the code's design | passes, enforces, rejects by construction | "evidence of benefit" | The decompiler drops same-pitch overlapping notes with a counted warning (Section 3.2) |
| **Exploratory association** | A comparison, correlation or contrast in exploratory data, with an estimate and an interval | was associated with, differed by, was higher in this sample | confirms, proves, causes, improves; "significant" without "exploratory, unadjusted" or "Holm-adjusted, exploratory" | Post hoc, the offline parser produced the requested genre preset in 6 of 24 prose briefs and 24 of 24 structured briefs (Section 5.2) |
| **Literature** | Another work's finding, with its locator and whether it bears directly or by analogy | reports, found, in [setting] | "supports MidiGenesis", "shows our design works" | Constraint solvers satisfy textbook harmony rules in every solution, yet rule compliance is only syntactic (Pachet and Roy 2001; technical report Section 1.6) |
| **Post-hoc explanation** | A reason offered after the result was seen | may explain, is consistent with | "because" stated as fact | The parser's genre vocabulary may explain the X2 genre fallback (Section 5.2; Table 10) |
| **Untested hypothesis** | A claim that no run has tested | we expect, is untested, would be tested by | any result verb | That edits to other track-section cells leave a cell's random stream unchanged is untested (Section 3.2) |

Registered RC1 entries keep their registered names, such as "primary" and "family", as facts about the registration.
Their results are reported as exploratory associations only (Section 6).

---

## Block (b): Figure 1, system and evidence flow

**Destination.** Manuscript Section 3.1 (Architecture), split map section 2 row "3.1 Architecture: Figure 1 (new) goes
here".

**Insertion anchor.** Insert at the end of Section 3.1, after the paragraph that ends "and accepted changes are
committed as new revisions." Insert before the heading `### 3.2 The MGL plan language`.

**Text to insert:**

---

**Figure 1.** System and evidence flow at the pinned build. Left: the product's stages. Right: the experiments that
touch each stage.

```text
 PRODUCT STAGE                                             EVIDENCE IN THIS REPORT
 ------------------------------------------------------    -------------------------------------------
 Brief (prose, optional structured fields)                 X2: offline rule parser on 24 briefs
   |                                                           (Section 5.2)
   v
 Plan-prompt text
   |
   v
 Provider writes an MGL plan                               No experiment calls a model (Section 1).
 (Claude API or local Qwen on loopback;                    X8 replays 183 plans recorded earlier
  offline default, consent, spend caps)                        (Section 5.8)
   |
   v
 Validator: syntax, names, parameter ranges  <---------+   X8: recorded plans re-validated
   |                    |                              |
   | accepted           | rejected                     |
   |                    v                              |
   |           One repair turn (codes and locations) --+
   |                    |
   |                    | still rejected
   |                    v
   |           Refused (no silent offline fallback)
   v
 Seeded engines compile plan + seed                        X1: repeat runs; X3: two parameters;
   |                                                       X8: replay identity (Sections 5.1, 5.3, 5.8)
   v
 Song workspace: revisions, branches  <------------+
   |    commit checks: base revision, locks,       |      X4: stale, locked and invalid edits from
   |    validity                                   |          one command-line principal (Section 5.4)
   |                                               |
   |    Role tasks stage proposals ----------------+      Roles and tools: exploratory logs only
   |    (read, analyse, propose tools only)                   (Sections 3.5, 5.11)
   |
   +--> Decompile to MGL, then compile again ............  X5, X8: roundtrip (Sections 5.5, 5.8)
   |
   +--> Export: MIDI, MusicXML, bundle (`reproduce`)       No export opened in a DAW (Section 3.8)
   |
   +--> Metrics and Pareto ranking (diagnostics)           X6: metric behaviour; X7: ranking
                                                               (Sections 5.6, 5.7)

 RC1 exploratory runs on the candidate build: Section 6 (slots only until the runs end).
```

*Caption.* A brief becomes plan-prompt text, and the selected provider writes an MGL plan (Sections 3.1, 3.4). The
validator checks syntax, name resolution and parameter ranges; a rejected plan gets one repair turn and is then refused,
with no silent offline fallback (Sections 3.1, 3.2). Seeded engines compile an accepted plan (Section 3.3). The song
workspace is the single authority for the score: role tasks stage proposals, and a commit is refused on a stale base
revision or a locked item (Sections 3.5, 3.6). The decompile branch is the roundtrip back to MGL, which
serialises the notes, not the model's plan (Sections 1, 5.5). The right column names the experiment that tested each
stage; no experiment here calls a language model, and X8 replays plans recorded on an earlier build (Sections 1, 5.8).
Metrics are diagnostics, not measures of musical value (Section 3.7).

---

## Block (c): Table 2, acceptance flow of a proposed edit

**Destination.** Manuscript Section 3.9, split map section 2 row "3.9 Not implemented: Table 2 (acceptance flow, new)
goes before it". The old Table 2 (status summary) becomes Table 3 (split map section 5.2, line 353 row).

**Insertion anchor.** In Section 3.9, insert after the paragraph that ends "no command-line entry point to the
reference-overlap screening that exists in the core." Insert before the caption line that begins `**Table 2.** Status
summary` (renumbered `**Table 3.**` in the split).

**Text to insert:**

---

Table 2 follows one proposed change from brief to committed revision. Each row names the check, what happens on
failure, the status word of this section and the limits stated above. Status words are those defined at the start of
Section 3.

**Table 2.** Acceptance flow of a proposed edit at the pinned build (`f30c9b8d`).

| Step | What enters and what is checked | On failure | Status | Limits | Sources |
|---|---|---|---|---|---|
| 1. Brief | A brief in prose, optionally with structured fields, is turned into plan-prompt text. Offline, a rule parser maps the brief's fields and genre name to a preset. | An unrecognised genre name fell back to the default preset without notice (18 of 23 non-default names in X2). | implemented, tested-X2 (offline parser only) | At the pin, an accepted plan's TEMPO and METER replaced the brief's without comparison; nothing checks the plan's stated key, tempo or metre against the brief. | Sections 1, 3.1, 5.2; technical report Sections 2.1, 4 |
| 2. Plan | The selected provider writes an MGL plan: Claude through its official API, or a local Qwen model on the loopback interface. Before a request: offline default, recorded consent, host allowlist, caps on reserved spend. | No automatic resend by the application of a request whose outcome is uncertain; no silent switch between remote providers. | implemented, tested-repo, observed | Model versions are recorded, not pinned. Tool results were not redacted. No traffic capture, so no privacy guarantee. | Sections 3.1, 3.4; technical report Section 2.4 |
| 3. Validators | Syntax, name resolution and parameter ranges. Parameters are reals with ranges, not types. An accepted plan is then compiled by seeded engines. | One repair turn that sends diagnostic codes and locations, then refusal, with no silent offline fallback. An engine precondition can still fail at compile (diagnostic P019). | implemented, tested-repo, tested-X1, tested-X8 | An integer parameter such as PARAM density is truncated. "Validated" is not "realised": 79 of 183 replayed plans held constructs that the compiler validates but does not generate. | Sections 3.1, 3.2, 3.3, 5.8 |
| 4. Locks | A role task's change is staged as a proposal; role tools only read, analyse or propose. At commit, locks are checked on tracks, notes, chords, section records and bar-range regions. | Refused with `ws.service.locked` (exit code 7 on the workspace command line). | implemented, tested-repo, tested-X4 (locked tracks, one command-line principal) | Locks bind roles, not authenticated callers; the command line and the GUI act as the person. Section locks guarded only section metadata. X4 had no AI actor. | Sections 3.5, 3.6, 5.4; technical report Section 2.6 |
| 5. Approval | Only the person may change a lock. Agents work on draft branches; promotion to a branch that has moved uses a three-way merge. | A proposal that is not accepted is not committed; a refused proposal is never applied to the committed store. | implemented, tested-repo | No experiment here measured approval or promotion. The three-way merge under interleaved editing is untested. False refusals of valid proposals were not measured. | Sections 3.5, 3.6, 5.4; technical report Section 3.4 |
| 6. Commit | The edit supplies a whole replacement score and names a base revision. The commit is atomic and validated, and the base is compared with the whole branch head. An accepted commit becomes a new revision. | Refused with `ws.service.stale` for an older base revision (exit code 7); invalid content is refused by range or id checks. | implemented, tested-repo, tested-X4 | No operation names a track or note by reference. In X4, each stale edit also reverted every intervening commit, so any check would refuse it. Atomic commit holds only where the storage stack behaves as assumed. | Sections 3.6, 5.4; technical report Sections 2.6, 3.4 |

Export and metrics act on committed revisions and are not part of the acceptance flow (Sections 3.7, 3.8).

---

## Block (d): short prior-art paragraph for Section 2

**Destination.** Manuscript Section 2 (Related work), split map section 3 row "Short named-prior-art paragraph
(M6(GPT)3, SeraEdit, ComposerX, MuseCoco, StruSpec)".

**Insertion anchor.** Insert after the intro paragraph of Section 2, the one that ends "its MIDI and MusicXML exports
are the only bridge, and none was opened in a DAW (Section 3.8)." Insert before the caption line that begins
`**Table 1.** Closest-work comparison, condensed`. (In the split, that intro's pointer "Appendix D gives the full
comparison" becomes "technical report Section 1 gives the full comparison", split map section 5.2, line 122 row.)

**Text to insert:**

---

**Named prior art.** Each part of the MidiGenesis design has a close precedent among the sixteen systems compared
(Table 1; technical report Section 1). In M6(GPT)3, an LLM writes a JSON song template that a genetic algorithm,
Markov chains and rules expand into a multitrack MIDI song. Its engines are randomised, and no seed or replay test is
reported (Poćwiardowski et al. 2025). It is the same architecture class as MGL compiled by engines (technical report
Section 1.1). In SeraEdit, an LLM writes JSON patches that deterministic operations apply to a MusicXML score. Each
patch is bound to a fingerprint of its source and refused on a mismatch (Gao 2026, read from the R1 manuscript;
technical report Section 1.3). In ComposerX, role agents write every note in ABC notation (Deng et al. 2024). In
MuseCoco, a BERT model, not an LLM, predicts musical attributes, and a trained transformer writes the notes (Lu et al.
2023). In StruSpec, an LLM writes programs in a bounded, deterministic subset of the Strudel live-coding language,
checked against verifier contracts. Of 4,000 generations, 81.03% compiled and 15.98% met every hard constraint, so
admission is not correctness (Ding 2026; technical report Section 1.1). Against these works the remaining difference
is narrow. A general-purpose LLM writes a plan in a schema- and range-validated language, seeded engines write the
notes, and the realisation is replayed (Section 1, contribution 4). We did not find that combination among the sixteen
systems compared. That does not mean it was not done elsewhere. No matched comparison with any of these systems was
run (technical report Section 1).
