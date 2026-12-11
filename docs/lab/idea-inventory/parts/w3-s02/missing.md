# Missing and partly done ideas: part w3-s02

Pin f91f77541. Slice 02 of the research-review-audit agents-1210b folder. Status evidence is in ideas.tsv. Funding and spend proposals are excluded by the receipts addendum.

## Workflow: generate

- R-IDEA-10202 (missing): Move the MGL song inputs that tests hash-check (songs/, songs2/ and ep-pilot/ 20 MGL files read by the X1 census, the 27 E17 transition-variant plans with manifest.sha256, and the cycles/ discovery-lab briefs rerun by catalog.discovery_lab) byte-unchanged into tests/fixtures, so the regression inputs no longer live in research prose folders. At f91f77541 tests/fixtures/x1_census holds only hashes_v1.tsv and hashes_v2.tsv (git ls-tree); the MGL inputs still sit under docs/lab/songs*, ep-pilot and round6/e17-transition-variants. MG-1187 renames existing round fixture folders only; no id moves these inputs. Searched .autonomy/ledger.json for x1_census, e17-transition, discovery_lab, cycles/.
- R-IDEA-10206 (partly done): Add a "How to make the best MIDI files (exploratory)" section to the songwriter guide: effort and token settings, how to write the brief, what to do when a song stops at the plan step, tools vs plan only, what a song costs, how to check the result with guards plus listening, and DAW hand-off wording ("notes read back in REAPER", Ableton untested); every row labelled process evidence, design rule or open, and finalised after T1b/T2/RR/O report. Draft exists in b10 (this file); docs/lab/songwriter-guide.md at f91f77541 has no such section (git grep "best MIDI" no hit). No RP id names it; R19-27 (songwriter guide, blocked on O lane and O4) per b102 part 2:39.
- R-IDEA-10209 (partly done): Make the pre-send worst-case cost check closer to what a song really costs (the dry-run worst case was many times the actual per-song charge), so a musician's cap is not consumed or refused by an over-large bound; until then, show both the worst case and the typical cost. MG-1153 (pending) reports estimated bound vs billed from recorded usage only; MG-1079 (pending) covers durable reserve; no id tightens the bound itself.
- R-IDEA-10214 (partly done): Make the lead melody engines follow the chords by default: the lab sweep found most lead engines largely ignore the chords (chord-blind). MG-620 and MG-621 (pass) add an optional strong-beat chord snap and FOLLOW HARMONY; tests/core_standalone/chord_aware_engines_check.cpp:1-4 states default output must not change, so engines stay chord-blind by default.

## Workflow: other: documentation governance

- R-IDEA-10203 (missing): Repoint the Round 5 song-craft register (checked by CTest governance.round5_research) away from the 20 research paths it cites before any of them is merged or deleted, including engineering-plan.md which the earlier map missed. No ledger id or backlog row names the song-craft register repoint (searched mg.txt and backlog.md for song-craft, round5_research); MG-1125 covers retire waves generally.

## Workflow: recover

- R-IDEA-10208 (missing): Tell the musician what a failed song means and what to do: a plan that ran out of room will fail again at the same settings (shorten or split the brief or raise the plan limit), a brief that stopped twice should not be retried with new seeds, while a refused (invalid after repair) plan is worth one retry with a new seed; nothing is ever resent automatically. No ledger id or backlog row gives the user a per-stop-class recovery hint (searched mg.txt and backlog.md for plan stop advice, recovery hint, retry advice); MG-1128 adds a single stop code only; the hint exists only as draft guide text in b10.
- R-IDEA-10211 (partly done): Record in each finished song which extra setting it actually used (longer plan, a repair turn, more role turns), so guide advice can be based on what helped rather than on guesses. MG-1134 (pending) aligns fullsong result.json with aisong fields and a checkpoint settings line; no field names per-song use of repair or extra turns (searched mg.txt for repair used, turns used)
- R-IDEA-10226 (missing): Fix the repair-turn payload: the repair request includes the previous answer verbatim (or excludes it), the same in both arms, decided before the seal. No code or id found: git grep "previous answer", previous_answer in src/ include/ at f91f77541: no hit; MG-1144 scope names the shared validator, not the repair payload.
- R-IDEA-10236 (missing): When a song must halt (a terminal stop), mark every remaining window not_attempted and stop the whole song cleanly, with ctest cases H1-H5. No ledger id or code names not_attempted windows or a whole-song halt (searched .autonomy/ledger.json text for not_attempted, halt whole; reported FAIL in the engineering F0 matrix per b103 part 2:57).
- R-IDEA-10237 (partly done): Pin the model id and dated snapshot in a run's protocol and have the driver refuse to send when the provider's model id changes (alias move or deprecation), never substituting another model; finished pairs are kept and the rest is administrative missing. MG-657 (pass) pins the model id in audit and run records; no id makes the driver refuse on mismatch (searched mg.txt for model id, mismatch, deprecat); MG-1155 (pending) provider capability fingerprint is nearest.
- R-IDEA-10248 (partly done): A paid or study run's preflight refuses a wrong build (binary sha256 not the pinned one) or a dirty source tree before the first send, so a musician's or study's songs always come from a known build. tools/evidence/equiv_run.cpp:151, :268 and op_child.cpp:353-357 record a dirty tree (MG-888) but do not refuse; the readiness row E-29 is folded into MG-1134 (pending) as acceptance.

