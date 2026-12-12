# Research: MG-1093c

## R1 Which rule to adopt

- Decision: `mg::isReservedDeviceName` (MG-1093b, contract `specs/1113-mg-1093b-shared-file-name-rule/contracts/file-name-rule.md`).
- Rationale: it already covers CON, PRN, AUX, NUL, COM0-9, LPT0-9, the superscript 1/2/3 forms, CONIN$ and CONOUT$, with
  the same "part before the first period, trailing spaces removed, ASCII case ignored" reading as the quick-start list.
- Alternatives: extend the quick-start list (rejected: a third copy drifts again, the cause of MG-1093b).

## R2 Behaviour equivalence for names the old list covered

- Decision: no difference. The old list lower-cased with `std::tolower` in the C locale (ASCII only), stripped trailing
  spaces and accepted COM/LPT 1-9 and the superscript forms; the shared rule does the same and adds 0, CONIN$, CONOUT$.
- Alternatives: none needed.

## R3 Other device-name lists

- Decision: none left. `git grep -i '"lpt\|"aux"' -- src include tools` finds only the quick-start list and the shared rule.
