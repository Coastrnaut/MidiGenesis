# Data model: RP-228

> **PARKED until rc.2.** Nothing in this file is carried out before rc.2 and the owner's Wave 0 activation; this
> feature is never deleted or archived in a documentation restructure (owner 2026-12-10 18:11 and 18:19 EST).

| Entity | Fields | Rule |
|---|---|---|
| Criterion | id, condition in words, fixture name, expected outcome | every criterion names exactly one fixture |
| Fixture | file name, kind (compatible or incompatible), expected counts or expected refusal | made up; no real run output; no private path |
| Verdict | overall result (PASS, FAIL, NOT ADOPTED), per-criterion result and reason, pilot commit | covers every criterion |

Life cycle: parked, then drafted, committed before pilot, pilot reviewed, verdict recorded.
