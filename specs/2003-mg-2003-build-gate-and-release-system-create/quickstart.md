# Quickstart: MG-2003

`ctest --preset agent-ninja-release -R "^governance\.hashed_files_lf$"` prints the success line of
[contracts/hashed-files-lf.md](contracts/hashed-files-lf.md).

An existing Windows checkout keeps its files as they are until they are written again. To renew them in a clean tree:
delete the folders `docs/lab` and `scripts/experiments`, then `git checkout -- docs/lab scripts/experiments`.

## Results (2026-12-21, slot 1, Windows, core.autocrlf=true)

- Before the pins (the fail check, SC-003): the script refused, 410 files changed their bytes in the checkout, for
  example `docs/lab/README.md` (stored 1e80fcc2cb, checked out b895cdd17d); recorded hashes of frozen files differed too.
- With the pins: `hashed files: OK (644 files, 8 recorded hashes, planted repository refused)`.
- Stored content (SC-002): after `git add --renormalize .` in a temporary index the tree identifier is the same,
  21070e022934c13c094302a55b1f55c7201e0bd4 before and after. No blob and no recorded hash changed.
- After merging main 343fd9281c (SC-001, SC-004): governance.hashed_files_lf, governance.frozen_files and
  governance.frozen_files_selftest pass.
