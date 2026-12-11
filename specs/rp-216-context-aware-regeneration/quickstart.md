# Quickstart: re-check RP-216

1. The protocol lists 4 fixtures with blob hashes, 24 regions, seeds 7201..7205 and arms A and B.
2. Measures P1-P3, D_lock, S1-S3 each have formula, direction and planted clean/broken case.
3. `grep -n -i "RC1\|study400\|400 USD" docs/lab/research-review-audit/after-t6/rp216-context-aware-regeneration.md` → only exclusion text, no input.
4. `git log -1 --format=%h -- docs/lab/research-review-audit/after-t6/rp216-context-aware-regeneration.md` → protocol sha earlier than the run log.
5. `grep -c "\- \[ \]" specs/rp-216-context-aware-regeneration/checklists/*.md` → 0 each.
