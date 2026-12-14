// MG-974 (the platform plan HC): test-only helpers shared by the converted corpus, taxonomy, holdout and E13 harnesses.
// Product-free (standard library plus tests/harness): the subjects (`midigenesis_studio_core studio corpus ...`, the
// retained `python -I scripts/experiments/corpus.py holdout unseal`, the experiment runner) are run as subprocesses;
// JSON is read with the test-only reader of tests/harness and written here in Python's json.dumps layout, so fixture
// files have the bytes the old Python harnesses wrote.
#pragma once

#include "json_canon.h"
#include "subprocess.h"

#include <filesystem>
#include <initializer_list>
#include <optional>
#include <string>
#include <utility>
#include <vector>

namespace r6t {

namespace fs = std::filesystem;
using mgh::JsonValue;

fs::path u8path(const std::string& s);
std::string text(const fs::path& p);  // UTF-8, generic separators
std::string envOr(const char* name);
std::string which(const std::string& name);  // shutil.which: PATH with the platform executable suffixes; "" if absent

// Files.
std::string readFile(const fs::path& p);                     // "" when unreadable
void writeFile(const fs::path& p, const std::string& bytes);  // creates parent folders
bool isFile(const fs::path& p);
std::vector<std::string> filesUnder(const fs::path& root);   // sorted relative paths with '/', files only
void removeTree(const fs::path& p);                          // clears read-only attributes first (git objects)
fs::path freshDir(const fs::path& base, const std::string& name);  // removed and created again
std::string replaceAll(std::string s, const std::string& from, const std::string& to);
bool contains(const std::string& hay, const std::string& needle);
std::string lf(std::string s);  // CRLF -> LF

// JSON.
std::optional<JsonValue> parse(const std::string& textValue);  // nullopt when not JSON
JsonValue J(const std::string& jsonText);                      // a literal (throws on a typo in the test)
JsonValue str(const std::string& s);
JsonValue num(long long v);
JsonValue boolean(bool b);
JsonValue null();
// Python json.dumps(v, sort_keys=True[, indent=N], ensure_ascii=...): indent < 0 is the one-line form (", " and ": ").
// Numbers are written as Python re-serialises what json.loads read: integers as spelled, floats in repr form
// ("1e5" -> "100000.0"). tight=true uses the (",", ":") separators (stored_subset.py canonical()).
std::string pyDumps(const JsonValue& v, int indent = -1, bool ensureAscii = true, bool tight = false);
std::string pyFloat(double d);  // Python float repr
const JsonValue* at(const JsonValue* v, const std::string& key);    // member or nullptr
const JsonValue* at(const JsonValue* v, std::size_t index);         // item or nullptr
std::string strOf(const JsonValue* v);                              // string value or "" (nullptr / other kind)
bool isStr(const JsonValue* v, const std::string& want);
bool isNum(const JsonValue* v, const std::string& spelling);        // number with this spelling
bool isTrue(const JsonValue* v);
bool isFalse(const JsonValue* v);
bool isNull(const JsonValue* v);
bool sameJson(const JsonValue* a, const std::string& expectedJson);  // canonical equality with a literal
double numOf(const JsonValue* v, double fallback = -1e300);

// corpus.py missing_local_sources, computed by the test (FR-008c): the source paths listed in
// <root>/scripts/experiments/corpus_sources.json that do not exist under root (recorded evidence is local only, owner
// 2026-12-05). The census and critique tests skip, saying so, when any is missing.
std::vector<std::string> missingLocalSources(const fs::path& root);

// Processes.
struct Proc {
    int code = -1;
    std::string out;
    std::string err;
    bool started = false;
};
Proc run(const std::string& program, const std::vector<std::string>& args, const fs::path& cwd = {}, double timeout = 300.0,
         const std::vector<std::pair<std::string, std::string>>& env = {});

// One `<studio exe> studio <args...> --json` call: the mg.studio.cli/1 envelope parsed.
struct Studio {
    Proc proc;
    std::optional<JsonValue> envelope;
    bool ok() const;
    const JsonValue* result() const;  // envelope.result or nullptr
    std::string errorCode() const;
    std::string errorMessage() const;
};
Studio studio(const std::string& exe, std::vector<std::string> args, const fs::path& cwd = {});

}  // namespace r6t
