# Research items that name an engineering id now passed, 23 December 2026

**Answer.** 44 pending items of the research ledger name at least one MG id that is `pass` in the engineering ledger of
`origin/main` 420db9ac30 (after gate 1). Five of them were already judged by R134 (`built-but-open-1223.md`: RP-223, 361,
429, 529, 597) and are left out. Of the other 39:

- **0 can be closed.** In every item a part that the acceptance asks for is still open.
- **3 lack one part:** RP-475 (MG-1107), RP-672 (MG-1910), RP-756 (MG-2338).
- **36 stay open:** 21 wait for two or more pending engineering ids (or for one id plus an owner step), and 15 wait for a
  paid or owner-approved run, a second machine, a person or an owner ruling, which no build can settle.

Every MG id that passed and is named by these items is in build `336579c95f` (each pass revision is an ancestor of it), so
no item needs a newer build. Gate 1 newly recorded eight of these ids: MG-179, 342, 3913, 3914, 3928, 3931, 3934 and
4205. They touch six items (RP-283, 398, 553, 618, 740, 756); none of the six closes.

"Run" means I ran the program of build `336579c95f` (`C:/GIT/MidiGenesis-tmp/studio-336579c95f/bin`, read only, mock
providers, offscreen, own data and consent folder) on a planted case and a control. "Gate" means a named test passed in
gate 1 (`.autonomy/evidence/MG-1807/20261223T204027Z/test-release.log`, 4,764 tests, at 336579c95f). Work files, mock
scripts and outputs are in `C:/GIT/MidiGenesis-tmp/research-r/R146/`.

## Runs on the newly passed ids

