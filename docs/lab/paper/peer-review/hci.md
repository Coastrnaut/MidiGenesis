# RP-179 referee report: HCI and co-creativity (field `hci`)

## Reviewer and venue lens

A referee for CHI, ACM Creativity and Cognition, NIME or IUI who works on human-AI music co-creation and creativity
support tools. This simulated review is part of RP-179 (task T008). It reads the claims below for what such a referee
would object to. Measured results are those of the pinned build f30c9b8d.

## Claims covered

C04, C07, C08, C09, C15, C17, C18, C19 (outline `assertionoutline.md`, claim files `lit/CXX.json`, manuscript Abstract,
Sec 1-3, 5.4, 7-9 and Appendix C).

## Summary

Read as an HCI or co-creativity submission, the paper is careful. It says that no listening, rating or usability data
exist (Sec 8 item 8) and that every human-facing property is untested (Limitations item 8). The eight claims I cover
are narrowed to properties of the substrate (state preservation, checkability, exportability, persistence,
auditability), not to benefits for musicians. Most of my objections are about wording that still invites a
user-benefit reading, and about a related-work gap. The manuscript cites none of the human-AI music co-creation and
creativity-support literature. Yet three such works (AI Chains, the AI Song Contest, Cococo) are counted links in
`lit/C04.json`, and Towards Creative Version Control is a C09-R3 contrary entry.

Two wording problems matter beyond my field:
- C07's claim lists "typed region-scoped edits" among the workspace-enforced contracts. Sec 3.6 says a workspace edit
  supplies a whole replacement score, and that section locks guard only section metadata.
- C08's headline word "Editable" implies a musician's workflow (opening the file in a DAW or notation editor). No
  experiment tested that.

There is also good news for the design. HCI work I read gives the plan-first design a stronger rationale than the
paper uses. In a randomized study, a visible intermediate representation raised perceived control (Wu et al. 2026,
N = 188). It did not make the task easier, and ownership behaves as a separate construct that varied widely between
people (Wang and Pushkarna 2026, N = 8).

## Strengths

- The scope is stated plainly and repeatedly: no user study, no quality claim, every human-facing property untested
  (Abstract; Sec 1; Sec 8; Sec 9).
- Locks, stale checks and branches are claimed only as state-preservation and isolation properties, not as user
  control or agency. Their costs are conceded: false refusals (SeraEdit, 34 of 110 tasks) and groupware abort costs
  (Ellis and Gibbs).
- C17 and C18 are narrowed to "targets that can be checked". C18 states that no album plan has been run.
- C19 separates an auditable process record from originality and lawful use. It concedes that training-data material
  is not traced, which is the provenance question musicians themselves raise (Herington et al. 2026).
- The paper makes no accessibility claims for the studio or the piano roll, so it avoids a claim it could not test.

## Major objections

**hci-01 (Sec 2 related work; C04, C07, C09, C17; framing; answer_insufficient).**
- Problem: the paper is positioned only against LLM music systems, agent frameworks and transaction work. Its design
  language invites a reader to infer benefits for control, agency and ownership. Examples: one workspace guards every
  change "whether it comes from a person, a script or a model"; locks are "shared by every actor"; there are guided
  and collaborative modes.
- Why it matters in my field: HCI measures those benefits as user-facing outcomes. Across 173 evaluations of
  creativity support tools, about 90% measured user experience and 54% artefact quality, and no validated measure of
  perceived ownership or agency emerged (Cox et al. 2025, read in full).
- Why the existing answer is not enough: Sec 8 item 8 states that no human evaluation exists, but stating an absence
  does not position the work in the field.
- Proposed answer (narrow): add a short "Human-AI co-creation" paragraph covering:
  - Cococo: steering tools raised novices' ratings of controllability (5.9 vs 3.5) and ownership (5.2 vs 3.8).
  - Wu et al. 2026: a visible intermediate raised perceived control but not ease of use.
  - Sterman et al. 2022: creative practitioners keep versions as a palette rather than one main line.
  - MusiChat (see hci-10).
  The paragraph should end by saying that none of these effects is tested for MidiGenesis.

**hci-02 (C07 claim sentence, C07-R4; overclaim; answer_insufficient).**
- Problem: the C07 claim lists "typed region-scoped edits" as a workspace-enforced contract. The manuscript says
  otherwise:
  - Sec 3.6: "An edit supplies a whole replacement score; no operation names a track or note by reference".
  - Sec 3.6: section locks guard only metadata, so a whole-score edit to a locked section's notes passed.
  - Sec 5.4: "the lock is a flag inside the submitted score".
