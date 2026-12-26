# Research: No hash or record of the evidence tool is made from a partial list of files

- **Decision**: refuse with the listing of MG-4089. **Rationale**: one place decides what a whole listing is. **Alternatives considered**: a check after each loop (the folder can't be named, and the next new loop forgets it again).
- **Decision**: a listed file that can't be read is refused as well. **Rationale**: today its hash is recorded as empty, or as the hash of nothing, which is the same false record. **Alternatives considered**: leave it (would need a second change in the same lines).
- **Decision**: the cache folder of Python is still left out of the script hash, file by file. **Rationale**: the hash must not change.
- **Decision**: `releaseOutputs` and `filesOutside` are declared in a header. **Rationale**: a test can call them; the assemble step needs a whole release otherwise.
- **Checked by reading**: `run-all` writes "done" for a stage after its outputs are hashed, so a refusal leaves the stage open and a resumed run repeats it.
