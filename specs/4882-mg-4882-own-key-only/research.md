# Research: MG-4882

- **Decision**: refuse and stop. **Rationale**: the person must learn that the name holds another key. **Alternatives**: skip to the next key (moves the cost without
  telling); ask (the paid-run tool runs unattended).
- **Decision**: compare twice, before the reservation and on the key read for the send. **Rationale**: the first gives the clear reason and changes
  nothing; the second closes the time between them. **Alternatives**: only at the send (money already reserved, unclear reason); only before (a gap stays).
- **Decision**: entries without a check value pass. **Rationale**: nothing shows a fault. **Alternatives**: add a check value at the first use (it could bless another's key).
- **Decision**: a key that can't be read is not "another's". **Rationale**: the answers for missing keys exist already.
- **Finding**: only the paid-run tool (`tests/tools/real_validation.cpp`) builds a ring session for sending. `connectCredentialSource` (MG-1329) has no caller outside tests.
