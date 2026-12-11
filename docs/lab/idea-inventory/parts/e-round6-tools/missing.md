# Missing and partly-done ideas: docs/lab/round6/tools (part e-round6-tools)

Read at commit 58868b246. All 226 feature definitions (F calls) match a ledger record by exact name
(MG-644..MG-869: 168 pass, 58 pending), so none of them is missing. Only the items below have no
ledger id or are only partly done (R-IDEA-5307..5326 were added by the full read).

Reading method: every file was read in full. For each feature definition (F call) a script compared the
generator's scope and acceptance text with the ledger record of the same name. The acceptance text is a
byte-identical part of the ledger acceptance for all 226 features, and the scope text is a byte-identical
part of the ledger scope for 181 features. Those identical passages count as read (coverage.tsv says
"yes (byte-identical to ledger, machine-compared)"). Every other line was read by eye: docstrings,
constants, themes, experiment entries, the clarify questions and answers, plan notes, comments, and the
scopes of the 45 features whose text differs from the ledger (MG-836..MG-869, MG-786, MG-789, MG-790,
MG-791, MG-795, MG-796, MG-824, MG-663, MG-826, MG-757 and the amended MG-661). build_proposal.py,
validate_round6.py, power_recheck.py, r6_experiments.py, r6_themes.py and the empty __init__.py were read
by eye in full. power_recheck.py holds effect inputs from earlier results; only its ideas are listed, no values.

Feature scopes compared by machine and found byte-identical to the ledger (181):
MG-644, MG-645, MG-646, MG-647, MG-648, MG-649, MG-650, MG-651, MG-652, MG-653, MG-654, MG-655, MG-656,
MG-657, MG-658, MG-659, MG-660, MG-662, MG-664, MG-665, MG-666, MG-667, MG-668, MG-669, MG-670, MG-671,
MG-672, MG-673, MG-674, MG-675, MG-676, MG-677, MG-678, MG-679, MG-680, MG-681, MG-682, MG-683, MG-684,
MG-685, MG-686, MG-687, MG-688, MG-689, MG-690, MG-691, MG-692, MG-693, MG-694, MG-695, MG-696, MG-697,
MG-698, MG-699, MG-700, MG-701, MG-702, MG-703, MG-704, MG-705, MG-706, MG-707, MG-708, MG-709, MG-710,
MG-711, MG-712, MG-713, MG-714, MG-715, MG-716, MG-717, MG-718, MG-719, MG-720, MG-721, MG-722, MG-723,
MG-724, MG-725, MG-726, MG-727, MG-728, MG-729, MG-730, MG-731, MG-732, MG-733, MG-734, MG-735, MG-736,
MG-737, MG-738, MG-739, MG-740, MG-741, MG-742, MG-743, MG-744, MG-745, MG-746, MG-747, MG-748, MG-749,
MG-750, MG-751, MG-752, MG-753, MG-754, MG-755, MG-756, MG-758, MG-759, MG-760, MG-761, MG-762, MG-763,
MG-764, MG-765, MG-766, MG-767, MG-768, MG-769, MG-770, MG-771, MG-772, MG-773, MG-774, MG-775, MG-776,
MG-777, MG-778, MG-779, MG-780, MG-781, MG-782, MG-783, MG-784, MG-785, MG-787, MG-788, MG-792, MG-793,
MG-794, MG-797, MG-798, MG-799, MG-800, MG-801, MG-802, MG-803, MG-804, MG-805, MG-806, MG-807, MG-808,
MG-809, MG-810, MG-811, MG-812, MG-813, MG-814, MG-815, MG-816, MG-817, MG-818, MG-819, MG-820, MG-821,
MG-822, MG-823, MG-825, MG-827, MG-828, MG-829, MG-830, MG-831, MG-832, MG-833, MG-834, MG-835

## Experiment extensions left outside Round 6

- R-IDEA-5283 (missing): a second toolchain or machine for the E01 determinism census, i.e. a cross-compiler
  hash comparison. E01 (MG-772, pending) uses one machine plus the /fp ablation. Linux and macOS now exist as
  development platforms, so a cross-toolchain arm would be cheap to add when someone next plans E01 work.
- R-IDEA-5284 (missing): a power-cut arm for the E08 kill-and-recover study. Round 6 marks it optional and says
  it needs a separate owner decision. Only the process-kill arm is planned (MG-773, pending).
- R-IDEA-5286 (missing): operator-authored plans compared with direct note lists (former R6-227 and E61, D3 M12).
  It needs new model output from a desktop operator session, so it was kept out of every batch and count.
  It only becomes possible once paid or operator runs are approved for it.

## Plan generator tooling

- R-IDEA-5306 (partly done): retiring the Round 6 plan generator. The Round 8 Python inventory
  (F35-python-inventory.tsv:51-68) marks every file here "retire", and the Python census marks them
  historical. The files are still in the tree, though, and no MG or RP id owns the deletion (MG-1017 says this
  retirement is research work). It belongs with the research docs/lab clean-up (RP-189 or a new RP).

## Defaults and thresholds left for after the experiments (added by the full read)

New modes stay opt-in until their experiment reports (golden principle 7). No ledger, backlog or Round 8 item
yet owns the follow-up decision for any of these:

- R-IDEA-5307 (missing): make the boundary-aware melody and transition engines (MG-760, MG-766) the default
  once E17 reports.
- R-IDEA-5308 (missing): calibrate the originality-screen threshold (MG-669, 0.35 marked uncalibrated) and
  record the near-duplicate guard threshold that E32 freezes (MG-746) as a versioned change.
- R-IDEA-5309 (missing): choose the default ranker once E11 reports.
- R-IDEA-5310 (missing): after E29, replace the fixed 3-round critique bound (kMaxWorkflowCritiqueRounds) with
  the measured round curve, and switch the autonomous default to best-of-N if best-of-N wins.
- R-IDEA-5311 (missing): make the critique commentary guard (MG-747) the default if stored LLM critiques turn
  out mostly unsupported.

## Product follow-ups named in feature notes

- R-IDEA-5312 (partly done): fix the export drops other than the same-pitch overlap. MG-648 reports them,
  MG-665 fixes the overlap and MG-830 reports on every MIDI path; the other drops are still only reported.
- R-IDEA-5313 (missing): let the studio GUI offer the plan-vs-brief accept choice. The acceptPlanValue field
  exists only in src/orchestration/llm_song_plan.cpp (MG-674).
- R-IDEA-5324 (partly done): BCa and Newcombe intervals are in the stats package (MG-710) but not on the
  validated method list, so no entry may use them; MG-1129 (pending) fixes the Newcombe paired interval.
- R-IDEA-5325 (missing): offer the critique-check MCP tool inside the in-app role tool subsets (MG-747 ships it
  for Claude Code only); the generator calls this a separate decision under the 20-tool cap.

## Evidence pack and paper side

- R-IDEA-5318 (partly done): the paper-text versus code drift list (G13) went to the research lead;
  docs/lab/round6/paper-code-mismatches.md tracks it, and it is not closed.
- R-IDEA-5320 (missing): a detached owner-key signature of the evidence bundle (Round 6 uses hashes only).
- R-IDEA-5322 (missing): the manuscript has no r6:table or r6:num markers yet, so the drift check (MG-824,
  pending) has nothing to compare. The research lead adds them.
