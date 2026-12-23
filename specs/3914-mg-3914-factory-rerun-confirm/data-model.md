# Data Model: MG-3914

No new data. Cell state as read by `cellStates(run, runnerLive)`: an in-flight cell of a live runner is state `sending`,
class `live`, next action "the live runner is sending this cell; wait for its outcome (do not rerun)"; without a live
runner it is state `uncertain`, class `uncertain`. Rerun is offered for held, failed, refused and uncertain only.
