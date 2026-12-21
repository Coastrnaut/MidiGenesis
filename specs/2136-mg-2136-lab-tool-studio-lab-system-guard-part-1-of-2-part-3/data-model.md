# Data model: MG-2136 (in the test)

- Case: index, origin (`mutation:<kind>` | `generated:<grammar index>`), generated flag, text SHA-256, accepted,
  rule break, lock break (section | track | chord | none).
- Report: cases, findings (accepted and a rule or lock break), refusals per lock kind (validator refused, independent
  check names that kind), accepted count, refused-clean list.
