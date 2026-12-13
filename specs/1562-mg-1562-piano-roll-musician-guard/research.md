# Research: piano roll musician guard

- Decision: 150 ms rest separates two wheel movements when the device gives no phase. Rationale: on Windows Qt reports
  `NoScrollPhase` for wheels and touchpads, but every event has a time stamp; inertia events arrive a few to some tens of
  milliseconds apart. The number is an engineering choice, not measured with people. Alternative: ignore the modifier for the whole
  time the key is down; rejected because a wanted zoom right after a scroll would need a second key press.
- Decision: the stored layer model is never changed by isolation. Alternative: save a copy and write it back on Escape; rejected
  because a change made elsewhere in between would be lost, and a crash would leave tracks hidden.
- Decision: bars are isolated by a filtered scene, so drawing, hit test, note list and keyboard navigation follow without their own
  rule. The proposal preview compares with the full scene, so it survives.
- Decision: the pointer way is one menu button in the bar that already stands in the tab row. Alternative: two buttons; rejected for
  width at 1280x720.
- Found in the code: `FollowController::onUpdate` already waits while a gesture is held; ghost outlines already exist; key and action
  search already run the same action.
