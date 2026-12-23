# Data model: MG-2519

## StopFinishInput
stop (completed | budget | interrupted | persistence | ""), briefState ("" | held | failed | abandoned | ...), planAccepted,
exportedByCampaign, finishOfflineChosen.

## StopFinish
| Field | Rule |
|-------|------|
| source | `campaign` when exported; else `offline_finish` when finishing offline with an accepted plan; else `none` |
| reason | `budget`; `run_stopped` (interrupted + choice); `brief_<state>`; `interrupted`; `persistence`; "" |
| finishOffline | the tool must export the accepted plan offline (source becomes `offline_finish` on success) |
| why | the stop cause text used in the announcement |
| announcement | fixed wording (spec and clarifications); compile failures keep today's wording, built by the tool |
| offer | `finish offline: run the same command again with --finish-offline yes` for an interrupted run with an accepted plan and no choice; else "" |

Order: exported -> campaign; budget or brief held/failed/abandoned -> offline finish (today); interrupted + choice -> offline
finish (`run_stopped`); interrupted -> none + offer when the plan is accepted; persistence and other -> none.

## Variation comparison
tracks: [{track, remote_notes, offline_notes, shared, only_remote, only_offline}] sorted by name; totals the same keys;
wording: when any note differs, "The offline result is a different, offline-made variation of the remote result; it is not
claimed to be equivalent."; when none differs, "The two results have the same notes; no claim of musical equivalence is made."
