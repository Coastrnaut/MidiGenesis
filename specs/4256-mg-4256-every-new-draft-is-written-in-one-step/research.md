# Research: MG-4256

- **Decision**: a sequence on a new branch in one transaction. **Rationale**: a plan that declares locks is stored as two versions (the service takes a lock change only as the person's lock change), so MG-4109's one-version function isn't enough. **Alternatives considered**: delete the draft after a failure. It fails too when the disk is full, and other readers see the draft meanwhile.
- **Decision**: the paid run keeps its draft before the send. **Rationale**: the record of the send needs a stored place. **Alternatives considered**: the ledger's first wording, one step with the answer. A crash after the send would leave a paid request without a trace.
- **Decision**: a list with counts. **Rationale**: a second call in a listed file is noticed too. **Alternatives considered**: names of files only.
- **Decision**: three known two-step places stay listed for MG-4684. **Rationale**: the outside reader gives them to that feature, though a ledger note on MG-4684 says the opposite; the lead decides.
