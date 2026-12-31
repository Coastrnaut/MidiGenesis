# Requirements Quality Checklist: program reading v2 (MG-4724)

**Purpose**: Unit tests for the requirements of MG-4724 (reading rule, compatibility, selection, wording, evidence, scope)
**Created**: 2026-12-25
**Feature**: [spec.md](../spec.md), [plan.md](../plan.md), [contract](../contracts/role-reading-v2.md)

**Ownership**: reviewer-owned. `[x]` means the outside judge found the requirement-quality criterion met; it does not
mean the work is built. Every box is left open by the author on purpose.

## Reading rule: completeness and clarity

- [x] CHK001 - Is "the part's first note" defined precisely (the part's earliest note-on with velocity above 0)?
  [Clarity, Spec §FR-002, data-model] (reworded per report-c N7; the old "channel's first note, file-wide" rule is
  superseded by CHK049)
- [x] CHK002 - Is the tie rule for several program changes at the same tick fully ordered (tick, file track, event)?
  [Completeness, Spec §FR-002]
- [x] CHK003 - Is the choice of "earliest" over "in force at the first note" stated with its reason and named as
  reversible by research? [Assumption, Spec §Clarifications, research R2] (superseded by CHK049 per J4724 report-d
  D1: the rule is now "in force at the part's first note"; research R2 rejects "earliest")
- [x] CHK004 - Is it specified that a program change exactly at the first note's tick counts ("at or before")?
  [Edge Case, Spec §FR-002]
- [x] CHK005 - Is channel 10 behaviour defined under both readings, whatever program the file names for it?
  [Coverage, Spec §FR-003, Edge Cases]
- [x] CHK006 - Is the precedence of a role mark over the program reading stated for `program_v2`? [Consistency,
  Spec §Edge Cases, contract]
- [x] CHK007 - Are two parts on one channel from two file tracks covered, including a conflicting own tick-0 program?
  [Coverage, Spec §Edge Cases]
- [x] CHK008 - Is the effect on the part's stored instrument (not only its role) required and consistent with FR-004's
  kept program-change events? [Consistency, Spec §FR-004, §FR-007a]
- [x] CHK009 - Is the `tracksWithoutProgram` rule under `program_v2` defined without contradicting FR-002? [Clarity,
  Spec §FR-005]
- [x] CHK010 - Are format 0, empty lanes and set-up tracks without notes addressed? [Coverage, Spec §Edge Cases]

## program_v1 byte-identity and frozen results

- [x] CHK011 - Is "byte for byte" scoped to name what may differ (the warning text) and nothing else? [Clarity,
  Spec §FR-006]
- [x] CHK012 - Is the requirement that every frozen hash, golden and recorded result stays valid measurable (named
  check, expected count 0)? [Measurability, Spec §SC-002]
- [x] CHK013 - Is it stated that `names_v2` keeps its `program_v1` fallback, so the studio window's import does not
  change? [Consistency, Spec §Clarifications, Edge Cases]
- [x] CHK014 - Does the contract list every reader and its reading, with only the two named commands able to use
  `program_v2`? [Completeness, Spec §FR-012, contract]

## Caller selection and the command-line flag

- [x] CHK015 - Are the flag name, its two values, the default and the commands that accept it named exactly?
  [Clarity, Spec §FR-007, contract]
- [x] CHK016 - Is the behaviour for a bad flag value (exit code, message, nothing written) specified? [Exception Flow,
  contract]
- [x] CHK017 - Is it stated that the reading is never stored in songs, workspaces or history? [Completeness, contract]
- [x] CHK018 - Is a change of any default marked as an owner decision outside this feature? [Scope, Spec §FR-007]

## Warning wording (owner)

- [x] CHK019 - Does the requirement say which rules the warning must name (name, program, register) per reading?
  [Completeness, Spec §FR-008]
- [x] CHK020 - Is the proposed text marked as owner wording, with the alternative (old text kept under `program_v1`)
  stated? [Assumption, Spec §Clarifications]
- [x] CHK021 - Are the golden or test lines that hold the old text named, and is the unchanged opening phrase tied to
  the existing CLI note test? [Traceability, contract]

## Test evidence

- [x] CHK022 - Is there one planted synthetic file per cause named in ruling 277, plus a no-bass file, each with an
  expected result under both readings? [Coverage, Spec §FR-010, US1]
- [x] CHK023 - Do the acceptance scenarios give concrete channels, ticks and program numbers (0-based vs 1-based
  stated)? [Clarity, Spec §US1]
- [x] CHK024 - Is it required that tests use synthetic files only, with no Lakh or factory song committed?
  [Constraint, Spec §FR-010, §Out of scope]

## One-off regression run

- [x] CHK025 - Are the input list, the comparison (roles and metrics), the output location outside the repo and the
  committed record (hashes, counts, difference list) all specified? [Completeness, Spec §FR-011, data-model]
- [x] CHK026 - Is a non-zero difference treated as a listed finding with a defined consequence rather than left open?
  [Ambiguity, Spec §SC-003, Assumptions]
- [x] CHK027 - Is it clear that the run is not a committed test and that no per-title score is committed?
  [Consistency, Spec §FR-011]

## Scope

- [x] CHK028 - Is the CHART staying on its lock stated as out of scope with its reason and the decision 271 path?
  [Scope, Spec §Out of scope]
- [x] CHK029 - Is research's Lakh recount stated as a hand-off, not a task? [Scope, Spec §Out of scope]
- [x] CHK030 - Is the Qt-free core requirement stated and tied to an existing guard? [Non-Functional, Spec §FR-009,
  plan Constitution Check]

## Round 2 (outside judge J4724): reading rule

- [x] CHK031 - Is the in-force rule (last change at or before the first note, merged order tick, track, event; later
  wins at equal ticks) stated identically in spec, data model, contract and plan? [Consistency, Spec §FR-002]
- [x] CHK032 - Is it stated that a program change at the first note's tick counts even after the note-on in merged
  order? [Clarity, Spec §Edge Cases]
- [x] CHK033 - Is the (port, channel) key defined, including how a file track's port is found and the default port?
  [Completeness, Spec §FR-002, Edge Cases]
- [x] CHK034 - Is the precedence of the part's own-track program in force at its first note over the shared (port,
  channel) program stated? [Clarity, Spec §FR-002, data-model] (reworded per report-c N7; the old "own tick-0 program"
  rule is superseded by CHK049)
