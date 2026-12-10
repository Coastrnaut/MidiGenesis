# Contract: `midigenesis/ai/secret_scan.h` (MG-1031)

Namespace `mg::ai::secretscan`. Pure functions, no I/O, no Qt, thread-safe (session secrets are read through
`mg::ai::sessionSecrets()`).

```text
constexpr std::size_t kMaxRedactBytes = 8388608;   // above: withheld
constexpr std::size_t kMaxRun = 256;               // longer unbroken runs -> [long token]

std::string replaceListed(std::string_view text, const std::vector<std::string>& values, std::size_t minLen,
                          std::string_view placeholder, int* count);           // left to right, non-overlapping
std::string replaceLongRuns(std::string_view text, int* count);
std::string redactPatterns(std::string_view text, RedactionReport& r);         // passes 1..10 below, in order
enum class MaskProfile { Connect, Credential };
std::string maskKeys(std::string_view text, MaskProfile p, const std::vector<std::string>& values);
// Unicode helpers (return the byte length of the sequence at i, 0 when none)
std::size_t invisibleAt(std::string_view s, std::size_t i);
std::size_t unicodeSpaceAt(std::string_view s, std::size_t i);
```

`redactText` = `replaceListed` (policy + session secrets, min 4, `[secret]`) -> size check -> `replaceLongRuns` ->
`redactPatterns` -> personal terms.

## Two stages (implement finding, research R10)

`redactPatterns` runs the secret passes 1-5 with the retired grammar (ASCII whitespace, contiguous class runs, literal
JSON names, `=`/`:` only, unquoted api-key values, the case-insensitive `"[secret]"` lookahead skip, no unterminated JSON
value, a backslash before a line break fails the JSON match), then passes 6-10, then passes 1-5 again with the added
forms (marked I, U, the full-width separators, quoted values and the JSON rules of FR-008), then the split-tail rule:
a placeholder written earlier and followed directly by continuation units (I) and more `[A-Za-z0-9._~+/=-]` bytes takes
that tail (not counted again). Stage 1 therefore equals the retired output exactly; stage 2 only sees what stage 1 left,
so an added form can never swallow the start of a form the retired passes caught. The mask profiles do the same: the
retired rules first, then the added forms, then the split-tail rule (Credential).

## Free-text passes (each over the output of the previous; leftmost, greedy, non-overlapping)

Notation: `ws` = ASCII space, `\t`, `\n`, `\v`, `\f`, `\r` (plus Unicode spaces where marked U); `tok(C)` = maximal run of
class `C`, continued through invisible format characters and invalid UTF-8 bytes (marked I); `icase` = ASCII
case-insensitive.

1. JSON credential -> `"[secret]"`: `"` NAME `"` ws* `:` ws* `"` VALUE `"`, where NAME decodes (JSON escapes) to one of
   x-api-key, api_key/api-key/apikey, access_token, refresh_token, auth_token, api_token, id_token, bearer_token,
   session_token, password, passwd, secret, client_secret, authorization (icase); VALUE is a JSON string body (`\` + any
   byte is one unit). Skipped when VALUE is exactly `[secret]`. Unterminated VALUE: replaced to the end of the text.
   The prefix `"NAME"<ws>:<ws>` is kept.
2. `sk-ant-` + tok(`[A-Za-z0-9_-]`, I) with >= 8 class characters -> `[secret]`. No start boundary.
3. Third-party (start boundary: text start or a character not in `[A-Za-z0-9_-]`, kept): `sk-` + tok(`[A-Za-z0-9_-]`, I) >= 20;
   `gh` + one of `pousr` + `_` + tok(`[A-Za-z0-9]`, I) >= 20; `AKIA` + exactly 16 of `[0-9A-Z]`; `xox` + one of `abprs` +
   `-` + tok(`[A-Za-z0-9-]`, I) >= 10 -> `[secret]`.
4. Bearer: `bearer` (icase) ws+ (U) tok(`[A-Za-z0-9._~+/=-]`, I) >= 8 -> `[secret]` (the word, spaces and token).
5. API-key form: optional `x-` (icase) + `api` + optional `_`/`-` + `key` (icase) ws* (U) separator (`=`, `:`, U+FF1A,
   U+FF1D) ws* (U) VALUE -> `[secret]` (the whole form). VALUE = `[^ws,;"']+` as today, or a quoted string (`"` or `'`,
   to its closing quote or the end of the text).
6. E-mail -> `[email]`: `[A-Za-z0-9._%+-]+` `@` `[A-Za-z0-9.-]+` `.` `[A-Za-z]{2,}` with regex semantics (R2).
7. File URL (icase `file:` + 2 or 3 `/`) + `[^ws"'<>|]*` -> `[path]`.
8. UNC `\\` + `[A-Za-z0-9._$-]+` + `\` + `[^ws"'<>|]*` -> `[path]`.
9. Drive (boundary: start or not `[A-Za-z0-9_]`, kept) `[A-Za-z]` `:` (`\` or `/`) `[^ws"'<>|]*` -> `[path]`.
10. Home (boundary: start or one of ws `(` `[` `{` `"` `'` `=` `,` `:` `;`, kept) `~/` + `[^ws"'<>|]*`, or `/` + one of
    home, Users, root, tmp, var, mnt, opt, etc, srv, media + optional (`/` + `[^ws"'<>|]*`) -> `[path]`; then absolute
    Unix (same boundary) `/` seg `/` seg `[^ws"'<>|]*` with seg = `[A-Za-z0-9._-]+` -> `[path]`.

Counts: passes 1-5 add to `secrets`, 6 to `emails`, 7-10 to `paths`, one per replacement.

## Mask profiles

- Connect: given key (trimmed, if non-empty) and session secrets -> `[REDACTED]`; `sk-ant-` + every byte up to the first
  ws, `"`, `'`, `,`, `}` (I) -> `[REDACTED]`; `bearer ` (icase, one space; U space accepted) then the token to the same end
  set, unless it is already `[REDACTED]` -> prefix kept + `[REDACTED]`.
- Credential: listed values (trimmed, >= 4) and session secrets -> `[REDACTED]`; `sk-ant-` + tok(`[A-Za-z0-9_-]`, I) >= 4;
  `bearer` (icase) ws+ (U) kept + `[^ws"',;]+` -> `[REDACTED]`; `x-api-key` (icase) ws* `[:=]` ws* kept + `[^ws"',;]+`.
- Limit: text over 8 MiB -> `[REDACTED]`.

## Guarantees

- Each pass reads each input byte a bounded number of times (anchor attempts are bounded by disjoint runs); no recursion.
- Never throws (allocation failure aside, as any string function).
- Outputs equal the retired regex outputs on every input that contains none of the new-rule forms and no run over 256.