- C07-R4 already concedes that region scope holds only for MGL plan operations and, at commit, only for locked units.
  The claim sentence does not reflect that.
- Why it matters in my field: "my unselected material stays untouched when the AI edits" is the property a musician
  would care about most. At the pinned build, the workspace does not enforce it for any actor.
- Proposed answer (narrow): "Workspace-enforced edit contracts (a base-revision check, all-or-nothing commit and
  commit-time lock checks on tracks), together with region-scoped operations in the MGL plan language, ... Workspace
  edits are whole-score replacements at the pinned build, so material outside a target is protected at commit only
  where it is locked."

**hci-03 (C08 headline "Editable", C08-R1; construct validity; answer_insufficient).**
- Problem: for musicians, "editable" is a workflow property: the file opens in their DAW or notation editor with the
  tempo map, key, track names and notes they expect. No export was opened in any such program.
- The MusicXML export silently drops exactly what a musician would notice on import: tempo changes after the first
  tick, key changes, differing durations within one chord, and duplicate pitches (Sec 3.8).
- Evidence: a workflow-based evaluation of eight open music generation systems scored DAW integration and generation
  control at only 1-3 of 5, even for systems whose MIDI went into Ableton Live (Dadman et al. 2025; one evaluator,
  preprint).
- Proposed answer: narrow "Editable" to "Symbolic outputs in standard formats", and state that continuing the work in
  a DAW or notation editor was not tested. Alternatively, defend the word by running a scripted import into two named
  programs and listing the differences.

## Minor objections

- **hci-04 (C07-R3, C09-R3; already_answered; concede).** Whether locks, refusals and draft branches help or hinder
  people is untested, and the HCI evidence cuts both ways:
  - System aborts of user actions are costly in groupware (Ellis and Gibbs, already a contrary entry).
  - In Cococo, both arms had region-scoped regeneration (the infill mask), so that tool's effect on control was not
    isolated.
  - Practitioners use versions as a palette (Sterman et al.).
  - Branching helped designers revisit earlier decisions (DesignTrace 2026; abstract only).
  Proposed answer: add one limitation sentence to C07 and C09.
- **hci-05 (C17-R1, C04-R2; new; defend).** This is supporting evidence the paper misses:
  - A staged intermediate raised perceived control (t(186) = 2.74, p = .007, d = 0.40) but not ease of use (Wu et al.
    2026, preprint).
  - Pre-generation controls gave positive agency, while ownership split participants down the middle (Wang and
    Pushkarna 2026, N = 8, one arm).
  Proposed answer: add to Appendix C.1 as design rationale only, noting that control and ownership are separate
  constructs.
- **hci-06 (C04-R1; answer_insufficient; narrow).** AI Chains, the AI Song Contest and Cococo show people steering
  decomposed steps, not LLM role prompts partitioning work among agents. Proposed answer: keep them as context and do
  not count them as links for an agent-coordination reason.
- **hci-07 (C18, C18-R3; answer_insufficient; narrow).** The claim names "user-chosen order profiles", but the
  post-pin layer checks one fixed template, classic-v1. That template requires neighbouring tracks to differ, which
  C18-R3 itself calls unvalidated. Proposed answer: say whether the check is advisory, and call the template a
  convention.
- **hci-08 (C19-R1; already_answered; narrow).** "Auditable" needs an auditor. The record serves the person using
  MidiGenesis, not rights holders. Musicians ask how to trace their work in training data (43 interviews, Herington et
  al. 2026), and a user-facing training-data attribution tool exists for music (AI-tribution, AIES 2026; abstract
  only).
- **hci-09 (C15; new; narrow).** In HCI, "controllable" means user controllability, a rated construct. C15 means that
  the measures can be steered by explicit parameters. Proposed answer: write "steerable by explicit parameters", not
  "controllable".
- **hci-10 (Sec 2 / Table 1, C07-R4, C17; new; defend).** MusiChat (Liao et al. 2026, preprint) is close to
  MidiGenesis and missing from the comparison:
  - It combines LLM routing with a deterministic symbolic realizer and edits the piece in place, preserving structure.
  - Feature-editing accuracy was 95.31% over 64 single-turn edits and 100% over 36 multi-turn edits.
  - In a 35-participant listener survey the deterministic realizer had the highest mean opinion score, but pairwise
    differences between realizers straddled zero.
  Proposed answer: add MusiChat to Table 1 and Appendix D after checking its version of record.

