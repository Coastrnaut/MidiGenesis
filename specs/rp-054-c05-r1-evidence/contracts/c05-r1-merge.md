# Contract: C05-R1 merge (worker → lead re-review)

Extends `specs/rp-001-evidence-round2/contracts/reason-evidence.md`.

After implement, C05-R1 in `lit/C05.json` satisfies:
1. every entry with `revision: 3` and `merged_from` has: identity confirmed (search-log line), `cache_sha256` equal to
   the sha256 of `docs/pdf/<cache_file>`, `access: "full_text"`, a locator the worker read;
2. no work_key (or preprint/published twin) appears twice in C05-R1 links;
3. `argument_note` has at most 4 sentences, cites only matrix-counted links or entries merged here, and names the
   strongest counterevidence;
4. either a direct link (umbrella definition) is present, or `no_direct_search` lists at least 6 queries over at least
   2 sources;
5. each of the 3 candidates has exactly one screening row for C05-R1;
6. `revised_text` is unchanged; any proposed rewording is a `wording_log` entry.
The lead's re-review decides counting; the worker never edits `claim-evidence-matrix.csv` or review files.
