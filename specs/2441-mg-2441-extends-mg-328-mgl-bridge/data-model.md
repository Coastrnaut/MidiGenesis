# Data Model: MG-2441

- **SectionLength**: `name` (plan section name), `planBars` (int, the reference plan's BARS), `songBars` (int, the
  song section's bars). Listed only when planBars != songBars, in plan order.
- **PlanView** (MG-328) gains `sectionLengths` (empty unless detached with differences) and `updatedPlanText`
  (canonical MGL; "" when the list is empty or the edited plan fails the semantic check).
- No stored entity changes; plan state, detach reason and the reference plan are unchanged by reading.
