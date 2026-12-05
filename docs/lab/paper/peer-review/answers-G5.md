# RP-179 answers, G5 (C07, C08, C09, C19)

Applied 2026-12-04 from `peer-review/objections.md` (Group G5) against the verifier files
`lit/review-round15-systems.json`, `-hci.json`, `-ethics.json` and `-stats.json`. No G5 candidate received the verdict
"supports", so no counted link was added. Code facts were taken from the verifiers' argument_notes at pin f30c9b8d
(systems-02, hci-02, hci-03, ethics-09), plus one read-only check of my own for systems-08.

| Objection | Claim/reason | Answer | Fields changed | New links (work_key, reason) | Contrary entries | Note |
|---|---|---|---|---|---|---|
| hci-02 | C07 claim, C07-R4 | b | C07 revised_claim; C07-R4 revised_text | none | none | The contracts are now the base-revision check, all-or-nothing commit and commit-time lock checks on locked tracks, notes, chords, section records and bar-range regions (state.cpp:333-370). Region scoping is placed in the MGL plan language, and workspace edits are described as whole-score replacements (commands.cpp:74-86). The verifier's wider lock list replaces the referee's "lock checks on tracks". |
| hci-03 | C08 claim, C08-R1 | b+c | C08 revised_claim; C08-R1 revised_text | none | none | "Editable" is removed from the revised claim. The claim concedes that no export was opened in a DAW or notation editor. The MusicXML drops now follow the verified code: first tempo only, one key, chord notes get the longest member's duration, duplicate pitches removed, no notice (package.cpp:223-229, 244, 249-250). It adds that a fix is planned after the pin. Dadman et al. is irrelevant per the verifier and was not added. |
| hci-04 | C07-R3, C09-R3 | c (recorded) | redteam_response only | none | none | Already conceded. Recorded on both reasons. |
| hci-08 | C19 claim, C19-R1 | b | C19 revised_claim; C19-R1 revised_text | none | none | Merged with systems-08. "Auditable" now reads "inspectable by the person using MidiGenesis or a developer who trusts the recording". The training-data concession was already in place. |
| systems-01 | C07 | b (decided a+b) | C07 revised_claim; closest_work | none | RevGuard arxiv:2611.40161 on C07-R1 and C07-R4 | The verifier rated RevGuard partial (injected faults across three families, not concurrency faults only; the 8/179 figure does not transfer to MidiGenesis), so it is context, not a counted rebuttal. The claim now says the mechanisms are standard and the contribution is their application to musical units. RevGuard is also added to closest_work. |
| systems-02 | C07-R3 | c | C07-R3 revised_text; C07 revised_claim | none | none | Verified (commands.cpp:230-233; ws_cli.cpp:967; service.cpp:508-517). "Whether or not the model honours them" now covers only in-app and MCP agent actors. The CLI and GUI act as the person, and a script on the command line can unlock and edit in one lock_change commit. It adds that a fix is planned after the pin. |
| systems-06 | C09-R1 | b (recorded) | redteam_response only | none | none | Already answered: WAL with synchronous FULL is named in the R1 argument note and a red-team response. The archive writer's write-then-rename question was not checked (lead item below). |
| systems-08 | C19 claim, C19-R1 | b | same as hci-08 | none | none | The text now says "not tamper-evident". Read-only code check at the pin: the revision token is (sequence, envelope hash) (service.cpp:44), and src/workspace has no signature. The round-15 verifier did not check this objection. |
| systems-09 | C08-R1 | c | C08-R1 revised_text (with hci-03) | none | none | Format-level support only; no export was read back by a named tool. |
| systems-10 | C07-R1 | b | C07-R1 revised_text | none | CoAgent arxiv:2606.15376 and Khan arxiv:2606.17182 on C07-R1 | Each refused paid proposal discards billed inference. The CoAgent 1.83x figure is given as a direction only, because its aborts restart whole agent runs and MidiGenesis does not resend (verifier). |
| ethics-09 | C19-R3 (and claim) | b | C19-R3 revised_text; C19 revised_claim | none | none | Verified: smf.cpp:266-298 writes no text, copyright, provenance or AI-involvement event. MusicXML names only the software (package.cpp:191). |
| (hci-10, lead row) | C07-R4 | context | none | none | MusiChat arxiv:2607.24873 on C07-R4 | A support-side partial candidate for my reason. It is added as a context entry; the manuscript part stays with the lead. |
| (ethics-01, G3 row) | C19-R1 | context | none | none | Cooper and Grimmelmann arxiv:2404.12590 on C19-R1 | A support-side partial candidate for my reason. It is added as a context entry; the objection itself is not answered here (see below). |
| ethics-01 (reassigned to G5 by the lead) | C19 claim | c | C19 revised_claim | none | Cooper and Grimmelmann (already the C19-R1 context entry) | Conceded at claim level. LLM-written THEME/MOTIF pitch sequences reach the notes (137 of 183 replayed X8 plans, Table G8c). The only screen compares output with a user-approved reference library, so melodies memorised in training are neither screened nor traced. |

