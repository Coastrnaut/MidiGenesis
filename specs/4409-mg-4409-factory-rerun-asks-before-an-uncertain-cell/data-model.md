# Data model: MG-4409

| Item | Where | Values | Rule |
|---|---|---|---|
| `acceptUncertain` | `RunOptions` (memory only) | false (default), true | true only from `--pay-again` or the studio's yes; valid for the one `rerunCell` of the same call; without `rerunCell` it has no meaning |
| event `uncertain_accepted` | `events.log` of the run folder | cell, attempt = the uncertain try, state `uncertain`, code `attempt <new try>` | written together with the `start` line of the new try; never when nothing is sent; never for a song that was not uncertain |

State of a song on a rerun:

| Last try | Without the option | With the option |
|---|---|---|
| none | `factory.rerun` | `factory.rerun` |
| uncertain, or began and no live runner | `factory.rerun_uncertain` | one send |
| the same, and its answer is stored | `factory.reply_stored` | one send, no `uncertain_accepted` line |
| its record can't be read | `factory.safety_stop_unknown` | `factory.safety_stop_unknown` |
| sending under a live runner | `factory.runner_busy` | `factory.runner_busy` |
| held, failed, refused, replied | one send | one send, no `uncertain_accepted` line |
| safety stop | `factory.safety_stop_unchanged` | `factory.safety_stop_unchanged` |

No file that exists is changed; readers of `events.log` that do not know the new kind print it like any other line.
