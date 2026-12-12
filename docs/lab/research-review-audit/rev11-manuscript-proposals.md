# REV-11: proposed manuscript wording for the limitations register (closeout update)

Research, 2026-12-09, late evening. Proposals only: `docs/lab/paper/manuscript.md` is not edited here. Each proposal
names the limitation ids of [rev11-limitations-register.md](rev11-limitations-register.md) (section "Closeout
update", tables U1 and U2) that it covers.

Rules:
- Line numbers are those of `manuscript.md` at 084b19890 (unchanged at e1a3f60dc). The file is being edited by other
  REV items tonight, so search for the quoted old text, not the line. The manuscript uses CRLF line endings; keep
  them.
- No proposal states or predicts an RC1 outcome. Text marked **[confirm]** names a fact that a fill-sheet field must
  confirm before the text goes in (fill sheets section 6). If the field says otherwise, the sentence is changed to
  match the field, or dropped.
- Where another REV item already wrote the wording, the proposal points to it and adds nothing.
- Plain short sentences. No holdout custody events are described.

Index:

| P | Covers | Place in the manuscript | Needs RC1 output |
|---|---|---|---|
| P01 | L01 | Section 8.2, new item after 17 | no |
| P02 | L03 | Reproducibility statement, first paragraph | no |
| P03 | not used (L06 is stated: MS:187-189) | - | - |
| P04 | L08 | Section 8.2, item 15 | no (rev09-manuscript-proposals.md, P1) |
| P05 | L09 | Section 8.1, "Simulated reviews" | no |
| P06 | L10 | Section 8.1, "Construct validity" | no |
| P07 | L13 | Section 3.1 (Figure 2) | no (rev16-pipeline-diagram.md, section 5) |
| P08 | L16 | Section 5.2 | no (tr-x2-hashscope-proposals.md, P1) |
| P09 | L17 | Reproducibility statement | no (tr-x2-hashscope-proposals.md, P2) |
| P10 | L23-L40, X4 | Section 6.1 and Slots D, E, H | the slot values |
| P11 | L41, L42, L43 | Section 4.2, after Slot B | confirm |
| P12 | L44, L45 | Table 11; Section 4.5; Slot F; Section 8.2 item 17 | confirm |
| P13 | L46 | Slot G | confirm |
| P14 | L47 | Section 4.5, item 37 | confirm |
| P15 | L48, X7 | Slot C | confirm |
| P16 | L49 | Section 4.2, after Slot B | no |
| P17 | L50 | Section 4.5 | no |
| P18 | L58, L59 | Reproducibility statement, "Planned reproduction order" | no |
| P19 | X3 | Reproducibility statement, "Planned reproduction order" | no |
| P20 | X11 | Section 6.1 | no |
| P21 | X12 | Section 6.1 | no |
| P22 | not used (X4 is in P10) | - | - |
| P23 | L65 | Section 10.3 | no |
| P24 | L68 | Section 10.3 | no |
| P25 | L69 | Reproducibility statement, first paragraph | no |

## P01. Section 8.2: the scope of the literature audit (L01)

After item 17 (MS:1103-1106) and before the Slot J item (MS:1107), insert a new item. Slot J becomes item 19.

> 18. **Literature audit scope.** The audit read every counted link and every contrary entry at its cited source.
>    It did not read all 547 files of the paper folder or all 807 cached PDFs in full. The owner has not yet
>    accepted this narrower scope.

Drop the last sentence once the owner answers (rev18 section 14, item 5).

## P02. Reproducibility statement: the empty cached PDF (L03)

In the first paragraph, after "...the artifact gaps and the licence classes." (MS:1256), add:

> One file in the private backup copy of the PDF cache is empty and is to be replaced by the owner; the audit located
> the source of every counted link in the hashed working cache.

## P04. Section 8.2, item 15: counting rule, bounds and unreviewed links (L08)

Use [rev09-manuscript-proposals.md](rev09-manuscript-proposals.md), P1. Nothing is added here.

## P05. Section 8.1, "Simulated reviews": the older audit counts (L09)

At the end of the "Simulated reviews" paragraph (MS:1060), add:

> The final audit (`paper/final-audit.md`) keeps its counts as written on its date; they were not regenerated for
> this version.

## P06. Section 8.1, "Construct validity": RC1 evaluators (L10)

At the end of the "Construct validity" paragraph (MS:1037-1042), add:

> In the RC1 runs, each evaluator is product code or a label from construction, unless an entry names separate
> project code. No independent oracle, treatment-fidelity check or negative control was added beyond those
> registered. The four validity predicates and the empty-plan control that a later study would need were not run.

## P07. Pipeline figure with units at every boundary (L13)

Use [rev16-pipeline-diagram.md](rev16-pipeline-diagram.md), section 5 (proposed Figure 2). Nothing is added here.

## P08 and P09. X2 registration note and hash scope (L16, L17)

Use [tr-x2-hashscope-proposals.md](tr-x2-hashscope-proposals.md), P1 (Section 5.2) and P2 (reproducibility
statement, Table T12). Nothing is added here.

## P10. Section 6: the entry-level caveats (L23-L40, X4)

**(a) Section 6.1.** After "...(technical report Section 7.2)." (MS:828), add:

> Each row in Slots D-H carries the measurement caveats fixed for its entry before the runs, whatever the result.

**(b) The rows.** The wording for each row already exists, written before the runs: the "Disclosures (pre-run)"
sentence of the entry's sheet in [rev11-fill-sheets.md](rev11-fill-sheets.md), section 2. It goes beside the slot
value. Nothing new is written here.

| Id | Entry | Sheet sentence | Slot |
|---|---|---|---|
| L23 | E02 | E02 Disclosures | E |
| L24 | E03 | E03 Disclosures | E |
| L25 | E04, E32 | E04 and E32 Disclosures (Table 11 items 27-29 already state the pre-run looks and part 2) | E; H for E32 part 2 |
| L26 | E05, E06, E08 | E05, E06, E08 Disclosures (E06 includes the runner slowdown, X4) | E |
| L27 | E10 | E10 Disclosures and interpretation guard | E |
| L28 | E15 | E15 Disclosures and interpretation guard | D |
| L29 | E17 | E17 Disclosures | E |
| L30 | E29 | E29 Disclosures; the template's "fewer than 5 non-zero pairs" clause; the runner slowdown (X4) | E |
| L31 | E31 | E31 Disclosures (adds "Arms B and C are identical by construction", which MS:842-844 lacks) | E; H |
| L32 | E39 | E39 Disclosures | D |
| L33, L38 | E43, E63 | already stated (MS:844-845, MS:855); the sheet sentence confirms the status from the run list | H |
| L34 | E44 | E44 Disclosures | D |
| L35 | E47, E50 | E47 and E50 Disclosures | E |
| L36 | E51, E52 | E51 and E52 Disclosures | D, E |
| L37 | E59 | E59 Disclosures and interpretation guard | E |
| L39 | E64 | E64 Disclosures | D |
| L40 | E26 | E26 Disclosures | D |

## P11. Section 4.2: execution root, record bytes and refused attempts (L41, L42, L43)

After the Slot B placeholder (MS:436-437), outside the brackets, add a paragraph. It restates research's disclosure
lines 2, 3 and 5 (rc1-disclosure-register.md:414-417, :436-442, :447-452).

> **Execution root.** The frozen runner reads the freeze record from its root folder and refuses a root with
> uncommitted files. The record exists only in the freeze-record commit 3b30d4a9b, whose parent is 3190b5597 and
> which adds three record files and no build input. The offline entries therefore ran from a detached worktree at
> 3b30d4a9b, and their manifests record that commit **[confirm: section 6.1, root_head]**. The bin-root was reached
> through a directory junction to the frozen folder, with its bytes checked against manifest cddd8b152. The pre-run
> environment compare ran at a 3190b5597 root, because that check refuses any other commit. In the run worktree the
> record is checked out with CRLF line endings; the runner reads it only as parsed JSON, and the environment compare
> hashed the committed LF bytes. Both hashes are logged before every entry. This is a gap in the registration: the
> operator contract asks for a root at the freeze commit, which the frozen runner cannot accept. Eight entries (E03,
> E04, E08, E15, E17, E31, E32 and E52) were first refused before execution because the build record did not resolve
> from that root; nothing ran, no value exists, and each entry then ran in a new folder. E15 was refused twice, the
> second time for uncommitted files **[confirm: section 6.1, first-attempt folders and codes]**. The operator log first
> recorded the refusals as exit code 0; a correction line records each from the run summary.

## P12. Item 42: corpus entries run without the regenerated corpus (L44, L45)

**(a) Table 11.** After the row for item 36 (MS:878), add:

> | 42 | The frozen build has no route to the regenerated corpus, so E02, E04, E07, E13, E29, E44, E48, E56, E57, E58 and E59 ran as frozen. Their recorded-corpus parts are reported as not estimable with a coverage table (E13, E56, E57 and E58 as a whole), and E48's stored arm was not runnable. Item 23's plan to run them on the regenerated corpus was not met in RC1 | the 11 entries; SLOT F; SLOT H |

**(b) Table 11, row 23 (MS:866).** At the end of the "What must be said" cell, add: "; under item 42, no RC1 entry
read it".

**(c) Section 4.5.** Change the heading "**Summary of items 26-40.**" (MS:471) to "**Summary of items 26-42.**". At
the end of the paragraph (after MS:483), add: "Item 42: the eleven entries that read the recorded corpus ran as frozen,
without the regenerated corpus (Table 11)." (P17 adds item 41.)

**(d) Slot F (MS:848-851).** At the end of the bullet, outside the brackets, add:

> Item 42 records that E56, E57 and E58 cannot read their recorded corpus on the frozen build. Each status is taken
> from the result file, and an entry that is not estimable is reported in SLOT H **[confirm: fill sheets 6.2]**.

**(e) Section 8.2, item 17 (MS:1103-1106).** At the end of its last sentence, add: "; the RC1 runs did not use it
(deviation 42)". If rev04-manuscript-proposals.md M4 replaces item 17 first, add the clause to M4's last sentence.

## P13. Slot G: binary provenance of the paid lines (L46)

At the end of the Slot G bullet (MS:852-853), outside the brackets, add (research's disclosure lines 1 and 2,
rc1-disclosure-register.md:386-395):

> RP-031 stages 1 and 2 recorded no per-invocation binary hash. Their binary provenance rests on the runner's fixed
> bin-root path and on bin-root checks against manifest cddd8b152 before, during and after the paid lines **[confirm:
> fill sheets 6.4, stage 2 close re-hash]**. From R-1, every paid block and offline entry ran through wrappers that
> hash the executable before each call and refuse on a mismatch **[confirm: fill sheets 6.1 and 6.5]**.

## P14. Section 4.5: the reserve build (L47)

In the "Summary of items 26-..." paragraph (MS:479-481), replace "37 (the MIDI-lane reallocation, not evidence)" with:

> 37 (the MIDI-lane reallocation, not evidence; the 100 USD reserve was spent for the MIDI lane only, on a separately
> built unfrozen build, 102204dcb, which no RC1 entry used, and every RC1 operator line records a binary hash that
> matches the frozen manifest **[confirm: fill sheets 6.6]**)

## P15. Slot C: execution order and the quiet window (L48, X7)

At the end of the Slot C bullet (MS:832-833), outside the brackets, add (research's grouping ruling,
rc1-disclosure-register.md:299-324):

> The 35 offline entries outside the quiet window ran in matrix order beside paid lines; each operator line names the
> concurrent paid line and the active agent count. E06, E29, E41, E46 and E49 then ran one after another in one quiet
> window, with no paid line, gate, build or agent, not in matrix order. The order changed execution timing only;
> inputs, binaries and parameters were unchanged **[confirm: fill sheets 6.1, quiet window intact]**. E41 and E49
> have no run-time limit option on the frozen build. Each bounds a call with its analysis timeout of 3600 s and
> records a slow call as an exclusion.

## P16. Section 4.2: the MG-769 record (L49)

After the P11 paragraph, add:

> The pass record of the freeze feature was reopened and re-recorded the same evening, as a correction of the ledger
> only. No frozen input, binary or registration changed.

## P17. Section 4.5: item 41 (L50)

At the end of the "Summary of items 26-42" paragraph, before the item 42 sentence of P12 (c), add:

> Item 41 lets the next engineering round merge into the main branch once research rules that the last evidence line
> has ended, while the MIDI lane still runs. Evidence and reproduction use only the frozen commit, its binaries and
> the stored outputs.

## P18. Reproducibility statement: what no step can reproduce (L58, L59)

At the end of the "Planned reproduction order" paragraph, after "(item 11)." (MS:1269), add:

> Some things no step can reproduce. Paid model calls are recomputed from the stored logs, plans and songs, never
> sent again. Wall times are reported, never compared. The disclosed pre-run looks at registered material
> (deviation items 27, 28, 30 and 31) and the seed overlap of item 26 stay. E26 is not re-executed on Linux or
> macOS, because its arms need the registered Windows pipeline; it is recomputed there. On those legs, a call that
> hits an analysis timeout the record did not hit counts as a mismatch and is not rerun. The frozen build stores no
> field for the 600 s request timeout, so that part of the paid provenance check rests on the run notes.

## P19. Reproducibility statement: the build is not byte-reproducible (X3)

At the start of the "Planned reproduction order" paragraph (MS:1258), before "The owner fixed the order...", add:

> The RC1 build is not byte-reproducible: a rebuild of the same commit gave different bytes for 7 of 8 tool binaries.
> The frozen bin-root bytes (manifest cddd8b152, 46 files) are the only exact identity of what ran.

## P20. Section 6.1: call provenance (X11)

After the P10 (a) sentence, add:

> An offline result is used only after a per-run check that every recorded call names its registered configuration
> and program. This check stands in for a missing mutation test; it is not one.

## P21. Section 6.1: values at a threshold (X12)

After the P20 sentence, add:

> A p value or interval end that falls at a decision threshold is reported as such, with a higher-precision value
> beside it.

## P23. Section 10.3: no user-written themes (L65)

After "Results will hold for this list of research-written briefs only." (MS:1203), add:

> No main-list brief carries a user-written theme: every pitched track takes its melody from an engine, so the study
> does not cover edits to themes a person wrote.

## P24. Section 10.3: briefs re-checked after Round 8 (L68)

After the P23 sentence, add:

> The briefs are written before the next engineering round changes the engine. They are re-checked on its qualified
> release, and a brief that then fails is dropped in list order and never replaced, so n can shrink.

## P25. Reproducibility statement: records after the documentation cut (L69)

After the P02 sentence, add:

> The review and audit records cited here are named by commit. The planned documentation cut may remove them from
> the working tree; Git keeps them.

## Counts

23 proposals in use (P01, P02, P04-P21, P23-P25). 19 carry their own wording (P10 also points to the fill-sheet
sentences); 4 point to wording another REV item wrote (P04, P07, P08, P09). 5 carry a **[confirm]** mark (P11, P12,
P13, P14, P15), and P10's rows need the slot values. Together they cover the 43 limitations that the register marks
"Proposed".
