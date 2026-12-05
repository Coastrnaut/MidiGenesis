#pragma once
// Python-compatible text and JSON support for the UX checks of batch R6-268 (MG-844): the ported scripts read files
// with universal newlines, keep JSON key order (Python dicts), write `json.dumps(indent=N, ensure_ascii=False)` and
// print Python reprs and `json` error messages inside defect lines. Parity with those scripts needs the same bytes, so
// this header offers an order-preserving JSON value with a Python-style parser and writer plus small Python helpers.
// Standard C++20 only; no subcommand is registered here.
#include <cstdint>
#include <filesystem>
#include <optional>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

namespace mg::repo_check::ux {

namespace fs = std::filesystem;

// Order-preserving JSON value (insertion order like a Python dict).
struct PJ {
    enum class T { Null, Bool, Int, Float, Str, Arr, Obj };
    T t = T::Null;
    bool b = false;
    std::int64_t i = 0;
    double d = 0.0;
    std::string s;
    std::vector<PJ> a;
    std::vector<std::pair<std::string, PJ>> o;

    static PJ string(std::string v);
    static PJ integer(std::int64_t v);
    static PJ boolean(bool v);
    static PJ arr(std::vector<PJ> v = {});
    static PJ obj();
    static PJ strList(const std::vector<std::string>& v);

    bool isNull() const { return t == T::Null; }
    bool isStr() const { return t == T::Str; }
    bool isArr() const { return t == T::Arr; }
    bool isObj() const { return t == T::Obj; }
    bool isBool() const { return t == T::Bool; }

    const PJ* get(std::string_view key) const;  // nullptr when missing or not an object
    PJ* get(std::string_view key);
    bool has(std::string_view key) const { return get(key) != nullptr; }
    PJ& set(const std::string& key, PJ v);  // Python d[key] = v (keeps the position of an existing key)
    bool erase(std::string_view key);
    void push(PJ v) { a.push_back(std::move(v)); }

    // dict.get(key, default) for string values; other value types give `def`.
    std::string str(std::string_view key, const std::string& def = {}) const;
    bool truthy() const;  // Python bool()
    const std::vector<PJ>& list() const;  // the array, or an empty list
};

bool pyEqual(const PJ& x, const PJ& y);  // Python ==: dicts ignore order, True == 1, 1 == 1.0
// json.dumps(v, indent=indent, ensure_ascii=False); indent < 0 gives the compact default separators (", ", ": ").
std::string dumps(const PJ& v, int indent);
std::string canonical(const PJ& v);  // json.dumps(v, sort_keys=True)

struct Parsed {
    std::optional<PJ> value;
    std::string error;  // Python json.JSONDecodeError text, e.g. "Expecting value: line 1 column 1 (char 0)"
};
Parsed parse(std::string_view text);

std::string pyStr(const PJ& v);                              // str(v)
std::string pyRepr(std::string_view s);                      // repr(str)
std::string pyReprList(const std::vector<std::string>& v);   // repr(list of str)
std::string nativePath(const fs::path& p);                   // str(Path) on this platform
std::string notFoundError(const fs::path& p);                // OSError text of a missing file

// Reading like Path.read_text(encoding="utf-8"): CRLF and CR become LF. nullopt when it cannot be read.
std::optional<std::string> readUniversal(const fs::path& p);
bool writeLf(const fs::path& p, std::string_view text);  // write_text(..., newline="\n") (creates folders)

// Files of `dir` (not recursive) whose name satisfies `match`, sorted like Python sorted(Path) on Windows
// (case-insensitive) and by name elsewhere.
std::vector<fs::path> listDir(const fs::path& dir, bool (*match)(const std::string& name));

// Python character classes on ASCII (bytes >= 0x80 count as word characters, never as whitespace).
bool isWord(char c);
bool isSpace(char c);
bool isDigit(char c);
bool isUpper(char c);
bool isLower(char c);
bool isAlpha(char c);
bool isAlnum(char c);
std::string pyStrip(std::string_view s);
std::string pyLower(std::string_view s);
std::size_t codePoints(std::string_view s);
std::size_t skipSpace(std::string_view s, std::size_t pos);
std::size_t wordEnd(std::string_view s, std::size_t pos);  // end of the \w run starting at pos
std::string replaceAll(std::string s, std::string_view from, std::string_view to);
std::string join(const std::vector<std::string>& v, std::string_view sep);
bool startsWith(std::string_view s, std::string_view p);
bool endsWith(std::string_view s, std::string_view p);

}  // namespace mg::repo_check::ux
