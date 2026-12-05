# RP-180 answers, H4 (C04 C07 C09 C12)

Applied 2026-12-05 from the lead decisions in `review2/objections.md` (group H4). Verifier authority:
`lit/review-round16-pl.json`, `lit/review-round16-rse.json`, `lit/review-round16-daw.json`. Files changed: `lit/C04.json`,
`lit/C07.json`, `lit/C09.json`, `lit/C12.json`. Every change has a `wording_log` entry and a `redteam_response` item.

| Objection | Claim/reason | Answer | Fields changed | New links (work_key, reason) | Contrary entries | Note |
|---|---|---|---|---|---|---|
| pl-08 | C04-R4, C07-R1 | b (both) | C04-R4 revised_text, contrary; C07-R1 revised_text, contrary | none (see Not applied) | doi:10.1145/3276535 (Sousa, Dillig, Lahiri 2018) on C04-R4 and on C07-R1 (context, not counted) | Verifier numbers used: 52 merges; 5 textual-clean merges flagged, 3 real semantic conflicts, 2 false positives; Sec 8, Tables 1-2 (referee said Sec 7). Dependency-based checks named as the alternative to refusing every stale proposal in both reasons. |
| pl-06 | C07-R4 | c | C07-R4 revised_text | none | none | Code check holds (compiler.cpp:252,267; random.cpp:32-36 at f30c9b8d): name-keyed per-cell substreams; plan-level locality untested; renaming changes notes; cells receive the section start bar. |
| daw-01 | C07-R1 (and claim) | b | C07-R1 revised_text; revised_claim | none | none | Code check partly: one compare-and-commit check on the whole branch head (service.cpp:493-496); agents cannot commit to main and work on draft branches; promotion uses a three-way merge (candidate_promotion.h), untested under interleaving. Guarantee stated as designed for turn-taking or branch-based work. "No re-apply path" not stated (false per verifier). |
| rse-09 | C09-R4 | b | C09-R4 revised_text | none | none | Transfer untested beyond one machine; CI export plus local import with a hash comparison of the restored score named as the planned first test. |
| daw-04 | C09-R4 (and claim) | b | C09-R4 revised_text; revised_claim | none | none | Transfer is between MidiGenesis installations; history, branches, locks and provenance do not survive export to a DAW through MIDI or MusicXML. |
| daw-06 | C12 claim, C12-R3 | c | revised_claim; C12-R3 revised_text, contrary | none | arxiv:2605.29931 (McClellan and Morreale 2025) on C12-R3, partial, context | Interactive latency added to the costs, unmeasured because the pinned product audit records no latency. Verifier's corrected finding used ("receptive" is a group statement, not shown for all five). |
| daw-09 | C04 claim | b | revised_claim; top-level redteam_response (new list) | none | none | Coordination defined by between-part measures: onset alignment against a shuffled-pairing reference (C16-R2) and pitch-range overlap between parts (C15-R4). |

Rejected or not added candidates:
- doi:10.5281/zenodo.6854135 (Stickland, Athauda, Scott 2022; basis of daw-01 and daw-04): verifier verdict irrelevant
  (adoption of a collaboration feature, not lock enforcement or interleaved editing); not added anywhere.
- doi:10.5334/tismir.100 (Deruty et al. 2022; basis of daw-09): verified partial for C17-R1 only; not added to C04
  (the lead decision for daw-09 is a wording narrowing; C17 belongs to group H3).
- doi:10.3233/DS-210053 (RO-Crate; basis of rse-09): already counted on C09-R4; nothing new added.

## Not applied as decided (with reason)
- pl-08: the decision asks for Sousa et al. as counted indirect support (answer a) on C04-R4 and C07-R1. The round-16
  verifier entry (reason C04-R4) has verdict supports but finding_accurate "partly" (the referee omitted that 2 of the
  5 flagged merges were false positives), and the counting rule (brief step 1; `tools/integrate.py` countable) needs
  finding_accurate "yes". A first attempt as a link was not counted by integrate.py, so it is a context entry in
  `contrary` on C04-R4 with the verifier's corrected numbers (cache sha256 f1000ee1... of
  out/rp180/verify/pl/arxiv-1802.06551.pdf). On C07-R1 there is no verifier entry at all, so it is context there too.
  Both answers are b (narrowing with the named dependency-based alternative). If the lead wants it counted, the
  verifier's finding_accurate needs a recheck against the corrected finding, which this agent may not edit.
- rse-09: the referee's extra point that the archive embeds its schema version and description is not stated,
  because the archive contents were not checked in this task; only the planned CI round trip is named.
- daw-04: the referee's "DAW-side edits cannot be brought back into the history" is not stated (not in the lead
  decision, and import paths were not checked).

## Manuscript items for the lead (claim text the manuscript repeats, if any; line and fix)
1. Sec 3.6, manuscript.md lines 266-268 (daw-01): after "A commit naming an older base revision is refused
   (`ws.service.stale`)" add: "The check compares the whole branch head, so the guarantee is designed for turn-taking
   or branch-based work: agents work on draft branches, and promotion to a moved branch uses a three-way merge whose
   behaviour under interleaved editing is untested." Do not say there is no re-apply path.
2. Appendix C.4, manuscript.md lines 1106-1119 (daw-01, pl-08, rse-09, daw-04): after "it misses write skew (Kung and
   Robinson 1981; Berenson et al. 1995)" optionally add "and textual merges miss semantic conflicts (Sousa et al.
   2018)"; at the end add: "Archive transfer is between MidiGenesis installations and is tested on one machine;
   history, branches, locks and provenance do not survive export to a DAW."
3. Sec 3.2, manuscript.md lines 229-230 (pl-06): after "the compiler takes a seed" add: "Each track-section cell has
   its own random substream keyed by the two names, so edits to other cells should not change its stream (untested),
   while renaming a track or section changes its notes."
4. Appendix C.3, manuscript.md line 1099 (daw-06): "They cost completion and throughput" becomes "They cost
   completion, throughput and interactive latency (unmeasured: the pinned product audit records no latency)".
5. Appendix H, manuscript.md line 2136, RQ04 row (daw-09): add "coordination measured between generated parts
   (onset alignment against shuffled pairings; pitch-range overlap)".

## Grade proposal after answers (A-D rubric in peer-review/claim-strength.md)
- C04: B, unchanged. No counted link added (Sousa et al. is context); the claim is a stated hypothesis with named
  measures; most links stay indirect.
- C07: C, unchanged. Design property; the narrowing to turn-taking or branch-based work answers the major daw-01, so
  no D.
- C09: C, unchanged. Design rationale; transfer narrowed to MidiGenesis installations and still untested beyond one
  machine.
- C12: B, unchanged. Latency added as an unmeasured cost (concession), as the daw referee proposed.