## Workflow: other: reproducibility

- R-IDEA-10212 (missing): Record the Qt version in the freeze environment record (freeze-env.json lists MSVC, C runtime, ucrtbase and Python but not Qt), so a run of record can state its full toolchain. git grep -i qt in docs/lab/engineering/rounds/round6/freeze-env.json at f91f77541: no hit; MG-1000 checks the MG-769 record and freeze-env but names no Qt field.

## Workflow: other: research tooling

- R-IDEA-10215 (missing): Have the claim-matrix generator write the reason a "supports" row is left uncounted (for example an empty bibkey, row C01-R2) into validation-report.md, instead of a hand-written note. No id or backlog row (searched mg.txt, rp.txt, backlog.md for validation-report, uncounted, bibkey); listed open as M-29 in b100:85-88 and b102 part 2:149-152.

## Workflow: other: paper

- R-IDEA-10216 (missing): Once the receipt-2 reviewer is named, state the actual review form in the manuscript (internal AI-assisted or independent, by whom) instead of the general sentence that every review was a simulated AI-assisted pass (M-28). Open by design until the review exists (b100:83-84); RP-188 covers the RC1 draft and review generally.

## Workflow: other: study method

- R-IDEA-10223 (partly done): During study development, build both arms' texts from one template, cap arm-specific revisions, and log every prompt, schema or adapter change with the dev brief it followed and whether it was a bug fix or tuning, so one arm is not tuned more than the other. Accepted in b102 part 1:83 as v6 text; no ledger id names the change log (searched rp.txt and mg.txt for revision cap, change log); RP-196 (v6 text plus non-writer PASS) is the nearest. Status of the v6.x text is checked in b105 rows below.

## Workflow: other: experiment tooling

- R-IDEA-10229 (missing): Profile and fix the analysis-only path of mg_evidence entry analyze for E44, which hit its 900 s bound with no output and an empty envelope even with no build load (diagnostic only, never feeding the frozen record). No id or backlog row for E44 analysis profiling (searched mg.txt and backlog.md for E44, entry analyze, profil); b102 part 2:129 calls it a Round 8 offline health proposal.

## Workflow: other: research bookkeeping

- R-IDEA-10230 (partly done): Keep research scope from being lost or double-counted: give the claim-matrix patch (R19-10) a home, refresh the readiness register against the current design, spell NE5'/NE6' one way, add the P1/P2/P5 brief pools to the overlap audit so the study pool is shown disjoint, and call the closeout receipts "Receipt 1..4" to avoid the R-1..R-6 collision. RP-194 now exists in the paper ledger (pending), so the "existing RP-194" wording flag is resolved; the other flags have no id (searched rp.txt for R19-10, overlap audit).

## Workflow: other: run operations

- R-IDEA-10231 (partly done): Every paid or study driver honours a quiet-window PAUSE marker: it pauses only at song, line or segment boundaries and logs "paused", and the measurement window starts only once every driver has logged it. tests/evidence/ne6/ne6_test.cpp:89-93, :315-320 at f91f77541 test a --quiet-flag marker for the NE6' harness; b103:29 says only the P1 driver had it and the other lane drivers must show it; MG-1150/MG-1151 (NE6') pending.

## Workflow: other: experiments

- R-IDEA-10242 (partly done): Rerun the 11 corpus experiment entries on a later build only as separate new-build studies with their own question, manifest and label, stratified by build and never pooled with or replacing the frozen RC1 rows. backlog.md:102 has the rerun row (E02, E04, E07, E13, E29, E44, E48, E56-E59) with no MG or RP id; no per-rerun proposal exists.

## Workflow: hear

- R-IDEA-10243 (partly done): Check the licences of the exact FluidSynth library and SoundFont before any packaging (primary sources, register entry), with no bundle and no automatic install, so a musician can hear previews from a lawfully packaged synth. backlog.md:168 and :263 (FluidSynth rights feasibility, doc-only, after X06) with no id; MG-098, MG-294 and MG-514 (pass) give the optional FluidSynth preview with explicit SoundFont rights.

## Workflow: other: research records

- R-IDEA-10247 (missing): Fix the double-encoded text in the paper ledger (RP-005..RP-024 acceptance reads "2â€“3" instead of "2-3"), which every tool that copies the ledger, like the coverage rows, carries forward. docs/lab/paper/ledger.json at f91f77541 holds 20 lines with the "â€" byte sequence (grep -c); no RP id or backlog row names the encoding fix (searched rp.txt, backlog.md for mojibake, encoding). These are done records, so a fix needs the frozen-record rule (a wording note, not a rewrite).
