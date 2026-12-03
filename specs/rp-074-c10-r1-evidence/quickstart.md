# Quickstart: validate RP-074 (C10-R1)

From `C:/GIT/MidiGenesis/docs/lab/paper` (Python `-I`):

1. `python -I -c "import json;d=json.load(open('lit/C10.json',encoding='utf-8'));r=d['reasons'][0];print(r['id'],len(r['links']),len(r['contrary']),[(e['work_key'],e.get('merged_from')) for e in r['links']+r['contrary']])"`
   should print C10-R1 with merged entries marked `scout-sys` or `scout-contra`.
2. For each merged entry, compare `cache_sha256` with `sha256sum ../../pdf/<cache_file>`; they must be equal.
3. Count the sentences in `argument_note`: 4 or fewer; `argument_note_revision` is 4.
4. Every merged entry has `music_domain` and `revision: 3`.
5. `grep C10-R1 lit/screening-C10.csv` shows one row per candidate; `grep RP-074 lit/search-log-C10.jsonl` shows the
   lookups.
6. Reasons C10-R2..R4 are unchanged by RP-074 (diff their JSON dumps against the pre-edit snapshot in the scratch
   directory).
7. Optional, lead only: `python -I tools/integrate.py` after the re-review.

## Results

Run 2026-12-03 (RP-074 implement):

- Candidates: 5 of 5 screened (SC-001); 0 dropped; 0 duplicates.
- Counted (unchanged, from the matrix): 4 links (1 direct, PAPILLON); 2 contrary.
- Newly merged links, awaiting re-review: 2, both direct (LLM-Redactor arXiv 2604.12064; PoPETs
  doi:10.56553/popets-2026-0015).
- Newly merged contrary, awaiting re-review: 3 (POMACS doi:10.1145/3788097; arXiv 2606.10173; Ollama in the Wild, key
  moved to doi:10.1145/3777912.3839823, directness relabelled direct, merged_from scout-contra).
- SC-002 met: 6 counted plus merged supporting links, 3 direct (1 counted, 2 merged).
- Steps 1-6 pass: sha256 equal for all 5; every merged entry has `music_domain` false and revision 3; note 4 sentences,
  `argument_note_revision` 4; 5 screening rows and 4 log lines tagged RP-074; CSV 7 columns throughout; C10-R2..R4 and
  claim-level fields unchanged.
- Corrections: LLM-Redactor and POMACS locator pages; LLM-Redactor's by-construction zero no longer worded as a
  finding; POMACS "without authentication by default" dropped (not in the abstract).
- Status: implemented, awaiting re-review.
