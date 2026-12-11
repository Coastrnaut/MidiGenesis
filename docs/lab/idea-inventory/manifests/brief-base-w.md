WHOLE-DOCS ADDENDUM (owner via PM 12-11 ~12:20: inventory now covers the whole docs/ folder). Read inv-brief.md first; it still applies, with these changes:
- Read at commit 456df5f31 (not 58868b246): `git show 456df5f31:<path>`, sha256 from those bytes.
- Binaries (.mid .midi .wav .mp3 .png .jpg .pdf .zip etc.): coverage row only, read_in_full "n/a (binary)", 0 ideas.
- OUTCOME-BEARING files (anything holding paid-run or experiment results: result values, scores, cell outcomes, lane logs, listening verdicts on run outputs): do NOT read; coverage row with read_in_full "deferred: outcome-bearing until fill". When unsure, check only the first 30 lines; if results appear, stop and defer.
- Data files (json/csv/jsonl/tsv over 200 lines): schema-level read: keys/columns plus every free-text field (notes, todo, reason, comment, proposal) scanned for ideas; read_in_full "schema + free text".
- Idea status also checks Round 8 ids MG-1143..1204 / RP-188..238 and any later ids in the ledgers at 456df5f31.
