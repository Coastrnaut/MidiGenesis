# Research: MG-4228

## R1: What the run folder keeps of a stored brief

**Decision**: the list must be given or stand beside the run folder.
**Rationale**: `run.json` holds the arm with `sent_briefs` replaced by the hash of the list (src/ai/factory/factory_spec.cpp:101-111) and each
cell's `request_sha256`. `cells/NNN/request.txt` holds the whole request, but not where the brief begins and ends. So the brief itself can only
come from the list's files, and the kept hashes prove that they are the right ones.
**Alternatives considered**: cut the brief out of `request.txt` with the prompt sheet (it would prove the text, but needs a second reading of the
template and gives no link to the list); copy the briefs into new run folders (helps no finished run).

## R2: Why the cell is refused today

**Decision**: keep the check, feed it the stored brief.
**Rationale**: `recordFromCell` calls `assemblePrompt(sheet, pool brief)` and compares with `request_sha256`; with a stored brief the user text
differs, so it ends with `factory.from_cell_prompt`. `readArmCells` calls `assembleContinuity` with the stored text, its hash and the twist.
**Alternatives considered**: skip the check for such plans (the record could then name a wrong brief).

## R3: Which hash is `brief.sha256`

**Decision**: the hash of the stored brief's bytes.
**Rationale**: it is the brief that was sent; nothing in post, deliver, notes or the studio compares this field with the pool (searched in
src/orchestration, src/cli, src/ai/factory and src/gui on 654f8d38ed). `validateHeader` asks for 64 hex digits only.
**Alternatives considered**: keep the pool's hash and add the other (the header would say something that was not sent).

## R4: One brief or all

**Decision**: only the cell's own brief file is read.
**Rationale**: 1 changed file would else stop the filing of every other song of the run.
