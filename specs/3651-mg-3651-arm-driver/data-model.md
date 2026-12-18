# Data model: MG-3651

- **Declaration** `mg.experiment.arm/1`: `schema`; `identity` {`route` offline|cli|api, `sheet` string, `prototype`
  string, `note` optional string}; `template` (mg.experiment/1 plan); `items` [{`id` (letters, digits, `_`, `-`, 1..40),
  `title` optional, `reference` optional object of the keys source, midi, lane, section, lead, lead_section, `choices`
  optional list}]; `lanes` [lane names]; `settings` {`workers`, `seconds`, `max_wait` 0..86400, `cap` >= 1}, all
  optional.
- **Pin** `arm.json`: `schema` mg.experiment.arm_pin/1, `label`, `declaration` (fingerprint), `identity`.
- **Item record** `items/<id>/item.json`: `id`, `title`, `attempts` [{`attempt`, `state` started|finished|failed,
  `started_at`, `ended_at`, `plan` fingerprint, `stop`, `result_sha256`, `receipt_sha256`, `reason`}]. State of the item
  = state of its last attempt; no record = pending.
- **Arm receipt** `arm-receipt.json` `mg.experiment.arm_receipt/1`: `label`, `identity`, `items` [{id, state, attempt,
  stop}], `groups` [merged receipt summary, parent_sha256, lead, status, sha256, items], `lanes` {lane: accounting},
  `status` COMPLETE|INCOMPLETE, `stop`, `summary`, `sha256`.
- Transitions: pending -> started -> finished|failed; finished|failed -> (rerun) new attempt started.
