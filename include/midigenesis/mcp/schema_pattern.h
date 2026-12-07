#pragma once
// JSON Schema `pattern` matching with toolset-independent anchors (chore C5, Round 6).
//
// JSON Schema 2020-12 evaluates `pattern` as an ECMA-262 regular expression without flags, searched anywhere in the
// string: `^` and `$` anchor only at the start and the end of the whole string. Some MSVC STL versions treat `^` and `$`
// in std::regex::ECMAScript as line anchors (multiline), so "ab\ncd" matched ^[a-z]+$ on one toolset and not on another.
// These helpers never rely on the STL's anchor behaviour when the subject contains a line terminator:
//   - a pattern with no unescaped ^ or $ outside a character class is searched as is;
//   - a pattern whose only anchors are a leading ^ and/or a trailing $ (no top-level alternation) drops them and uses
//     whole-string match (^X$), a match continuous from the start (^X) or a match of some suffix (X$);
//   - any other anchor placement (inside a group, after an alternation bar, mid-pattern) matches nothing when the subject
//     contains a line terminator (\n, \r, U+2028, U+2029), the conservative refusal for a validator.
// Subjects without a line terminator are searched as is; both anchor readings agree on them. Toolservice layer: no Qt.
#include <string>

namespace mg::mcp {

// True when `pattern` compiles as an ECMAScript regular expression; otherwise false with the reason in *error.
bool schemaPatternCompiles(const std::string& pattern, std::string* error = nullptr);

// True when `pattern` finds a match in `subject` under the JSON Schema semantics above. A pattern that does not compile
// matches nothing. Thread-safe; compiled patterns are cached.
bool schemaPatternFinds(const std::string& pattern, const std::string& subject);

}  // namespace mg::mcp
