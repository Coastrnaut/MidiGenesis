# Data model: MG-4783

- **Run send count** (not stored): `answered`, `unanswered`; or an error code when a record can't be read.
- **Resume record** (`composer.resume`, `mg.composer.resume/1`), new optional field `requests`:
  - `recorded`: every request of the run has a send record
  - `free`: the model does not charge; only requests with tools have one
  - absent or another value: not known
  A resumed run keeps the value when its model is of the same kind; otherwise the field is left out. A paid run from the brief has the record with an
  empty `plan` and `origin` `brief`.
