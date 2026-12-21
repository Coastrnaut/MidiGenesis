# Contract: test backlog.cap_0511c.ac01_fuzz_plans_against_validator_locks

Output lines (stdout):
- `campaign product: <n> plans, <a> accepted, <f> findings, refused section/track/chord <s>/<t>/<c>, refused clean <r>`
- `campaign planted: <n> plans, <f> findings (all generated: yes)`
- `plan_lock_fuzz_check: OK` when SC-001..SC-003 hold (product findings 0, each lock kind refused at least once,
  at least one acceptance; planted findings > 0, all generated; identical case lists for one seed).
