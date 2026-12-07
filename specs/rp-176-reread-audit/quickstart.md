# Quickstart: RP-176 re-read audit

Prerequisites: worktree C:/GIT/MidiGenesis/.claude/worktrees/research-paper; `pdftotext` on PATH; cached PDFs under
C:/GIT/MidiGenesis/docs/lab/pdf and out/paper-cache.

1. Pin: lead adds `_pin` to docs/lab/paper/archive/reread-audit/manifest.json, then
   `python -I docs/lab/paper/tools/reread_audit.py pin-check` -> exit 0, 373 counted pairs.
2. Reader for claim CXX: `python -I docs/lab/paper/tools/reread_audit.py cites CXX` for the citation lines;
   for each link `pdftotext -layout -f N -l N <pdf> -` per page; write docs/lab/paper/archive/reread-audit/reread-CXX.json; then
   `python -I docs/lab/paper/tools/reread_audit.py check CXX` -> exit 0.
3. After all readers: `python -I docs/lab/paper/tools/reread_audit.py check --complete` -> `covered=373/373
   missing=0 duplicated=0 extra=0 files=20/20`, exit 0.
4. Lead applies fixes (lit/CXX.json, manuscript.md, wording_log), round-14 reviews where `changes_counted`.
5. From docs/lab/paper: `python -I tools/integrate.py`; then
   `python -I tools/build_sources.py --offline --pdf-dir C:/GIT/MidiGenesis/docs/lab/pdf` -> sources summary
   `counted_links_hash_verified == counted_links`.
6. `python -I docs/lab/paper/tools/reread_audit.py counts --markdown` -> table pasted into
   docs/lab/paper/archive/reread-audit/reread-summary.md; summary counted total equals evidence-register counted total.
7. `grep -c "\- \[ \]" specs/rp-176-reread-audit/checklists/*.md` -> 0 for every file.
