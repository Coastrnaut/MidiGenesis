# Quickstart: validating MG-1110

Prerequisites: the slot's Release build (`agent-ninja-release`) through the build token; tests through the test token.

1. Build `mg_evidence`.
2. Run `ctest --preset agent-ninja-release -R "^evidence\.r8_audit_" -j 4 --timeout 900` (token wrapper).
   Expected: six tests pass; `evidence.r8_audit_text` prints `pending: OA-3 OA-4 OA-6 (text_pending_research)`.
3. Manual check (optional, dev fixtures only):
   `mg_evidence audit measure --rules tests/evidence/audit/rules-rev-b.json --rules-sha256 <sha> --briefs
   tests/evidence/audit/briefs-text.json --a OA-7a --b OA-7b --json` shows T3 `9/9` / `63/63` and a `T3-a1a10` review
   flag.
4. Key file: put a 32-byte key outside any git tree (for example under `C:\GIT\MidiGenesis-tmp\...`); a key inside the
   repository is refused with `evidence.refused.key_in_tree`.

Never point the tool at out/r6-holdout, out/r6-evidence or MidiGenesis-out; corpora live in the research worktree's
out/corpus and are fingerprinted by the custodian only.