| Item | Id | Planted case | Control | Result |
|---|---|---|---|---|
| RP-553 | MG-4205 | `studio song create --until plan` with a mock whose whole plan stops at `max_tokens` | the same plan with `end_turn` | planted: exit 10, `studio.provider.reply_cut`, 981 bytes named, nothing used; control: exit 0, plan from the model, stop reason named |
| RP-553 | MG-4205 | the plan inside one code fence | the plan with prose around the fence | fence: exit 0, `fence_removed` true; prose: exit 10, `malformed_reply` (as the contract says; MG-3966's counting is not built) |
| RP-553 | MG-4205 | `studio provider send`, reply stops at `max_tokens` | a whole JSON reply | planted: exit 10, run file `outcome` cut, `stop_reason` max_tokens, 19 bytes; control: exit 0, `outcome` sent |
| RP-618 | MG-3928, 3931 | `studio run`: a region lock on bar 1, then a note added in bar 1 | the same lock, a note added in bar 5 | planted: exit 7, `ws.service.locked` with `pianoroll.region_locked`, lock and reason named; control: exit 0, completed |
| RP-672 | MG-3525 | `validate` on SysEx and a meta event of 1,048,577 bytes, and a file whose ticks pass 2^40 | the same files under the limits | planted: exit 4 with `sysex_too_large`, `meta_too_large`, `tick_overflow`; control: exit 0 |

The classic-song half of MG-3928 and 3931, and MG-3913, 3914 and 3934, live in the studio window, which I did not start.
Their own tests passed in gate 1: `test_roll_region_lock`, `core.lock_rule`, `test_classic_lock_rule`,
`test_refused_edit_told`, `test_autosave_failure_notice`, `test_project`, `test_factory_ask`, `test_factory_panel`.
For RP-740 and RP-756 the check is the text of the guides on `origin/main` (planted: a sentence known to be wrong; control: a
sentence known to be right).

## One part missing

| Item | Met | Missing |
|---|---|---|
| RP-475 metric scope | Chord tracks are voice-separated for cadence (MG-890); an unhumanised song is scored with humanize off (by reading, `rp-loop-a.tsv`) | **One melody rule for songs with several leads: MG-1107.** Matched reference bands (MG-2625) are named in the title but not in the acceptance |
| RP-672 standing tests | All three reader refusals (run, and gate `backlog.mg_3525.ac01_reader_refuses_each_limit`); Enter in lists and views (gate `backlog.mg_3525.ac02_enter_in_lists`) | **The rule-exception mutation checks: MG-1910.** The count validator is still in the acceptance although research ruled it not worth building; research should take it out of the acceptance, no id is needed |
| RP-756 stale guides | `troubleshooting.md:129-131` and `:269-271` now say that only the checks that need Python are missing; `professional.md:637` describes the several SoundFont path spellings; `ai-composer.md` no longer says undo is not covered | **Threats T01 and T20 in `docs/architecture/threat-register.json` still say "planned" for MG-150, 159 and 166, which passed: MG-2338** |

## Stay open: waits for engineering ids

| Item | Passed part | Still pending in the ledger |
|---|---|---|
| RP-283 failure and recovery paths | MG-3913, 3914 (gate) | MG-4355, 3505, 2971, 3990, 4408, 4409 |
| RP-398 edits apply once | MG-3934: a refused edit in a song folder is told and later edits kept (gate) | MG-4265 (an edit during a background save); an interrupted candidate search has no id |
| RP-553 failure classes | MG-4205 (run above) | MG-3966 (wrapping counted), MG-2109, 2717, 1769, 2595 (other classes, rate per model, outage, rejected text) |
| RP-618 locks | MG-3928, 3931 (run and gate) | MG-3955 (release velocity), MG-3982 (what a lock covers) |
| RP-740 provider abilities | MG-179; abilities shown as declared | MG-3990: `ai-composer.md:1042-1045` still says a local provider may answer as a fallback, and `sendWithLocalFallback` is still called only by tests; MG-4393 (LM Studio settings) |
| RP-364 metric defects | key profile, accent alignment | MG-3976, 1105, 4367, 2041 |
| RP-415 interval reports | research's worked examples done | MG-1914, 1915 |
| RP-425 tool-arm reports | cost per finished plan, error codes | MG-2094, 1361 |
| RP-598 stopped runs | MG-1631 | MG-3959, 4389 |
| RP-609 phrase ends and form | MG-3831 | MG-3970, 1966, 2292 |
| RP-633 recovery | one-machine recovery | MG-2551, 2572, 2456, 2273, 2460 |
| RP-639 analysis on planted cases | MG-3046 | MG-3970, 3963, 2042, 2055, 3027, 1885 |
| RP-658 hard and soft rules | MG-2128 report exists | MG-1869 (cultural scope); the report has no caller and refusals name no limit to loosen (no id found) |
| RP-720 same notes everywhere | MG-3786 | MG-4012, 1979 |
| RP-728 themes | transforms; MG-1234 now passed | MG-1884, 1885, 2637 |
| RP-734 CLI and studio parity | MG-1528, 1520, 2246, 2446 now passed | MG-1751, 2179, 1301, 1661, 1750, 1786, 1642, 1703 |
| RP-736 role tools | out-of-subset calls refused | MG-2015, 2016, 3889, 2182 |
| RP-770 discovery lab | equal seeds listed once | MG-3981, 2401 |
| RP-200 F0 receipts | MG-1079, 1101, 1127, 1133 | MG-1096, 1134, 1145, 1148, 1150, 1153; parked by the owner with the study |
| RP-201, 202 study method and money safety | MG-1079, 1127 | MG-1147, 1150, 1152 and a non-writer review; parked by the owner |

## Stay open: no build can settle them

| Item | Why |
|---|---|
| RP-222 reproduction legs | The Windows and macOS legs are runs still owed (MG-3859 pending) |
| RP-232 Spec Kit retirement inputs | Parked by the owner until after the next release candidate |
| RP-238 cost receipt | Needs the closed wire logs and a non-writer review |
| RP-298 lock study | A study left for later |
| RP-331, 333, 337, 341 studies | Each needs a matched run under an owner-approved cap or LM Studio time (RP-333 also MG-783) |
| RP-354 chord-fit line | A run on a lawful style corpus |
| RP-374 licence register | Corpus fingerprints wait for the approved download |
| RP-406 power cut and resume | Owner decision on a real power cut and on model calls |
| RP-541 reproducibility | Model plans on a second machine, an archive with a permanent id, an outside rerun |
| RP-628 variation | A command that mixes both kinds of variant, and model calls at higher temperature |
| RP-690 human-only checks | The generated release table still says "go, 6/6", "go, 10/10" and "go, 9/9" beside owner-pending checks (`release-readiness.md:24-26` on main); the generator is engineering's and no id was found |
| RP-754 owner checks | The owner's two quick checks are not recorded |

## Limits

I did not start the studio window, so the classic-song and window parts of MG-3913, 3914, 3928, 3931 and 3934 rest on
their gate tests only. Release velocity (MG-3955) could not be planted: `edit apply` has no field for it. Pending states
are those of `origin/main` 420db9ac30; R134 lists engineering ids that look complete but are unrecorded, and those were
not re-read here. Items whose passed id is old were judged from the acceptance and from today's earlier checks on
c5a5429958; only the newly passed ids, RP-672 and the guide texts were run or read again.
