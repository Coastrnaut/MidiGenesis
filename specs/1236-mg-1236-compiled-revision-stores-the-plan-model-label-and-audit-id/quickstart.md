# Quickstart

`ctest --preset agent-ninja-release -R "core\.workspace_plan_origin" -j 8 --timeout 900` prints
`workspace_plan_origin_check: OK`: a mock Claude exchange is audited, its plan compiled with the audit id, the history
entry shows `plan_model` and `plan_audit_id`; a person-typed compile after it shows neither; bad ids are refused with
the version count unchanged.
