# Research: A half-typed session limit is never stored as "no limit" (MG-4692)

## R1. Why "0." becomes 0

- **Decision**: the fault is the spin box's own reading of an acceptable text, not the storing code.
- **Rationale**: `QDoubleSpinBox` treats "0." as an acceptable 0 (a trailing decimal point is valid). `interpretText()` in
  `takeTypedLimits` (`provider_studio.cpp:1114`) and the end of typing (keyboard tracking off, `typed_limit.h:25-28`) then emit
  `valueChanged(0)` and `setBudget` stores it (`:389`, `:955-`). An empty or "-" text is not acceptable and Qt keeps the old
  value silently (default correction mode), which is why `emptyFieldKeepsLimit` was already right.
- **Alternatives**: delay storing further (MG-4396 style) - rejected, the text is still read as 0 when typing ends.

## R2. Refuse the action or go ahead on the old value

- **Decision**: refuse the action.
- **Rationale**: the old value may itself be 0 (no limit) while the person types a limit; going ahead would spend without the
  limit the person is setting.
- **Alternatives**: go ahead on the old value - rejected (money); ask a question - rejected, a plain refusal with N1 is simpler
  and sends nothing.

## R3. Only "0" means no limit

- **Decision**: exactly "0"; "0.0", "00", ".0" are unfinished.
- **Rationale**: "0.0" is a common stop on the way to "0.05"; the label already says "0 = unlimited".
- **Alternatives**: any zero value - rejected (the fault's shape).

## R4. Scope of fields

- **Decision**: the four "0 = no limit" fields.
- **Rationale**: the other number fields have a minimum of 1 (`panels.cpp:692-693`) or no money meaning (retention).
