# Research: album stage command

No outside source was needed; the points come from the code of MG-1161, MG-1879 and MG-759.

- **Decision**: a second record version, added to a first-version record by one step (`addStageFacts`). **Rationale**: the passed
  contract keeps its bytes and its test; research can tell the versions apart by name. **Alternative**: optional fields in the
  first version; rejected, MG-1161 FR-011 forbids it.
- **Decision**: hooks from the album hook links (MG-1879) run on one song without its chance draws. **Rationale**: one definition of
  a hook in the product. **Alternative**: the first chorus melody; rejected, not every song has a chorus or a melody part.
- **Decision**: the fingerprint is the SHA-256 of the six-note figure's list of interval and timing steps. **Rationale**: the steps
  do not change with key or tempo; equal figures give equal codes.
- **Decision**: the key result uses the relation test of MG-759 on the stated keys. **Rationale**: same meaning of `relative`,
  `dominant` and so on; the reader can compute it again from the record.
- **Decision**: one table (field, plain words) in the core. **Rationale**: help, catalogue and test read the same table, so they
  cannot drift apart. **Alternative**: a text in the command; rejected, nothing would notice a missing line.
- **Decision**: the holdout check is a property of the command, looked at before a project or song is opened. **Rationale**: a check
  inside the command would come after opening. The rule itself is the existing one of the corpus commands.
