# Contract: the warning `mgl.compile.base_controllers_dropped`

Given by every compile that has a base song (`mgl::CompileOptions::base` set), when the compile succeeds and a kept, unlocked base track loses controller events.

- Severity: warning. The compile result, its song and every file written from it are the same as without the warning.
- Path: `/tracks/<index of the plan's track>`; location: that track's line in the plan.
- One diagnostic per track, in the compiled song's track order.
- Message: `track '<name>' loses <n> controller event(s) of the base song: <part>; <part>; ...` where a part is `<controller> (<count> event(s), bar <a>)` or `<controller> (<count> event(s), bars <a>-<b>)`, and `<controller>` is one of `program change`, `controller <N>`, `pitch bend`, `channel pressure`, `pressure on key <N>`, in that order (numbers ascending).
- Hint: `a plan keeps only the controller events that it writes: write them with a PATCH (cc, bend, pressure) or set the instrument of the TRACK in the plan, or lock the track to keep it as it is`.

Not given: without a base; for locked base tracks; for base tracks the plan leaves out; when every base event is in the compiled track; when the compile fails.

`mgl compile --base` prints it with the other warnings of the compile (stderr, as today). If the MG-3558 lock check then refuses, the refusal and its exit code stand.
