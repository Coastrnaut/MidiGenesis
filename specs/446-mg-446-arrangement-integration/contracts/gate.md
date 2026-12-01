# Contract: arrangement phase integration gate (MG-446)

| Gate | Registration | Pass line | Preset |
|---|---|---|---|
| `core.arrangement_integration` | tests/arrangement.cmake, links mg_core only | `arrangement_integration_check: OK` | every preset incl. core-only |
| `test_arrangement_integration` | tests/gui glob (QtTest) | all slots pass | Release (Qt) |

Steps and checks are defined in spec.md (US1, US2) and data-model.md; the gate writes no product state outside its own
temporary workspace and export folders.