- [x] CHK035 - Is it specified that parts without notes keep their v1 program, and that a bass role inferred from it
  becomes `other` unless a role mark or an empty lane's name role says otherwise? [Coverage, Spec §FR-007b, Edge Cases]
  (reworded per report-c N7; the old "keep their v1 role" is superseded by CHK052)
- [x] CHK036 - Is channel 10's stored program required to stay at its v1 value, with the reason (exported drum kit)?
  [Completeness, Spec §FR-003]
- [x] CHK037 - Is the register-guess exclusion of timpani (47) and programs 112+ stated for programs taken under v2, with
  a planted case required? [Coverage, Spec §Edge Cases, FR-010]
- [x] CHK038 - Is the pickup-note limit (a program change after the first note is not read) named as a known limit for
  research? [Assumption, Spec §Edge Cases]
- [x] CHK039 - Is the handling of several parts with a bass program stated as unchanged and out of scope, with its
  reason? [Scope, Spec §Out of scope]

## Round 2: proof and compatibility

- [x] CHK040 - Does every planted cause state its expected result under program_v1 as "not a bass by program", so that
  each case fails with the fix removed? [Measurability, Spec §US1, FR-010, SC-001]
- [x] CHK041 - Is cause c defined so that program_v1 gets it wrong (reset then bass program on one track)? [Clarity,
  Spec §US1 scenario 3]
- [x] CHK042 - Is each planted bass part required to be low and one-voice, and is the program (not only the role)
  required in the assertion? [Completeness, Spec §US1 Independent Test, FR-010]
- [x] CHK043 - Is v1 and names_v2 byte-identity required against output pinned from today's build, with the pinned
  content (export bytes, full import report fields) listed? [Measurability, Spec §FR-006, SC-002, data-model]
- [x] CHK044 - Is the warning text under program_v1 and names_v2 required to be exactly today's, with the text quoted,
  and the rule-naming text limited to program_v2? [Consistency, Spec §FR-008, US3, contract]
- [x] CHK045 - Is the 183-song run described as a smoke check that cannot tell the readings apart, with the reason?
  [Assumption, Spec §FR-011, Assumptions]
- [x] CHK046 - Is the name-decided failure rule defined precisely enough to apply (which names, which roles)? [Clarity,
  Spec §SC-003]
- [x] CHK047 - Is the role source of the smoke check the import's per-part roles, and is a fallback source named when
  the import's JSON lacks roles? [Completeness, Spec §FR-011, quickstart]
- [x] CHK048 - Is the guard case (own tick-0 bass program under a set-up reset reads as bass under both readings)
  specified? [Coverage, Spec §US1 scenario 5]

## Round 3 (report-b N1-N6)

- [x] CHK049 - Is the part program defined at the part's own first note, with the own-track lookup before the shared
  (port, channel) lookup, identically in spec, data model, contract and plan? [Consistency, Spec §FR-002]
- [x] CHK050 - Do cause c, guard g and e4 all have reachable expected results under the same rule? [Consistency, Spec
  §US1 scenarios 3 and 5, Edge Cases]
- [x] CHK051 - Is the later part on a shared channel (e10) specified with its expected program under both readings?
  [Coverage, Spec §US1 scenario 6]
- [x] CHK052 - Is it stated that the note-less `other` rule applies only to a role inferred from the program, never to a
  role mark or an empty lane's name role? [Clarity, Spec §FR-007b, Edge Cases]
- [x] CHK053 - Is the name of a nameless note-less part tied to its final role under program_v2? [Completeness, Spec
  §FR-007b]
- [x] CHK054 - Is the exported program of a part that took a program under program_v2 specified with an acceptance
  check? [Measurability, Spec §FR-007a, US1 scenarios 1 and 3]
- [x] CHK055 - Are e1, e2 and e3 specified so that each fails under a wrong fix (channel 10 set-up program different from
  v1's; the 47 and 112 parts the only low one-voice candidates)? [Measurability, Spec §FR-010, Edge Cases]
- [x] CHK056 - Is the name-decided failure rule stated with the MG-4177 track-name rule and examples that do and do not
  count? [Clarity, Spec §SC-003]
- [x] CHK057 - Is the port-1 limit for set-up tracks without a port meta event named? [Assumption, Spec §Edge Cases]

## Notes

- Round 4: all 57 items ticked as judged in the outside judge's third pass,
  C:/GIT/MidiGenesis-tmp/research-r/J4724/report-c.md (57 of 57); CHK001, CHK034 and CHK035 reworded to the current
  rule per report-c N7.

- CHK001-CHK048 ticks recorded from the outside judge's second pass,
  C:/GIT/MidiGenesis-tmp/research-r/J4724/report-b.md (40 of 48). CHK006, 007, 010, 022, 041, 042, 046 and 048 stay open
  for the judge after the round 3 fixes; CHK049-CHK057 are new and open.

- `/speckit-implement` reads checklist state but does not change markers.
