# Do the code places in the papers show what the sentence says?

RP-735. Group R103, 2026-12-23. The commit that adds this section was made before any place was read.

## Plan (fixed before the results)

1. `small-remainders-1223/code_lines.py` is run from the top folder of the repository on the manuscript and the technical report.
   Every place it marks "look" is read: the lines at the commit the text names, and the sentence of the paper.
2. **Commit.** The one the sentence, row or section names; without one, the pin `f30c9b8d` for the system and X1 to X8, and
   `3190b5597` for RC1. For scripts of the experiments, the commit the section names. Main is not used to judge.
3. **Verdicts.** *Confirmed*: the lines show what the sentence says, or stand at most 5 lines away from it. *Wrong line*: the
   thing is true, but stands elsewhere; the right line is given. *Wrong statement*: the code shows something else. *Cannot
   tell*: what was read does not settle it.
4. `paper-code-statements.md` is compared first. A place it already corrected or read is marked as such, and is opened again
   only for the line number.
5. **Sample.** 10 of the places marked "ok" are drawn with Python's `random.Random(1223).sample` from the list in paper order
   (manuscript, then report). If two or more fail, all "ok" places are read. "Fail" is any verdict other than confirmed.
6. **Method check.** Ten statements on a scratch copy, three made wrong by a script that also shuffles them. The key goes to a
   file that is opened only after the ten verdicts are written down. The same person plants and judges, so this is a weak check.
7. Corrections are proposed as pairs, tried on scratch copies. Papers are not edited.
