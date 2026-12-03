# Quickstart validation: RP-155

Run from the worktree root `C:/GIT/MidiGenesis/.claude/worktrees/research-paper` with `python -I`:

1. `redteam-C18.json` parses; has 4 reasons, each with verdict in {stands,narrow,concede,drop}, non-empty
   proposed_wording and must_answer.
2. Every JSONL line in `search-log-redteam-C18.jsonl` parses and has `rp == "RP-155"` and a `source`; distinct queries
   per reason >= 8.
3. CSV header matches the contract; stance/decision values valid; excludes have reasons; per-reason base-rate counts in
   the JSON equal CSV counts.
4. For each evidence entry, sha256 of `pdf_path` equals `cache_sha256`; `quote` has < 15 words.
5. `git status --short` shows changes only in the spec dir and the three lit files (docs/pdf is ignored and shared).
