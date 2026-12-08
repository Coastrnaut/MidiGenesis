// Python-compatible output for the entry analyses (MG-930..934, Round 7 M1 shared design D8): json.dumps with an
// indent (the run files of scripts/experiments use indent=1 and sort_keys=True), Python's round(x, n), and
// Path.write_text (text mode: "\n" becomes the platform line separator, as CPython does on the same platform).
#pragma once

#include "files.h"
#include "midigenesis/core/json.h"

#include <string>

namespace mgevidence::entries {

// json.dumps(v, indent=indent, sort_keys=True) with ensure_ascii and allow_nan (NaN, Infinity, -Infinity) as Python's
// defaults; mg::Json objects are sorted maps, so sort_keys is the only order available.
std::string pyDumps(const mg::Json& v, int indent);
// json.dumps(v, sort_keys=True) (separators ", " and ": ").
std::string pyDumpsLine(const mg::Json& v);
// round(x, digits): the correctly rounded decimal of the binary value, read back as a double.
double pyRound(double x, int digits);
// The text of a nested json.dumps(indent=1) value placed one level deeper: a space after every newline.
std::string indentTail(const std::string& text);
// Path(p).write_text(text, encoding="utf-8").
bool writeText(const fs::path& p, const std::string& text);

}  // namespace mgevidence::entries
