# MG-728 red-team dispositions: MG-875 check

Source (read only; MG-728's spec directory is frozen at its gate, CTest `governance.r6_spec_frozen_at_gate`):
specs/728-mg-728-reference-theory-checkers-built-from-the-frozen/redteam-dispositions.md at the MG-875 branch point.
Its closing paragraph reads "Deferred to MG-875 (MG-728 red-team follow-up): none of these 23 findings".

| row | MG-728 disposition | deferred to MG-875 | MG-875 disposition |
|---|---|---|---|
| B1 | fixed | no | none needed (not deferred) |
| B2 | fixed | no | none needed (not deferred) |
| B3 | fixed | no | none needed (not deferred) |
| B4 | fixed | no | none needed (not deferred) |
| B5 | fixed | no | none needed (not deferred) |
| M1 | fixed | no | none needed (not deferred) |
| M2 | fixed | no | none needed (not deferred) |
| M3 | fixed | no | none needed (not deferred) |
| M4 | fixed | no | none needed (not deferred) |
| M5 | fixed | no | none needed (not deferred) |
| M6 | fixed | no | none needed (not deferred) |
| M7 | fixed | no | none needed (not deferred) |
| M8 | fixed | no | none needed (not deferred) |
| M9 | fixed | no | none needed (not deferred) |
| M10 | fixed | no | none needed (not deferred) |
| m1 | fixed | no | none needed (not deferred) |
| m2 | fixed | no | none needed (not deferred) |
| m3 | fixed | no | none needed (not deferred) |
| m4 | fixed | no | none needed (not deferred) |
| m5 | fixed | no | none needed (not deferred) |
| m6 | fixed | no | none needed (not deferred) |
| m7 | fixed | no | none needed (not deferred) |
| m8 | fixed | no | none needed (not deferred) |
| MG-742 M7(b) | fixed | no | none needed (not deferred) |
| Lead 2026-12-05 (Python rule) | fixed | no | none needed (not deferred) |

Rows deferred to MG-875: 0 of 25 (23 red-team findings, the MG-742 M7(b) hand-over and the lead's Python-rule row).
Fixed: 0, rejected: 0, none open.

Related items the closing paragraph sends to the MG-725 follow-up (MG-874), and what MG-875 did with them:

| item | MG-874 (definitions version 2) | MG-875 |
|---|---|---|
| we-10c chord map `bass_pc` (M2) | fixed, C3: the version 2 notes carry the sounding bass (2, 4) | removed from the version 2 fixture notes; kept as a version 1 note marked "fixed in version 2 (MG-874 C3)" because the frozen version 1 file still has it |
| 12 `hn.cadence_*` labels list cad.type in expected and expected_absent (B4) | fixed, C2: cad.type dropped from expected_absent | removed from the version 2 fixture notes; kept as a version 1 note marked "fixed in version 2 (MG-874 C2)" |
| M7 clean-room scan | - | gap closed: a `..` segment after the reference folder is refused (lead brief 2026-12-06, planted self-test in `frozen`) |
