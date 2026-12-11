# Data model: MG-1166

- **AllowlistFile** (`tools/repo_check/regex-allowlist.tsv`): first line `size N`; rows `path<TAB>function<TAB>comment<TAB>example`;
  `comment` and `example` non-empty; rows for eng-support tools routed elsewhere carry comment `MG-1099: <reason>`;
  row count must equal N and N must not exceed the recorded size.
- **DocsLabReader** (`tools/repo_check/docs-lab-readers.md`): table row `check | reads | fails when`.
- **ConversionRecord** (`evidence/conversions.tsv`): `path<TAB>sites<TAB>planted inputs<TAB>before sha256<TAB>after sha256`.
- **Finding**: `file:line: <rule>` with rules `pattern-outside-allowlist`, `allowlist-grew`, `entry-missing-comment`,
  `entry-missing-example`, `reader-without-row`.
