# Tasks: MG-005 SpecKit bootstrap

**Input**: spec.md, plan.md
**Tests**: required (constitution §V). `[x]` = verified by gate evidence in `.autonomy/evidence/MG-005/`.

- [x] T001 Dry-run init in scratch copy; confirm README/LICENSE/.gitignore unchanged (FR-002)
- [x] T002 Init with --integration claude --script py; log to .autonomy/logs/mg-005-specify-init.log (FR-001)
- [x] T003 Write constitution v1.0.0 (FR-004)
- [x] T004 Write docs/process/speckit.md command map (FR-003)
- [x] T005 Implement scripts/speckit_feature.py and bind MG-002..MG-010 (FR-005)
- [x] T006 Produce MG-001 smoke artifacts via installed skills (SC-002)

## Dependencies

Tests before implementation; gate run after all tasks; evidence recorded last.
