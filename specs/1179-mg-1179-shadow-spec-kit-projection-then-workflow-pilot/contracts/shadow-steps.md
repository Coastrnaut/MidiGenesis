# Contract: shadow steps of `manual/_env/docs.py`

- `docs.py specs-guard --before`: writes `build/docs-inputs/specs-hashes.txt`; also runs the `spec-copy` scan over
  tracked files outside `specs/`. Exit 0, or 1 with `spec-copy` findings.
- `docs.py specs-guard --after`: recomputes and compares; exit 0, or 1 with one `specs-changed` finding per path.
- `docs.py projection`: writes one page per tracked spec folder under `build/docs-inputs/specs-pages/`; writes nowhere
  else; exit 0, or 2 on a missing input.
- `docs.py pilot-check --planted <folder>`: exit 0 when an amendment file in this feature's `amendments/` names the
  folder, else 1 with `pilot-unapproved`.
- Output lines: `file: record: rule: message` as in the MG-1171 contract. Time: projection under 60 s, guard under 30 s.
- The docs job order: `specs-guard --before`, `projection`, build, `specs-guard --after`.
