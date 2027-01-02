# Research: The studio starts with a profile of its own

- **Decision**: record the work of MG-5234 as it stands; build nothing. **Rationale**: it moves settings, recent songs, app data
  and keys, which is more than MG-2212 asks. **Alternative**: bare names kept in a list of profiles; a second way to say the same.
- **Decision**: no test with two profiles side by side. **Rationale**: every place is built from the profile's folder, and the
  comparison already shows that a start writes nothing outside it. **Alternative**: one more test; the reader may ask for it.
- **Decision**: run two of the written planted faults, settings and key store. **Rationale**: keys are a risk area (decision
  494) and no fault log exists. **State on 2027-01-01**: `fr002-settings-stay-the-persons.patch` still applies to this tree
  (`git apply --check`); `fr003-computers-key-store.patch` doesn't and must be renewed first.