Rejected or irrelevant candidates, not added:
- Cococo (doi:10.1145/3313831.3376739, C07-R4): it does not measure preservation outside the edited region, and the region tool was in both arms.
- Cox et al. 2025 (doi:10.1145/3698061.3726924, C07-R3): it says nothing about locks.
- CRDT coding agents (arxiv:2608.23740, C07-R1).
- Dadman et al. 2025 (arxiv:2507.01022, C08-R1): it rates generators, not exported files.
- First Monday band ethnography (doi:10.5210/fm.v30i6.14213, C09-R2).
- DesignTrace (doi:10.1145/3772318.3791036, C09-R3; abstract only).
- Tracing Creativity (doi:10.1145/3772318.3791263, C19-R1; abstract only).
- Herington et al. (doi:10.1007/s00146-025-02601-6, C19-R1): it corroborates an existing concession.
- AI-tribution (doi:10.1609/aies.v9i1.43144, C19-R1; abstract only).
- Roh et al. (arxiv:2507.17937, C19-R2): an input-side filter on audio models.

Sterman et al. 2022 is already a C09-R3 contrary. Yin et al. 2022 is already a counted C19-R2 link. The verifier calls it a partial contrary under ethics-01; that question belongs to the lead and G3, so I made no change.

Every changed text field has a wording_log entry, and every objection has a redteam_response item. JSON validates, and `python -I tools/test_integrate_redteam.py` passes.

## Not applied as decided (with reason)
- systems-01, decided a+b: there is no "a" (rebuttal with counted evidence), because the verifier rated RevGuard partial. I answered with b: narrowing, RevGuard as context and closest work, and "the mechanisms are standard".
- ethics-01: first left unapplied because the row was G3's; the lead then reassigned it to G5 and it is now applied (row above).
- systems-08: the verifier did not check it. The narrowing rests on the decision plus my read-only code check (service.cpp:44; no signature in src/workspace).

## Manuscript items for the lead (claim text the manuscript repeats, if any; line and fix)
- manuscript.md:237-238 (Sec 3.6) says a commit is refused when it "changes a locked track". It should say that commit-time lock checks cover locked tracks, notes, chords, section records and bar-range region locks (state.cpp:333-370 at the pin). Add that only the person may change locks and that the CLI and GUI always act as the person, so a script on the command line can unlock and edit (commands.cpp:230-233). A fix is planned after the pin.
- manuscript.md:413-414 and 1580-1581 (Sec 5.4, X4 locked class): add that X4's CLI principal is the person by construction, so X4 cannot show agent-proof locking (systems-02).
- manuscript.md:258-260 (Sec 3.8): add the within-chord duration unification, now stated only in E.8 (:1313-1315), and "first tempo only, one key". Also add (ethics-09) that exported MIDI carries no provenance, AI-involvement or licence marking, that MusicXML names only the software, and that provenance stays in the bundle's separate files.
- Sec 2.3, Table 1 and Contribution 4 (manuscript.md:70): add RevGuard (preprint) as the closest measured non-music comparison with the verified numbers (0 faults for managed contracts, 161/180 and 151/180; whole-file replacement 8/179 with 0 faults; injected faults across authorization, preservation and concurrency families). Say that the mechanisms are standard (systems-01). MusiChat goes into the same comparison (hci-10).
- Sec 3.6/E.6 (systems-06): name SQLite WAL with synchronous FULL. State whether the archive writer writes to a temporary file and renames it; this was not checked here.
- Outline headline for C08 (assertionoutline.md): replace "Editable" with "standard-format" in the headline wording. claim_text keeps the historical original by the earlier CL-01 rule.

## Grade proposal after answers (A-D rubric in peer-review/claim-strength.md)
| Claim | R1 | R2 | R3 | R4 | Grade | Basis |
|---|---|---|---|---|---|---|
| C07 | 1/4 | 1/5 (design property) | 0/3 (conceded: CLI acts as the person) | 2/4 | C | No new counted links. R2 is a design property and R3 has no direct link and is now partly conceded. All majors (hci-02, systems-01, systems-02) are answered. |
| C08 | 1/3 | 1/4 | 1/4 | 4/4 (conceded) | B | Unchanged counts. R1 is format-level only (conceded). hci-03 is answered. |
| C09 | 0/3 | 3/5 | 2/4 | 0/3 | C | Design rationale. No major G5 objection. |
| C19 | 0/3 | 3/3 | 1/4 (conceded) | 4/7 | B | Unchanged counts. R1 is narrowed to "inspectable, not tamper-evident". ethics-01 is answered by a claim-level concession, so every major objection is answered. |
