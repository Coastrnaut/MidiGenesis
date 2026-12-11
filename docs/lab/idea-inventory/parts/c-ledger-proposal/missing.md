# c-ledger-proposal: missing and partly done ideas

Scope: docs/lab/round6/ledger-proposal.json and docs/lab/round6/ledger.json at 58868b246.

How the files were read: every one of the 226 proposed features was parsed and matched by name to
.autonomy/ledger.json. All 226 reached the main ledger as MG-644..MG-869 (168 pass, 58 pending), in the
same order as docs/lab/engineering/rounds/round6/id-map.json. Their scope text is byte-identical except
45 entries that differ only by a final full stop or a moved literature path, and their acceptance text is
identical except R6-201 (MG-766), where the main ledger adds one held-out guard test. The remaining text
(header, warning, themes, batch plan, mg_order) and the six side-ledger records were read line by line.

## Process

- R-IDEA-3234 (partly done): shared append-only registries (CMake source lists, ctest registration, MCP
  tool table, CLI command table) are not file areas, and the lead merges their one-line appends. This is
  done in practice, but no rule or tool records it. process-friction.md:83 counts these registers as the
  largest source of merge conflicts.

## Record keeping (flag, not missing work)

- R-IDEA-3226..3231: RP-158..RP-163 (the inventory, plan, ledger proposal, prompts, preregistration and
  expansion) exist only in docs/lab/round6/ledger.json, still marked implemented_awaiting_review. Their
  ids never reached docs/lab/paper/ledger.json, which skips from RP-157 to RP-164. The deliverables exist,
  so the work is done, but the paper ledger has no record of it.

No proposed R6 feature is missing from the main ledger.
