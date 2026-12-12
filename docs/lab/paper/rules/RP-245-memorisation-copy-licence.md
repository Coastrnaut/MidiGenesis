# Rules: memorisation, copy screening and licences (from RP-245)

Apply to any experiment, feature or paper text that screens music for copying, uses a reference set or corpus, or
relies on a cached source or a licence.

1. Never let a copy-screen experiment compare a planted song with its own unchanged source song.
   Why: the whole source is still inside the planted song, so every case scores 1.0 and recall says nothing.
   From: RP-372:i41684 (E04-r2 cases.json, 670/670 at 1.0).
2. Report a screen's miss rate per transform and level, and its false-positive rate on unrelated music, separately.
   Why: one pooled recall hides which alterations escape, and a false-positive rate alone is not an error rate.
   From: RP-372:i41684, RP-372:i41354.r3.
3. Name the threshold, its calibration status and the operating point whenever a screen result is reported.
   Why: a flag or a clean result means nothing without the cut-off that produced it.
   From: RP-372:i41354.r3.
4. Keep paper wording in step with recorded runs: when a run measures part of an error rate, say which part.
   Why: "unmeasured" stayed in the text after a false-positive rate was recorded.
   From: RP-372:i41354.r3.
5. Treat model-written motifs as a possible channel for memorised melodies, and report any screen of them only as a
   lower bound.
   Why: the models' training data are unknown, so no corpus can cover them.
   From: RP-372 memorisation finding (8 ideas).
6. Keep the exact inputs of any screen you may want to run later (motif text, not only hashes).
   Why: the original 137 model-written sequences were lost and only their hashes remain.
   From: RP-372 memorisation finding.
7. Do not swap in a new sample for a lost one without an owner ruling, and label it as a new sample.
   Why: a different sample changes what the result can claim.
   From: RP-372 memorisation finding.
8. Use an approved corpus only for the purpose named in its approval; ask before any other use.
   Why: the corpus approval covers one study's brief check, with private storage and no redistribution.
   From: RP-374:c80, RP-372 memorisation finding.
9. Describe a check in methods text exactly as it was recorded (for example "spot-checked per batch").
   Why: the methods said "imitation-checked" where the record shows a per-batch spot-check.
   From: RP-372:i7252.
10. Test a periodicity or triviality filter with a varied phrase that returns to its start pitch within one bar.
    Why: a rule that needs only one comparison can filter a copied hook as a loop.
    From: RP-373:c295, RP-373:c296.
11. Build negative cases from realistic unrelated parts with a similar rhythm, not only from clearly different
    material.
    Why: easy negatives make a screen look better than it is.
    From: RP-373:c294.
12. Add boundary fixtures at exactly the rule's limits (for example 16 and 17 grid steps, a changed pickup), with
    expected results written before any run.
    Why: limits are where rules disagree, and expected values copied from a run prove nothing.
    From: RP-373:c293, RP-373:c296.
13. Give each empty licence cell a reason, even if the reason is the default "all rights reserved".
    Why: an empty cell cannot be told apart from an unchecked one before redistribution.
    From: RP-374:i7575, RP-374:c119.
14. Mark a table taken from a document nobody read as "not document-verified" until the document is checked.
    Why: the GM percussion table is cited without the GM1 document being read.
    From: RP-374:i40407.
15. Record which provider terms version applied to each paid key.
    Why: licence and privacy reviews need it, and it cannot be rebuilt later.
    From: RP-374:i7604.
16. Before calibrating a band or typicality measure on a reference set, audit the set for repeats, mislabels and
    artist overlap, and state the measure's assumptions.
    Why: faults in a popular genre dataset inflated evaluations.
    From: RP-375:i23606.
17. Give any album consistency measure a same-album or same-artist baseline, or call it a declared-constraint check.
    Why: a consistency number with no baseline cannot be read.
    From: RP-375:i23704.

## Checklist items

- Does the spec stop a planted case from being screened against its own unchanged source? (rule 1)
- Are miss rate per transform and level and false-positive rate on unrelated music specified separately? (rule 2)
- Does the spec name the threshold, its calibration status and the operating point? (rule 3)
- Does the paper wording say which part of an error rate a recorded run measured? (rule 4)
- Are screens of model-written material framed as lower bounds? (rule 5)
- Are screen inputs kept in readable form, not only as hashes? (rule 6)
- Is any substitute sample labelled as new and approved by the owner? (rule 7)
- Is each corpus used only for the purpose its approval names? (rule 8)
- Does methods text describe each check as recorded? (rule 9)
- Do filter fixtures include a varied one-bar phrase ending on its start pitch? (rule 10)
- Are negatives realistic and rhythm-matched? (rule 11)
- Are boundary fixtures at the exact limits, with expected results written before any run? (rule 12)
- Does every empty licence cell carry a reason? (rule 13)
- Are unread primary documents marked as not verified? (rule 14)
- Is the provider terms version recorded per paid key? (rule 15)
- Is every reference set audited before it calibrates a band? (rule 16)
- Does each album consistency measure have a baseline, or is it called a constraint check? (rule 17)

## Prompt guidance

- Briefs for brief writers: name no artist, band or "in the style of" cue; quote no lyric, title or melody; the
  imitation check of every brief is recorded, not only a sample.
- Briefs for analysis agents: hand them the planted-case design and the reference used, so they can see a screen that
  compares a song with its own source.
