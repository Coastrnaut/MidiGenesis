// The reproducibility lint of `mg_evidence op freeze` (MG-959 seam, MG-959b scanner; port of studio.py
// lint_experiment, lint_file and dotted). The lint reports and never refuses: its findings ([{rule, file, line}],
// sorted by file, line, rule) go into prereg.lock.json. Rules: unseeded-random, wall-clock, unlisted-read,
// subprocess-or-socket and hash-order, over run.py and the modules of the experiment folder it imports.
//
// studio.py walks Python's ast; op_lint.cpp reads the same shapes from a token stream (imports, call chains with their
// dotted name and positional arguments, for and comprehension iterables). Declared difference (MG-959 amendment 001):
// a file Python cannot parse ends studio.py with an internal error naming the SyntaxError; the scanner raises an
// internal error only for an unterminated string or unbalanced brackets, with its own message.
#pragma once

#include "files.h"
#include "midigenesis/core/json.h"

#include <string>
#include <vector>

namespace mgevidence::op {

// One finding before sorting: rule id and 1-based line.
struct LintHit {
    std::string rule;
    int line = 0;
};

// lint_file over one source text: `folder` is the experiment folder, `listed` the resolved listed fixtures (the
// repository domain, lintListed). Throws std::runtime_error when the text cannot be tokenized.
std::vector<LintHit> lintSource(const std::string& text, const fs::path& folder, const std::vector<fs::path>& listed);

// The repository domain: each listed fixture path (relative to the root) resolved as (root / path).resolve().
std::vector<fs::path> lintListed(const fs::path& root, const std::vector<std::string>& listedFixtures);

// lint_experiment: run.py and the experiment-folder modules it imports; findings sorted by (file, line, rule).
mg::Json lintExperiment(const fs::path& folder, const fs::path& root, const std::vector<std::string>& listedFixtures);

}  // namespace mgevidence::op
