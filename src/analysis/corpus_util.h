#pragma once
// MG-913: helpers shared by the corpus sources (corpus.cpp, corpus_attributes.cpp, corpus_taxonomy.cpp,
// corpus_holdout.cpp). Private to mg_core. The loader works with exceptions internally and turns them into Result
// errors at the public functions.
#include <filesystem>
#include <stdexcept>
#include <string>
#include <vector>

#include "midigenesis/core/json.h"
#include "midigenesis/core/result.h"

namespace mg::analysis::corpus::detail {

namespace fs = std::filesystem;

struct CorpusError : std::runtime_error {
    std::string code;
    CorpusError(std::string c, const std::string& m) : std::runtime_error(m), code(std::move(c)) {}
};

[[noreturn]] inline void fail(const std::string& code, const std::string& message) { throw CorpusError(code, message); }

// The raw bytes of a file; corpus.io when it cannot be read.
std::string readBytes(const fs::path& p);
// The file as text with CRLF -> LF (Python read_text: universal newlines).
std::string readTextLf(const fs::path& p);
// json.loads of a file; corpus.io / corpus.parse.
Json readJson(const fs::path& p);
// json.loads of each non-blank line (Python splitlines + strip).
std::vector<Json> readJsonl(const fs::path& p);
// Python splitlines() of LF/CR/CRLF text (no line terminators kept).
std::vector<std::string> splitLines(const std::string& text);
// sha256 of the raw bytes / of the bytes with CRLF -> LF.
std::string sha256Of(const fs::path& p);
std::string sha256LfOf(const fs::path& p);

// Python truthiness of a JSON value (None, False, 0, 0.0, "", [] and {} are false).
bool truthy(const Json& v);
// Python `a == b` for JSON values (numbers by value: 1 == 1.0).
bool pyEqual(const Json& a, const Json& b);
// `a or b`.
inline const Json& orElse(const Json& a, const Json& b) { return truthy(a) ? a : b; }
// str(v) and repr(v) as Python prints them inside f-strings / messages.
std::string pyStr(const Json& v);
std::string pyRepr(const Json& v);
// Python str.strip() for ASCII whitespace.
std::string strip(const std::string& s);
// str.split() on whitespace.
std::vector<std::string> splitWs(const std::string& s);

// The path relative to root in POSIX form (Path.relative_to(root).as_posix()).
std::string relOf(const fs::path& root, const fs::path& p);
// UTF-8 path helpers.
fs::path pathOf(const std::string& utf8);
std::string utf8Of(const fs::path& p);
// The absolute, normalised form of a UTF-8 path.
fs::path absoluteOf(const std::string& utf8);
// Sorted as Python sorts Path objects (component lists compared element by element).
void sortPaths(std::vector<fs::path>& paths);

// Refuses a path naming the sealed holdout or its backup (corpus.holdout_path).
void guardPath(const fs::path& p);

// Json helpers.
inline Json jint(std::int64_t v) { return Json(v); }
Json tallyOf(const std::vector<std::string>& values);

}  // namespace mg::analysis::corpus::detail
