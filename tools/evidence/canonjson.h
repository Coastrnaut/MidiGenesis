// Python-compatible JSON text for mg_evidence (MG-906, Round 7 G1). The evidence pipeline it replaces writes JSON
// with Python's json module in three fixed forms; this writer reproduces those bytes from mg_core's mg::Json (whose
// objects are sorted maps, so key order equals Python's sort_keys=True: UTF-8 byte order is code point order).
//
//   Form::Pretty        json.dumps(v, indent=2, sort_keys=True) + "\n"            (non-ASCII as \uXXXX)
//   Form::Compact       json.dumps(v, sort_keys=True, separators=(",", ":"), ensure_ascii=False)
//   Form::CompactAscii  json.dumps(v, sort_keys=True, separators=(",", ":"))
//   Form::PrettyUnicode json.dumps(v, indent=2, sort_keys=True, ensure_ascii=False)  (MG-912; no trailing LF)
//   Form::Indent1       json.dumps(v, indent=1, sort_keys=True)                      (MG-912; no trailing LF)
//   Form::Spaced        json.dumps(v, sort_keys=True)                                (MG-956; ", " and ": ", no LF)
//
// Floats follow Python repr (shortest round trip; fixed notation for decimal exponents -4..15, else d.ddde+XX).
// A non-finite float throws CanonError (Python's allow_nan=False); from dumps() its message ends with " at <path>", the
// JSON-pointer-like path of the value ("/secondary/thresholds/A/k"). Invalid UTF-8 in a string throws CanonError.
#pragma once

#include "midigenesis/core/json.h"

#include <optional>
#include <stdexcept>
#include <string>
#include <string_view>

namespace mgevidence {

enum class Form { Pretty, Compact, CompactAscii, PrettyUnicode, Indent1, Spaced };

struct CanonError : std::runtime_error {
    using std::runtime_error::runtime_error;
};

std::optional<Form> formFromName(std::string_view name);
const char* formName(Form f);

std::string pyFloatRepr(double d);
std::string dumps(const mg::Json& v, Form form);

// Parses JSON text as Python's json.loads would for the value range the pipeline writes; nullopt with a message on a
// syntax error, invalid UTF-8 or an integer outside the signed 64-bit range.
std::optional<mg::Json> parseJson(std::string_view text, std::string* error = nullptr);

}  // namespace mgevidence
