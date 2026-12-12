# Contract: `midigenesis/core/simple_id.h` (MG-1032)

Namespace `mg::ids`. Qt-free, no I/O, never throws.

```text
bool isLowerHex(std::string_view s, std::size_t digits);                       // exactly `digits` of [0-9a-f]
bool isPrefixedHex(std::string_view s, std::string_view prefix, std::size_t digits);
Result<std::uint64_t> parseNumbered(std::string_view s, std::string_view prefix, int minDigits, int maxDigits);
Result<std::uint64_t> parseFeatureId(std::string_view s);                       // "MG-", 3..18
Result<std::uint64_t> parseExperimentId(std::string_view s);                    // "E", 2..3
```

`parseNumbered` errors (code `id.malformed`, message `<what> '<printable s>': <reason>`; non-printable bytes shown as
`\xNN`):

- `empty`
- `expected prefix '<prefix>'` (case-sensitive)
- `character at byte <N> is not an ASCII digit`
- `expected <min>..<max> digits` (or `expected <n> digits`)
- `leading zero`
- `out of range` (cannot happen within 18 digits; kept for wider callers)

# Contract: regex census `--reviewed-files`

`mg_repo_check regex-census --purposes TSV --out DIR [--files LIST] [--reviewed-files A,B,...]`. For each named file
(repository-relative, `/` separators), every pattern row without a purpose row is a defect line
`regex-census: unreviewed pattern in <file>:<line> digest <digest>`; exit 1 (defects). A named file that does not exist
is a defect too. Without the option, behaviour is unchanged.

# Contract: MGL schema pattern keyword bounds

See data-model.md. Codes: `mgl.jsonschema.unsupported` (existing) and `mgl.jsonschema.pattern_bound` (new).
