# Research: MG-848 (R6-272)

## R1 Regex engine for the rule files

- Decision: `std::regex` (ECMAScript) for the patterns read from `dependency-rules.json`; hand-written scanners for
  the script-internal patterns that need lookbehind (sentence splitting) or backreferences (raw string delimiter).
- Rationale: every rule pattern uses `^ $ \b \s \w`, classes, groups `(?:)` and alternation, which ECMAScript and
  Python share. The rules file is data that people edit, so it must stay a regex.
- Alternatives: a vendored regex library (not allowed: no download, standard C++ only).

## R2 Python text semantics that change defect lines

- Decision: reproduce universal newlines, `str.splitlines`, code-point slicing and Unicode `strip()`, and Windows
  path sort order in `gov_text.h`.
- Rationale: defect excerpts (`sentence.strip()[:110]`, `ln.strip()[:140]`) and line numbers appear in the parity
  digest.

## R3 Data shared with scripts outside the batch

- Decision: private verbatim copies (blanket phrases in guide_facts_check.py; claim patterns in the C++ check).
- Rationale: same rule MG-844 and MG-847 apply; the owners' batches (MG-849, MG-847/855) port the readers later.

## R4 Threat model header

- Decision: keep the header naming the Python generator; byte-identical rendering.
- Rationale: MG-844 precedent; parity on the committed file.
