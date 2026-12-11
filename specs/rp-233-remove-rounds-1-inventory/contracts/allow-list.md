# Contract: allow-list.tsv (RP-233, shared with engineering B25/B27)

- UTF-8, LF, tab-separated. Line 1: `# RP-233 allow-list, walk commit <sha>`. Line 2: `kind	value	reason`. Then entries
  sorted by kind then value.
- `file`: the exact repository path may keep round terms in its name and text.
- `folder`: every tracked path starting with the value (which ends in `/`) may keep round terms.
- `name`: the bare string may appear in any live text or path (it is the name of a kept path); B27 should strip these
  names from a line before looking for round terms.
- Other-meaning rules B27 should apply in code, not as entries: a `.py` line containing `round(`, and lines containing
  "round trip", "round-trip", "round-robin", "round robin", "round number", "round up", "round down".
- Reasons: registration, frozen-json-named, hash-pin, deviations, this-inventory, parked, dated-record,
  literature-review-round, gated-spec, frozen-name.
- Engineering may add entries for code paths in its own file; this file covers docs/lab outside docs/lab/engineering only.
- Changes: a new walk replaces the file whole; entries are not edited by hand.
