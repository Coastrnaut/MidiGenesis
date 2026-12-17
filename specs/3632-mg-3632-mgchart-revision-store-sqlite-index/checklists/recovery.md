# Recovery Requirements Quality Checklist: MG-3632

**Purpose**: Requirements quality for the revision store and index (reviewer evaluation requested in the lead brief)
**Created**: 2026-12-16
**Feature**: [spec.md](../spec.md)

Ownership: `[x]` means the reviewer judged the requirement quality met, not that the work is implemented.

- [x] CHK001 Is it unambiguous which store is authoritative and which is derived? [Clarity, Spec FR-1]
- [x] CHK002 Is the treatment of quarantined, partial and unverifiable items defined for both selection and visibility? [Completeness, Spec FR-2]
- [x] CHK003 Are the checks before a pointer change listed? [Completeness, Spec FR-3]
- [x] CHK004 Is stale-writer detection defined independently of pointer bytes? [Clarity, Spec FR-4]
- [x] CHK005 Is the recovery outcome defined for every crash point, with no silent sibling choice? [Coverage, Spec FR-5, SC-1]
- [x] CHK006 Is rebuild equivalence measurable? [Measurability, Spec SC-2]
- [x] CHK007 Are the private-step limits on the trusted pointer and 9A allowance stated? [Consistency, Spec FR-6, SC-4]
- [x] CHK008 Is protection of the installed reference measurable? [Measurability, Spec FR-7, SC-5]
- [x] CHK009 Is the Qt-free boundary and the no-download rule stated for the index? [Constraint, Spec FR-8]
- [x] CHK010 Are dependencies on MG-3629, MG-3631 and MG-3618 documented? [Dependencies, Spec Assumptions]

## Re-run 2026-12-16 (implementation readiness against the F23 acceptance and the Revision and recovery contract)

- [x] CHK011 Is the durable order of a promotion (receipts, journal intent, pointer swap, read-back, verified mark) stated, so each crash boundary has a defined outcome? [Completeness, Spec FR-9, SC-1]
- [x] CHK012 Is the outcome defined for a swapped but unverified pointer (restore the prior pair with a new generation) and for a verified commit whose evidence fails revalidation? [Coverage, Spec FR-5, FR-9]
- [x] CHK013 Is the first selection with no prior private pointer defined (restore falls back to the trusted original, never to empty)? [Edge Case, Spec FR-10]
- [x] CHK014 Is the identity of a retried transaction defined (title, expected parent, candidate, expected generation), and is a retry after a rollback refused as stale? [Clarity, Spec FR-4, FR-10]
- [x] CHK015 Is the lease owner requirement for promotion and rollback stated and consistent with the MG-3629 title lease? [Consistency, Spec FR-11]
- [x] CHK016 Is it stated how an unrecoverable title is reported (pointer marked unavailable with an explicit code) rather than guessed? [Completeness, Spec FR-5, FR-9]
- [x] CHK017 Is the divergence from the MG-323 workspace schema (own index file, same adapter and driver) recorded? [Dependencies, Spec Divergence note]
- [x] CHK018 Are the test names that prove SC-1..SC-5 named? [Traceability, Spec Evidence]
- [x] CHK019 Is the MG-3618 file location of the starting Python behaviour current (scripts/experiments/review/queue_store.py)? [Assumption, Spec Assumptions]
