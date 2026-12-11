# dr-s29: missing and partly-done ideas

Slice dr-s29, pin f91f77541, 19 of 19 files read in full. Spend and funding proposals in b85 were left out by rule.

## Generate: the full-song route
- R-IDEA-42910 (partly done, MG-1133): the fullsong start state still comes from the MG-060 reference, and windows not sent to the model are filled with reference notes.
- R-IDEA-42930 (partly done, MG-1144): repair turns send only issue codes, and a tool-loop failure ends the window without a repair.
- R-IDEA-42931 (missing): result.json has one repair total, not a repair state for each window.
- R-IDEA-42939 (partly done, MG-1152): no sentinel or prefix test proves the cost ceiling never reaches the model.
- R-IDEA-42937 (partly done, MG-1155): local model runs do not record identity fields or mark --effort as not applied.
- R-IDEA-42922 (partly done, MG-1105): no table of what each brief control is meant to change; empty input still gets a default key verdict.
- R-IDEA-42926 (partly done, MG-1063): kick and bass alignment has no declared relation and no syncopation fixture.
- R-IDEA-42950 (partly done, MG-1148): a brief cannot require roles per section, and no check catches a silent 8-bar hole.
- R-IDEA-42949 (missing): role pitch ranges are set in four places with nothing checking that they agree.
- R-IDEA-42945 (partly done): nothing tests that editing one cell leaves the other seeded cells unchanged.
- R-IDEA-42913 (partly done, new): the originality screen has no filter for trivial common patterns and no transposition-invariant runs.

## Edit, locks and repair
- R-IDEA-42920 and R-IDEA-42928 (partly done, MG-1102): lock tests skip export changes such as overlap resolution, and nothing tests that undo restores the exact revision.
- R-IDEA-42929 (partly done, MG-1057): MG-1057 does not say native repair is off by default or that ties are refused.
- R-IDEA-42924 (partly done): there is no advisory form audit that works from the notes actually played.

## Hear and analyse
- R-IDEA-42925 (partly done): motif recurrence relies on MGL tags, which are lost after an SMF round trip.

## Export
- R-IDEA-42919 (partly done, MG-1041): export does not list lost metadata (chord map, motifs, energy) and does not refuse to lose a locked note.
- R-IDEA-42916 (partly done, MG-1092): export does not compare its notes with the score, and a crash mid-export can leave a short file that looks finished.
- R-IDEA-42918 (partly done, MG-1055): stuck notes are not reported apart from same-pitch overlaps.

## Recover and records
- R-IDEA-42911 (partly done, MG-1134): raw answers are logged only when a checkpoint is on.
- R-IDEA-42902 (partly done, MG-1044): result.json of a resumed run shows only its last process.
- R-IDEA-42908 (partly done, MG-1149): runs hash the binary file on disk, not the program that actually ran.
- R-IDEA-42935 (partly done): no planted-response tests check which provider failures switch keys.
- R-IDEA-42903 (partly done): bundles over 100 MB are split by hand; there is no split or rejoin tool.

## Research process
- R-IDEA-42901 (partly done, RP-192): the fallback-exposure table is a template until T6.
- R-IDEA-42904 (missing): the two deviation logs are kept equal by hand with nothing checking them.
- R-IDEA-42941 (partly done, RP-190): no zero-cost feasibility receipt exists yet.
- R-IDEA-42948 and R-IDEA-42951 (partly done, RP-203): H1 dry-run items still wait on engineering fixes, and no tool checks the brief grammar.
