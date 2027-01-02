# MG-3909 amendment 002: what the interface index names (FR-013, T020, T022)

Date: 2027-01-01. T022 allows this record instead of a longer index. Source: closeout/reads-main-d.md, boxes T020 and T022.

- FR-013 reads from now on: "The help text names the new command and the new codes; the interface index names the two new
  schemas."
- Why: the index (tests/resources/generated/reference/interfaces/interface-index.json) has no kind of row for codes of any
  feature, and it lists none of the batch commands that read or start a paid run: `factory plan`, `consent`, `run`, `rerun`,
  `interleave` and `status` are missing from it just like `factory models`. Its command rows come from the table of audited
  commands, and the batch commands are not in that table. One row for `factory models` alone would make the list look
  complete when it isn't.
- The index names the schemas `mg.factory.models/1` and `mg.factory.model_resolved/1`. The command stands in the usage text of
  `midigenesis_ws factory` (src/cli/factory_batch_cli.cpp).

No code, text or stored file changes with this amendment.
