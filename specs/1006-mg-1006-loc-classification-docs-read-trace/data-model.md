# Data model: MG-1006

- **ClassRow** (loc-classes.tsv): pattern, class (`source|test|generated|vendor|docs|spec|config|script`), note.
  Validation: unknown class name, duplicate pattern → input error (exit 2).
- **LocRow** (loc.tsv): path, class, language (`cpp|cmake|python|hash|text`), physical, nonblank, noncomment.
  Invariant: noncomment <= nonblank <= physical.
- **LocSummary**: per class and per language: files, physical, nonblank, noncomment; totals; `unknown=<n>`;
  final line `loc census: OK files=<n>` or `loc census: DEFECTS <n>`.
- **PurposeRow** (regex-purposes.tsv): file, digest, purpose, reviewer.
- **RegexRow** (regex.tsv): file, line, engine (`std`|`cmake`), pattern (escaped) or `<dynamic>`, digest, risk
  (`high|medium|low|unknown`), purpose or `unclassified`, needs_review (`yes`/empty). Sorted by risk then file, line.
- **RegexSummary**: counts per risk, per engine, unclassified count, `regex_* calls` per file, timing note
  `long-input timings: after the paid window`, final line `regex census: OK patterns=<n>`.
- **Unit**: file, target, output, include dirs. **Edge**: includer → included (resolved path or `unresolved:<name>`).
- **GraphSnapshot** (graph.tsv): `unit<TAB><output><TAB><file><TAB><target>` and `edge<TAB><includer><TAB><included>`
  rows (direct edges only, so the snapshot stays small on the repository), sorted; the digest (first 16 hex of its
  sha256) is in summary.txt.
- **Query result**: changed path → affected units/targets/tests, verdict `selected|full-gate`, reasons.
- **TraceRead**: reader, path (checkout-relative, `<outside>` or `<excluded>`), status, dynamic-only flag.
