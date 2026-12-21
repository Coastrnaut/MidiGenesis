# Contract: the check and its messages

`lab_output_contract_check <repository folder> <work folder>`

- Exit 0 and the last line `lab_output_contract_check: OK, <n> fields, <n> renames refused` when every row holds and every
  planted rename is refused.
- Exit 1 otherwise, with one line per defect: `FAIL <output> <field>: <what> (read by <reader>)`.
  `<what>` is `missing or renamed`, `is not a <kind>`, `the list has no element` or `the reader does not name it`.
- A list that cannot be read, a malformed or repeated row and a lab command that fails are defects too.
