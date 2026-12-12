# Contract: r7_op_harness command line

`mg_core_tests r7_op_harness --case plan|transcript|replay|new-experiment --evidence <mg_evidence> [--bin <dir of
midigenesis_ws and midigenesis_studio_core>] --work <dir> --repo <source tree> --python <interpreter>`

- Environment: MG_R7_ORACLE_RUNNER (the export folder); missing -> exit 1 with a line naming it.
- `--bin` required except for new-experiment.
- Output: one `FAIL OP-nnn <detail>` line per problem, then `r7_op_<case>: FAILED (<n> problem(s))` and exit 1; or
  `r7_op_<case>: OK` and exit 0.
