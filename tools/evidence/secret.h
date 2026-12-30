// The secret-like argument rule of scripts/experiments/studio.py `secret_like` (MG-737; MG-908 FR-008): redaction, not
// access control. Every mg_evidence command line is checked before dispatch; a hit is refused (exit 5,
// evidence.validation.secret_like) naming only the word position, and nothing runs or is written.
#pragma once

#include <optional>
#include <string>
#include <string_view>
#include <vector>

namespace mgevidence {

// 0-based index of the first secret-like word, else nullopt. Patterns: sk-ant-, sk- with 20+ [A-Za-z0-9_-], "bearer"
// followed by a token (any case), AKIA plus 16 [A-Z0-9]; a value after an option whose name ends in key, token,
// password or secret; a run of 40+ [A-Za-z0-9+=_-] with an upper-case letter, a lower-case letter and a digit that is
// not a 40- or 64-character lower-case hex digest.
std::optional<std::size_t> secretLike(const std::vector<std::string>& argv);

// MG-1324: the same rule on free text (one line of a record), by character tests only (no std::regex: record lines can
// be long). The word patterns above, plus the text form of the option-name part: a field or `name=`/`name:` whose name
// ends in key, token, password or secret followed by a string value of at least 8 characters that is not a 40- or
// 64-character lower-case hex digest.
bool secretLikeText(std::string_view text);

// MG-5348: only the four key shapes (sk-ant-, sk- with 20+, "bearer" with a value, AKIA with 16), without the rules for
// names and long runs, which ordinary song data can match. The same patterns as SECRET_TEXT in studio.py, on bytes.
bool keyShapedText(std::string_view text);

}  // namespace mgevidence