## Questions to the authors

1. Who can set and clear a lock, and is clearing one a guarded, attributed commit? Can a whole-score proposal remove
   the lock flag (Sec 5.4) and then change the unit in a later commit?
2. Is any workspace operation region-scoped (naming a track, bar range or note)? If not, which part of C07's
   "typed region-scoped edits" does the workspace enforce?
3. Has any export been opened in a DAW or notation editor, and were the visible differences listed?
4. When a stale or locked proposal is refused in the studio, what does the person see? Can they recover the refused
   content, for example by rebasing it or keeping it as a draft?
5. Is the classic-v1 album arc check advisory or blocking, and can the user change it?
6. Which venue is intended? At CHI or C&C the lack of any user evaluation puts the paper out of scope. At NIME or IUI a
   systems or demo framing could work if the related work covers co-creation tools.

## Grade proposals

Grades use the A-D rubric in the spec Clarifications.

| Claim | Grade | Reason |
|---|---|---|
| C04 | C | The human-steering links show user controllability of decomposed steps, not agent role partition; the claim is a hypothesis to test, as it says |
| C07 | C | Preservation is a design property with indirect support and conceded costs; the claim sentence overstates region scope (hci-02) |
| C08 | C | Interchange holds only for named tools; "Editable" is untested (hci-03) |
| C09 | C | Explicitly design rationale; practitioners use versions as a palette |
| C15 | B | Direct evidence that the measures can be steered and checked; only the word "controllable" needs narrowing |
| C17 | C | Checkable targets only; the HCI support for legible plans is unused, and benefit for briefs is untested |
| C18 | C | Every constraint is a design setting; one fixed template is checked instead of user-chosen profiles |
| C19 | C | The process record is auditable by its user; it does not address training-data provenance (conceded) |

## Recommendation

**Major revision.** At an HCI venue, the paper would need the co-creation positioning of hci-01 and the wording fixes
of hci-02 and hci-03. Without any user evaluation, a full-paper track at CHI or C&C would most likely judge it out of
scope. A systems or demo track (NIME, IUI) is plausible.

## Search record

- **Tool and spend:** all OpenAlex calls went through `tools/oa.py --who hci`. Calls logged for hci: 32 (21 free
  lookups, 7 cites pages, 4 keyword searches). Spend for hci: 0.0047 USD (`oa.py budget`). Daily key budget left at
  the end: 0.1824 USD. No refusals.
- **Wasted calls:** 4 cites calls were charged but their output was lost to a console encoding error. I re-ran them
  with `python -I -X utf8`.
- **Chase seeds (cites, newest first):**
  - Cococo (W3031000691, 404 citing works, page 1): gave Wu et al. 2026, Wang and Pushkarna 2026 and AI-tribution.
  - SHARP (W4399917737, 15 citing works): gave DesignTrace, Tracing Creativity and Beyond Productivity.
  - MOODS (W1991893750, 39 citing works): gave the First Monday ethnography.
- **Keyword searches (4):**
  - "version control creative work": gave Sterman et al. 2022 and Reframe.
  - "music creators perceptions generative AI ownership agency": nothing new beyond Cococo.
  - "large language model music co-creation user study control": gave MusiChat.
  - "music producers AI tools workflow DAW interview study": gave Dadman et al. 2025 and Herington et al. 2026.
- **Read in full (pdftotext):**
  - arXiv 2507.01022, 2611.19203, 2611.21405, 2505.01601 (Beyond Productivity) and 2607.24873.
  - Herington et al. (Springer open access).
  - The First Monday ethnography.
  - Cococo (author copy cached at `out/paper-cache`).
  - Downloads are in `out/rp179/hci/`.
- **Not read in full:** the ACM DL and AAAI OJS pages returned bot checks, which I did not bypass. These candidates
  are listed as abstract_only and support no finding: Sterman et al. 2022 (already read by the project as a C09-R3
  contrary), DesignTrace (CHI 2026), Tracing Creativity (CHI 2026) and AI-tribution (AIES 2026). Reframe (C&C 2026)
  was seen as an abstract only and not listed.
