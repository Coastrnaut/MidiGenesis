// The secret-like argument rule of scripts/experiments/studio.py `secret_like` (MG-737; MG-908 FR-008): redaction, not
// access control. Every mg_evidence command line is checked before dispatch; a hit is refused (exit 5,
// evidence.validation.secret_like) naming only the word position, and nothing runs or is written.
#pragma once

#include <optional>
#include <string>
#include <vector>

namespace mgevidence {

// 0-based index of the first secret-like word, else nullopt. Patterns: sk-ant-, sk- with 20+ [A-Za-z0-9_-], "bearer"
// followed by a token (any case), AKIA plus 16 [A-Z0-9]; a value after an option whose name ends in key, token,
// password or secret; a run of 40+ [A-Za-z0-9+=_-] with an upper-case letter, a lower-case letter and a digit that is
// not a 40- or 64-character lower-case hex digest.
std::optional<std::size_t> secretLike(const std::vector<std::string>& argv);

}  // namespace mgevidence
