# Could each result have come out otherwise?

Group R87, 2026-12-23. Exploratory. No registered outcome is computed again here, and no paper is changed.

## 0. Plan, fixed before any unit was counted

**Question.** For each recorded entry with a comparison or a check: in how many of the units it counts could the two sides differ, or
the check fail? A unit that could not is no evidence, whatever the p value.

**Data.** The runs of record named in `docs/lab/paper/experiments.md`, in the private run repository (read only), and the analysis code on `main`.

**Order.** The six entries that met their criterion and carry a reason first (E02, E04, E05, E06, E08, E47), then the others.

**A unit is fixed when one of these holds.** (a) Both arms got the same input. (b) Both arms are at the floor or the ceiling.
(c) The tool in the experiment cannot use what is tested. (d) The test data are made so that the pass is certain. (e) The unit repeats
another one because the program is deterministic, and it is counted as new.

**Two different things, kept apart.** "Fixed": the unit could not come out otherwise for any program. "Tied": it could, and did not. A tie
is a result; a fixed unit is not. Where only the data show ties and the code does not show why, the row says "tied, cause open".

**Controls.** E50 (3 of 83 codes) and E11 (no pool) must come out as limited. For each of the six, one concrete change of the recorded
data that makes it fail, tried on a copy of the rule.

**How known.** "Ran": counted by the script beside this page. "Read": from the code or the text. "Inferred": concluded from the two.
E43 and E63 are sealed and left out.
