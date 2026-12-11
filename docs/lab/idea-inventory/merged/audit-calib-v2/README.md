# Calibration audit v2 (masked)

Purpose: the same 45 calibration passages as v1 (`../audit-calib/`), rebuilt for a reader from a different model (Codex), so the calibration does not rest on one model family.

Method:
- Source: the v1 packet's 45 blocks (K01..K45), passage and candidate text unchanged in content.
- Masked: file paths and names, branch names, commit ids and content hashes, work-item, plan and idea ids, and acceptance-case, finding and experiment ids. Each becomes a neutral token (DOC-n, BRANCH-n, REV-n, HASH-n, ITEM-n, CASE-n), consistent within a block only. The packet says the masking is deliberate.
- Stripped: the "Ledger text ... at sha" line and the per-passage path@sha header. v1 already carried no crosswalk code, prior verdict, reader name, stratum or dedup note; none were added.
- Kept in full: behaviour, acceptance text (not shortened) and any contradictory evidence in each passage and candidate.
- Re-randomised: new block ids C01..C45 in shuffled order and a fresh candidate letter order in each block, seed 20261217.
- Sealed outside the repository: the locator table (new block, old block, path@sha:lines, new letter, item id, old letter) at C:/GIT/MidiGenesis-tmp/sealed-keys/audit-calib-v2-locators.tsv; hashes and seed in SEAL.txt. The v1 key is reused unchanged through the old block and old letter.
- Instructions, verdict options (a, b, c, none, abstain) and the answer TSV columns are the same as v1.

Reader eligibility:
- The two v1 readers were same-model Claude subagents who saw the v1 packet.
- v2 is for a reader who has seen neither the v1 packet nor any research or engineering mapping of these passages.
- v1 is committed on research/paper and may have been synced to review/discovery, so a reader who has read it is not fresh.
