# Watch and restart checklist: MG-3669

**Purpose**: Requirements quality review of the lock, recovery, watch, stall and attention requirements before implement
**Created**: 2026-12-17

`[x]` means the reviewer judged the requirement well written; it does not mean the code is done.

## Requirement Completeness

- [ ] CHK001 Are the lock fields and both takeover conditions (process gone, heartbeat age) stated with numbers? [Spec §FR-002]
- [ ] CHK002 Is the treatment of an unreadable or foreign-host lock specified? [Spec §Edge Cases, Clarifications]
- [ ] CHK003 Does the spec list every event kind that is logged? [Spec §FR-004, data-model]
- [ ] CHK004 Are all seven needs-a-person kinds enumerated with their next commands? [Spec §US4, SC-004]

## Requirement Clarity

- [ ] CHK005 Is "no progress" defined by a named time source (attempt start/end), not left vague? [Spec §FR-006]
- [ ] CHK006 Is "printed once" defined for one watcher versus a new watcher? [Spec §Edge Cases]
- [ ] CHK007 Are the detach launch limits (own executable, no shell, one allow-listed file, Qt-free program refuses) explicit? [Spec §FR-001, Clarifications]

## Requirement Consistency

- [ ] CHK008 Do the recovery rules (sending→uncertain, never resent) agree with MG-3656/3668 (no automatic resend, rerun only)? [Spec §FR-003]
- [ ] CHK009 Do the watch exit codes agree with the run exit codes (0/3/4/5) and add only 6 for a stall? [Spec §FR-005]
- [ ] CHK010 Are pauses (usage, PAUSE, cap, pilot) excluded from the stall rule consistently in US3 and Clarifications? [Spec §US3]

## Scenario and Safety Coverage

- [ ] CHK011 Is it stated that watch and the stall alarm never end, restart, resend, release or consent? [Spec §FR-006, FR-007]
- [ ] CHK012 Is it stated that detaching keeps every send guard and does not make an unattended CLI run allowed? [Spec §Edge Cases]
- [ ] CHK013 Are test constraints (fake claude by absolute path, mock route, zero connections, the stall seam test-only) named? [Spec §FR-008]
