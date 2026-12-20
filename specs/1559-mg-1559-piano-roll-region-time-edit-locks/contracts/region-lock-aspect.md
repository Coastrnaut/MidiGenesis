# Contract: region lock aspect (MG-1559, extends specs/443-mg-443-region-locks/contracts/region-locks.md)

- `RegionLock::aspect` (std::string, default "all"). `validateRegionLock`: `region.bad_aspect` ("the lock protects
  everything, time or edits") for values other than all/time/edit, and when aspect != all and kinds != notes
  ("time and edit locks protect notes only").
- `regionLockJson`: adds `"aspect"` after `"end"`... in key order of the canonical JSON object only when not "all".
  `lockFromJson` accepts 7 fields, or 8 with "aspect".
- `regionMaterialChanged` / `regionLockViolations`: as the data model; `region:<id>` keys unchanged.
- `describeLockViolations`: "(time lock; reason: ...)" / "(edit lock; reason: ...)".
- `std::string_view regionAspectText(const RegionLock&)`: "", "time lock", "edit lock".
- `arrange::RegionLockRequest::aspect` (default "all"); `regionLockFor` sets kinds = notes when aspect != all and refuses
  chord scope (`region.bad_aspect`). `regionLockText` says "time lock: protects note timing (start and length)" or
  "edit lock: protects pitch, velocity, articulation and motif" instead of the kinds list.
- Panel: combo `regionLockAspect` with "Everything", "Time only (start and length)", "Edits only (pitch, velocity)".
- Unchanged: the Song Workspace Service API and contracts; full locks' bytes, keys and messages.
- Acceptance: `backlog.cap_0192.ac06_time_and_edit_locks` = `mg_core_tests region_lock_aspects_check`.
