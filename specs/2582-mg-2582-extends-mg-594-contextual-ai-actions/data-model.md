# Data model: MG-2582

- **Steering**: density `free|sparser|same|denser`; register `free|lower|same|higher`; contour `free|same|rising|falling|arch`. JSON object with the three names, written only when at least one is not `free`. Unknown names are refused.
- **SteeringMeasure** (per track set, computed, not stored): onsets before and after, average pitch before and after, share of the line's direction kept.
- **Variant job** (`mg.variant.job/1`): optional member `steering`.
- **Context action** (`mg.context.action/1`): optional member `request.steering`. **Payload** (`mg.context.payload/1`): optional member `steering`.
- **Selection-edits session**: guided session with the brief "Selection edits"; task keys `context.<action>` for the first task and `context.<action>.<n>` for task n.
- **Event** `session.task_added`: subject the session; key, task, actor.
