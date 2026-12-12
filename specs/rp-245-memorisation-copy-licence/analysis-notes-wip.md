# RP-245 analysis notes (WIP, paused before the first Spec Kit skill)

Paused on coordinator request 2026-12-12. No Spec Kit skill has run yet. Resume from: specify (brief v2,
research-paper 1ea28e78b: outcomes go to docs/lab/paper/findings/RP-245-outcomes.tsv; rules file
docs/lab/paper/rules/RP-245-memorisation-copy-licence.md).

## Facts gathered (read-only)

1. Memorisation screen (rows 2,3,5,6,8,9,10,13,14): never run. Paper concedes it at technical-report.md:1781-1786 and
   assertionoutline.md:987 (C03), C19 claim. The original 137 X8 THEME/MOTIF sequences were lost with the MG-286/375/642
   corpus on 2026-12-07; only hashes remain (exp/x8-results.json). Regenerated plans exist under
   .autonomy/evidence/MG-286/regen-20261208T* (a new sample, not the 137).
2. MG-1110 (brief overlap audit, M2a/M2b motif fingerprints against corpora) is pass on main. Its spec assumes the
   custodian expands MGL themes to note lists by hand (spec.md Assumptions); the MGL plan reader is a proposed successor
   id (spec.md:281-297). Candidate proposed ask: MGL THEME/MOTIF expansion into the mg.audit.briefs/1 form.
3. Corpus licences: r14-corpus-licences.md owner decision 2026-12-09 approves OpenEWLD and Mutopia (PD + CC BY) for the
   400 USD study brief check; no corpus fetched yet (no out/corpus). Using it for the memorisation screen is a scope
   extension: owner question.
4. Library screen: MG-669 `studio screen` now ships a caller (src/cli/studio/studio_screen.cpp, MCP score.screen);
   threshold 0.35 "uncalibrated until E04" (specs/669-*/spec.md:17). Row 33's "no shipped caller" is outdated.
5. E04 registered run (MidiGenesis-out rc1/offline/E04-r2/E-04): outcome support, motif-finder mean recall 1 [1,1],
   n=24. Recomputed from cases.json: screen flag 670/670 positives with score 1.0 for every transform and level,
   including re_rhythm and inner_voice L4. scripts/experiments/e04/analysis.py:83 screens the planted project
   (source song plus plant) against the source song itself, so the screen's recall is 1 by construction and says
   nothing about transforms. Negatives (unrelated): screen flags 21/334 (6.3%); motif finder flags 248/334 (74%);
   development detector 193/334. Likely reopened: E04 positives cannot calibrate the screen; C19 "unmeasured error
   rate" stays true for transforms; motif finder false-positive rate is high.
6. Licence register: sources.csv licence empty 355 of 715 (rev15 said 337), other-oa 30. REV-15 items 1-4,7,8 open
   with no package effect while nothing is redistributed (reviews.md:300-312).
7. GM1 percussion table (row 1): GM1 document is a member download never fetched (S484, S085): owner fetch question.
8. P1 briefs (row 7): methods draft says "imitation-checked"; p1-protocol.md:47-58 records only a per-batch research
   spot-check. Likely reopened (wording).
9. Q9 Codex checks (rows 19-22, 26-29): q9-rule-v3 is fixed by hash at H1 of design v6.8; design v6.8/v6.9 superseded
   or unlocked (rows 38-39). Row 21/28 defect confirmed by reading q9-rule-v3.md:82-86 (p = L-1 needs one comparison
   of P only, so a varied one-bar phrase ending on its start pitch is filtered as periodic). Carry to the next Q9 rule.
10. Rows 31-39 are Codex wave rows; read the named source paths only, never the codex-wave tsv.
