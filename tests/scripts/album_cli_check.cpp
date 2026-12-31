// MG-629 process test workspace.album_cli: the album layer through the real midigenesis_ws executable and the SQLite
// workspace store. Converted to C++ by MG-969 (Round 7 HA; was album_cli_check.py); the program is driven as a process
// only, JSON is read with the test-only reader and hashes use the test-only sha256 of tests/harness.
// Checks: create a workspace, save the 4-track fixture album (shuffled order, planned tracks), add the 4 P0 plans as
// tracks (each stores its song branch and the album revision together), sequence (preview changes nothing; apply needs
// the current token and is refused as stale with an old one, exit 7), check the arc (pass, three readings and the
// margin per track), history, round trip after reopening (canonical album bytes unchanged: the album object written
// with sorted keys, "," and ":" separators, raw UTF-8 and Python number spelling, then hashed), export the folder
// (4 .mid, 4 .mgl, manifest.json with matching SHA-256; existing folder refused without --overwrite; a folder inside
// the workspace refused). A document missing a field the old check indexed ends the run with a FAIL line (the old check
// raised). Prints "album_cli_check: OK" on success; exits 1 with "FAIL ..." lines otherwise.
// MG-4721 (ALB-047..ALB-058): a target that holds the workspace (its parent, a link to it, other letter case, a song or
// candidate export folder) is refused with every file unchanged; a link target is refused; a person's <out>.mgold and
// <out>.mgtmp0 survive an overwrite; a failed set-aside changes nothing (Windows); a failed final removal is named (POSIX).
// Usage: mg_core_tests album_cli_check WS_EXE FIXTURE_DIR WORK_DIR
// Assertion map: specs/969-mg-969-convert-cli-checks/evidence/album_cli_check.assertion-map.md
#include "files.h"
#include "json_canon.h"
#include "mg_test_main.h"
#include "subprocess.h"

#include <algorithm>
#include <chrono>
#include <charconv>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <filesystem>
#include <functional>
#include <fstream>
#include <map>
#include <optional>
#include <string>
#include <thread>
#include <utility>
#include <vector>

#ifndef _WIN32
#include <sys/stat.h>
#include <unistd.h>
#else
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#endif

namespace fs = std::filesystem;

namespace {

using mgh::JsonValue;

int g_fails = 0;

void check(bool cond, const std::string& id, const std::string& what) {
    if (!cond) {
        ++g_fails;
        std::printf("FAIL %s\n", what.c_str());
        std::fflush(stdout);
        (void)id;
    }
}

struct Missing {
    std::string id;
    std::string field;
};

std::string text(const fs::path& p) {
    const std::u8string u = p.u8string();
    return std::string(u.begin(), u.end());
}

fs::path u8path(const std::string& s) { return fs::path(std::u8string(s.begin(), s.end())); }

struct Out {
    int code = -1;
    std::string out;
    std::string err;
};

Out run(const std::string& exe, std::vector<std::string> args) {
    mgh::RunSpec spec;
    spec.program = exe;
    spec.args = std::move(args);
    spec.timeoutSeconds = 300;
    const auto r = mgh::run(spec);
    return {r.exitCode, r.out, r.err};
}

struct JsonOut {
    int code = -1;
    std::optional<JsonValue> doc;  // nullopt: not JSON (err then holds stdout + stderr)
    std::string err;
};

JsonOut runJson(const std::string& exe, std::vector<std::string> args) {
    args.push_back("--json");
    const Out r = run(exe, std::move(args));
    try {
        return {r.code, mgh::parseJson(r.out), r.err};
    } catch (const mgh::JsonError&) {
        return {r.code, std::nullopt, r.out + r.err};
    }
}

bool truthy(const JsonValue& v) {
    switch (v.kind) {
        case JsonValue::Kind::Null:
            return false;
        case JsonValue::Kind::Bool:
            return v.boolean;
        case JsonValue::Kind::Number:
            try {
                return std::stod(v.text) != 0.0;
            } catch (...) {
                return true;
            }
        case JsonValue::Kind::String:
            return !v.text.empty();
        case JsonValue::Kind::Array:
            return !v.items.empty();
        case JsonValue::Kind::Object:
            return !v.members.empty();
    }
    return false;
}

bool truthy(const std::optional<JsonValue>& v) { return v && truthy(*v); }

// v[key] of the old check: a missing member (or indexing a non-object) ends the run.
const JsonValue& need(const JsonValue& v, const std::string& key, const std::string& id) {
    const JsonValue* m = v.find(key);
    if (!m) {
        throw Missing{id, key};
    }
    return *m;
}

const JsonValue& need(const std::optional<JsonValue>& v, const std::string& key, const std::string& id) {
    if (!v) {
        throw Missing{id, key};
    }
    return need(*v, key, id);
}

bool isString(const JsonValue& v, const std::string& s) { return v.kind == JsonValue::Kind::String && v.text == s; }
bool isTrue(const JsonValue& v) { return v.kind == JsonValue::Kind::Bool && v.boolean; }

double num(const JsonValue& v) {
    if (v.kind != JsonValue::Kind::Number) {
        return std::nan("");
    }
    try {
        return std::stod(v.text);
    } catch (...) {
        return std::nan("");
    }
}

bool numberIs(const JsonValue& v, double want) { return num(v) == want; }

std::string shown(const std::optional<JsonValue>& doc, const std::string& err) {
    return truthy(doc) ? mgh::canonical(*doc) : err;
}

std::vector<std::string> strings(const JsonValue& list, const std::string& member, const std::string& id) {
    std::vector<std::string> out;
    for (const auto& x : list.items) {
        out.push_back(member.empty() ? x.text : need(x, member, id).text);
    }
    return out;
}

std::string pyStrList(const std::vector<std::string>& v) {
    std::string s = "[";
    for (std::size_t k = 0; k < v.size(); ++k) {
        s += (k ? ", '" : "'") + v[k] + "'";
    }
    return s + "]";
}

// ---- json.dumps(v, sort_keys=True, separators=(",", ":"), ensure_ascii=False) of the old check
std::string pyNumber(const std::string& t) {
    if (t.find_first_of(".eE") == std::string::npos) {
        std::string digits = t;
        bool neg = false;
        if (!digits.empty() && digits[0] == '-') {
            neg = true;
            digits.erase(0, 1);
        }
        digits.erase(0, std::min(digits.find_first_not_of('0'), digits.size() - 1));
        return (neg && digits != "0") ? "-" + digits : digits;
    }
    double v = 0;
    std::from_chars(t.data(), t.data() + t.size(), v);
    if (std::isinf(v)) {
        return v > 0 ? "Infinity" : "-Infinity";
    }
    // Shortest round-trip digits, then Python's repr layout (fixed for -4 <= exp < 16, else d.ddde+XX).
    char buf[64];
    const auto r = std::to_chars(buf, buf + sizeof buf, v, std::chars_format::scientific);
    std::string sci(buf, r.ptr);
    bool neg = false;
    if (!sci.empty() && sci[0] == '-') {
        neg = true;
        sci.erase(0, 1);
    }
    const std::size_t e = sci.find('e');
    std::string mant = sci.substr(0, e);
    const int exp = std::atoi(sci.c_str() + e + 1);
    std::string digits;
    for (const char c : mant) {
        if (c != '.') {
            digits.push_back(c);
        }
    }
    std::string out;
    if (exp >= -4 && exp < 16) {
        if (exp < 0) {
            out = "0." + std::string(static_cast<std::size_t>(-exp - 1), '0') + digits;
        } else if (static_cast<std::size_t>(exp) + 1 >= digits.size()) {
            out = digits + std::string(static_cast<std::size_t>(exp) + 1 - digits.size(), '0') + ".0";
        } else {
            out = digits.substr(0, static_cast<std::size_t>(exp) + 1) + "." +
                  digits.substr(static_cast<std::size_t>(exp) + 1);
        }
    } else {
        out = digits.substr(0, 1);
        if (digits.size() > 1) {
            out += "." + digits.substr(1);
        }
        const int a = exp < 0 ? -exp : exp;
        out += std::string("e") + (exp < 0 ? "-" : "+") + (a < 10 ? "0" : "") + std::to_string(a);
    }
    return neg ? "-" + out : out;
}

void pyString(std::string& out, const std::string& s) {
    static const char* hex = "0123456789abcdef";
    out.push_back('"');
    for (const char ch : s) {
        const unsigned c = static_cast<unsigned char>(ch);
        if (ch == '"' || ch == '\\') {
            out.push_back('\\');
            out.push_back(ch);
        } else if (ch == '\n') {
            out += "\\n";
        } else if (ch == '\r') {
            out += "\\r";
        } else if (ch == '\t') {
            out += "\\t";
        } else if (ch == '\b') {
            out += "\\b";
        } else if (ch == '\f') {
            out += "\\f";
        } else if (c < 0x20) {
            out += "\\u00";
            out.push_back(hex[c >> 4]);
            out.push_back(hex[c & 0xF]);
        } else {
            out.push_back(ch);
        }
    }
    out.push_back('"');
}

std::string pyCanonical(const JsonValue& v) {
    std::string out;
    switch (v.kind) {
        case JsonValue::Kind::Null:
            return "null";
        case JsonValue::Kind::Bool:
            return v.boolean ? "true" : "false";
        case JsonValue::Kind::Number:
            return pyNumber(v.text);
        case JsonValue::Kind::String:
            pyString(out, v.text);
            return out;
        case JsonValue::Kind::Array:
            out = "[";
            for (std::size_t i = 0; i < v.items.size(); ++i) {
                out += (i ? "," : "") + pyCanonical(v.items[i]);
            }
            return out + "]";
        case JsonValue::Kind::Object: {
            out = "{";
            bool first = true;
            for (const auto& [k, m] : v.members) {
                if (!first) {
                    out += ",";
                }
                first = false;
                pyString(out, k);
                out += ":" + pyCanonical(m);
            }
            return out + "}";
        }
    }
    return out;
}

std::vector<std::string> folderNames(const fs::path& dir) {
    std::vector<std::string> names;
    std::error_code ec;
    if (!fs::exists(dir, ec)) {
        return names;
    }
    for (const auto& e : fs::directory_iterator(dir, ec)) {
        names.push_back(text(e.path().filename()));
    }
    std::sort(names.begin(), names.end());
    return names;
}

// ---- MG-4721: planted folder cases (every file and SHA-256 under a folder before and after)
// Relative generic path -> SHA-256 of each file, "<dir>" for a folder and "<link>" for a link (never followed).
using Tree = std::map<std::string, std::string>;

bool isLink(const fs::path& p) {
    std::error_code ec;
    const fs::file_status st = fs::symlink_status(p, ec);
    if (ec) {
        return false;
    }
#ifdef _MSC_VER
    if (st.type() == fs::file_type::junction) {
        return true;
    }
#endif
    return fs::is_symlink(st);
}

Tree treeOf(const fs::path& root) {
    Tree t;
    std::error_code ec;
    for (fs::recursive_directory_iterator it(root, ec), end; !ec && it != end; it.increment(ec)) {
        const std::u8string g = it->path().lexically_relative(root).generic_u8string();
        const std::string rel(g.begin(), g.end());
        if (isLink(it->path())) {
            t[rel] = "<link>";
            it.disable_recursion_pending();
        } else if (fs::is_directory(it->path(), ec)) {
            t[rel] = "<dir>";
        } else {
            t[rel] = mgh::sha256File(it->path());
        }
    }
    return t;
}

std::string treeDiff(const Tree& before, const Tree& after) {
    std::string d;
    for (const auto& [k, v] : before) {
        const auto it = after.find(k);
        if (it == after.end()) {
            d += " missing:" + k;
        } else if (it->second != v) {
            d += " changed:" + k;
        }
    }
    for (const auto& [k, v] : after) {
        if (!before.count(k)) {
            d += " added:" + k;
        }
    }
    return d.empty() ? "none" : d;
}

// A copy of the workspace placed inside `holder` (created here, under the test's own work folder).
fs::path placeCopy(const fs::path& ws, const fs::path& holder) {
    std::error_code ec;
    fs::create_directories(holder, ec);
    const fs::path copy = holder / ws.filename();
    fs::copy(ws, copy, fs::copy_options::recursive, ec);
    if (ec) {
        std::printf("FAIL cannot copy the workspace into %s: %s\n", text(holder).c_str(), ec.message().c_str());
        ++g_fails;
    }
    return copy;
}

// The name with its ASCII letters in the other case.
fs::path otherCase(const fs::path& p) {
    std::string s = text(p.filename());
    for (char& c : s) {
        if ((c >= 'A' && c <= 'Z') || (c >= 'a' && c <= 'z')) {
            c = static_cast<char>(c ^ 0x20);
        }
    }
    return p.parent_path() / u8path(s);
}

// A directory link at `link` to `target`: a symbolic link, else on Windows a junction (mklink /J). Empty when made,
// else the reason it could not be made.
std::string makeDirLink(const fs::path& target, const fs::path& link) {
    std::error_code ec;
    fs::create_directory_symlink(target, link, ec);
    if (!ec) {
        return {};
    }
    std::string why = "symbolic link: " + ec.message();
#ifdef _WIN32
    const char* comspec = std::getenv("ComSpec");
    mgh::RunSpec spec;
    spec.program = comspec ? comspec : "C:\\Windows\\System32\\cmd.exe";
    spec.args = {"/c", "mklink", "/J", text(fs::path(link).make_preferred()), text(fs::path(target).make_preferred())};
    spec.timeoutSeconds = 60;
    const auto r = mgh::run(spec);
    if (r.exitCode == 0 && isLink(link)) {
        return {};
    }
    why += "; junction: rc=" + std::to_string(r.exitCode) + " " + r.out + r.err;
#endif
    return why;
}

std::string errorCode(const JsonOut& j) {
    if (!j.doc) {
        return "";
    }
    const JsonValue* e = j.doc->find("error");
    const JsonValue* code = e ? e->find("code") : nullptr;
    return code ? code->text : "";
}

std::string errorMessage(const JsonOut& j) {
    if (!j.doc) {
        return "";
    }
    const JsonValue* e = j.doc->find("error");
    const JsonValue* m = e ? e->find("message") : nullptr;
    return m ? m->text : "";
}

std::vector<std::string> namesStarting(const fs::path& dir, const std::string& prefix) {
    std::vector<std::string> found;
    for (const auto& n : folderNames(dir)) {
        if (n.rfind(prefix, 0) == 0) {
            found.push_back(n);
        }
    }
    return found;
}

#ifdef _WIN32
// Runs %SystemRoot%\\System32\\subst.exe with the given arguments; returns its exit code (the output is printed when it
// fails, so a skip names the reason).
int runSubst(const std::vector<std::string>& args) {
    const char* root = std::getenv("SystemRoot");
    mgh::RunSpec spec;
    spec.program = std::string(root ? root : "C:\\Windows") + "\\System32\\subst.exe";
    spec.args = args;
    spec.timeoutSeconds = 60;
    const auto r = mgh::run(spec);
    if (r.exitCode != 0) {
        std::printf("note: subst rc=%d %s%s\n", r.exitCode, r.out.c_str(), r.err.c_str());
    }
    return r.exitCode;
}

// A second path to the same folder through the admin share: C:\a\b -> \\localhost\C$\a\b. Empty when `p` has no
// drive letter.
fs::path adminSharePath(const fs::path& p) {
    const std::string s = text(fs::absolute(p).make_preferred());
    if (s.size() < 3 || s[1] != ':' || s[2] != '\\') {
        return {};
    }
    return u8path("\\\\localhost\\" + s.substr(0, 1) + "$" + s.substr(2));
}

// Removes every subst mapping whose folder lies under `own` (this test's own folder), so a run killed by a timeout leaves
// no mapping behind for the next run; any other mapping is left alone.
void clearOwnSubst(const fs::path& own) {
    const char* root = std::getenv("SystemRoot");
    mgh::RunSpec spec;
    spec.program = std::string(root ? root : "C:\\Windows") + "\\System32\\subst.exe";
    spec.timeoutSeconds = 60;
    const auto r = mgh::run(spec);
    const std::string prefix = text(fs::absolute(own).make_preferred());
    std::size_t at = 0;
    while (at < r.out.size()) {
        std::size_t end = r.out.find('\n', at);
        if (end == std::string::npos) end = r.out.size();
        std::string line = r.out.substr(at, end - at);
        at = end + 1;
        while (!line.empty() && (line.back() == '\r' || line.back() == ' ')) line.pop_back();
        const std::size_t arrow = line.find(" => ");
        if (line.size() < 2 || line[1] != ':' || arrow == std::string::npos) continue;
        const std::string target = line.substr(arrow + 4);
        if (target.size() >= prefix.size() && _strnicmp(target.c_str(), prefix.c_str(), prefix.size()) == 0) {
            std::printf("note: removing a leftover subst %c: => %s made by an earlier run of this test\n", line[0], target.c_str());
            runSubst({std::string(1, line[0]) + ":", "/D"});
        }
    }
}

// Maps a drive letter that names no drive now (Z down to H) to `folder` with subst; the letter, or 0 when none could be
// mapped (a letter can be in use without a reachable drive, so each free-looking letter is tried).
char substFreeLetter(const fs::path& folder) {
    std::error_code ec;
    for (char c = 'Z'; c >= 'H'; --c) {
        const std::string drive = std::string(1, c) + ":";
        if (!fs::exists(u8path(drive + "\\"), ec) && runSubst({drive, text(fs::path(folder).make_preferred())}) == 0 &&
            fs::exists(u8path(drive + "\\"), ec)) {
            return c;
        }
    }
    return 0;
}

// The second-path check of ALB-059/061: the second path must open and name the same folder by identity. Returns the
// reason to skip (the share cannot be opened), or empty; a missing identity answer is a failure, never a skip.
std::string secondPathReady(const fs::path& second, const fs::path& same, const std::string& id) {
    std::error_code ec;
    if (second.empty() || !fs::exists(second, ec)) {
        return "the admin share cannot be opened here (" + text(second) + ")";
    }
    const bool eq = fs::equivalent(second, same, ec);
    check(!ec && eq, id, id + " the file system gives an identity answer for the second path: " + (ec ? ec.message() : "different folder"));
    return {};
}
#endif

#ifndef _WIN32  // used by ALB-057 only, which runs on Linux and macOS
bool hex16After(const std::string& name, const std::string& prefix) {
    if (name.size() != prefix.size() + 16 || name.rfind(prefix, 0) != 0) {
        return false;
    }
    return std::all_of(name.begin() + static_cast<std::ptrdiff_t>(prefix.size()), name.end(),
                        [](char c) { return (c >= '0' && c <= '9') || (c >= 'a' && c <= 'f'); });
}
#endif

// A refusal through the real program: the error code, and every file under `watch` (the workspace copy and the target
// included) unchanged.
void refusedUnchanged(const std::string& exe, const std::vector<std::string>& args, const fs::path& watch,
                      const std::string& wantCode, const std::string& id, const std::string& what) {
    const Tree before = treeOf(watch);
    const JsonOut j = runJson(exe, args);
    const Tree after = treeOf(watch);
    check(j.code != 0 && errorCode(j) == wantCode, id,
          id + " " + what + " refused " + wantCode + ": rc=" + std::to_string(j.code) + " " + shown(j.doc, j.err));
    check(before == after && !before.empty(), id, id + " " + what + ": files under the folder changed:" + treeDiff(before, after));
}

void mg4721Cases(const std::string& exe, const fs::path& work, const fs::path& wsPath, const fs::path& out,
                 const std::vector<std::string>& expected) {
    std::error_code ec;
    const fs::path plant = work / "mg4721";
    fs::create_directories(plant, ec);

    // ALB-047: --out the parent of DIR with --overwrite.
    {
        const fs::path holder = plant / "c47";
        const fs::path copy = placeCopy(wsPath, holder);
        refusedUnchanged(exe, {"album", "export", text(copy), "--out", text(holder), "--overwrite"}, plant,
                         "ws.cli.inside_workspace", "ALB-047", "album export --out the parent of the workspace");
    }
    // ALB-048: --out a link (or junction) to the parent of DIR.
    {
        const fs::path holder = plant / "c48";
        const fs::path copy = placeCopy(wsPath, holder);
        const fs::path link = plant / "c48link";
        const std::string why = makeDirLink(holder, link);
        if (!why.empty()) {
            std::printf("ALB-048 skipped: links cannot be made here (%s)\n", why.c_str());
        } else {
            refusedUnchanged(exe, {"album", "export", text(copy), "--out", text(link), "--overwrite"}, plant,
                             "ws.cli.inside_workspace", "ALB-048", "album export --out a link to the parent of the workspace");
            check(isLink(link), "ALB-048", "ALB-048 the link is still a link");
        }
    }
    // ALB-049 and ALB-050: DIR and its parent with other letter case; the drive decides what is expected.
    for (const bool parent : {false, true}) {
        const std::string id = parent ? "ALB-050" : "ALB-049";
        const fs::path holder = plant / (parent ? "Case50" : "Case49");
        const fs::path copy = placeCopy(wsPath, holder);
        const fs::path same = parent ? holder : copy;
        const fs::path other = otherCase(same);
        const bool oneFolder = fs::exists(other, ec) && fs::equivalent(other, same, ec);
        if (oneFolder) {
            refusedUnchanged(exe, {"album", "export", text(copy), "--out", text(other), "--overwrite"}, plant,
                             "ws.cli.inside_workspace", id, "album export --out the " + std::string(parent ? "parent" : "workspace") +
                                                                " in other letter case");
            std::printf("%s case rule checked: insensitive\n", id.c_str());
        } else {
            const Tree before = treeOf(copy);
            (void)runJson(exe, {"album", "export", text(copy), "--out", text(other), "--overwrite"});
            check(treeOf(copy) == before, id, id + " the workspace is unchanged on a case-sensitive drive");
            fs::remove_all(other, ec);  // made by this export, under the test's own folder
            std::printf("%s case rule checked: sensitive\n", id.c_str());
        }
    }
    // ALB-053: a song export file beside the workspace is still written (a file there does not hold it).
    {
        const fs::path holder = plant / "c53";
        const fs::path copy = placeCopy(wsPath, holder);
        const JsonOut j = runJson(exe, {"export", text(copy), "--out", text(holder / "x.mid")});
        check(j.code == 0 && fs::is_regular_file(holder / "x.mid", ec), "ALB-053",
              "ALB-053 export --out a file beside the workspace: rc=" + std::to_string(j.code) + " " + shown(j.doc, j.err));
    }
    // ALB-054: song export over a folder named holder.mid that holds the workspace.
    {
        const fs::path holder = plant / "c54" / "holder.mid";
        const fs::path copy = placeCopy(wsPath, holder);
        refusedUnchanged(exe, {"export", text(copy), "--out", text(holder), "--overwrite"}, plant / "c54",
                         "ws.cli.inside_workspace", "ALB-054", "export --out a folder that holds the workspace");
    }
    // ALB-056: candidate export over a folder that holds the workspace, refused before the store is opened.
    {
        const fs::path holder = plant / "c56" / "holder";
        const fs::path copy = placeCopy(wsPath, holder);
        refusedUnchanged(exe, {"candidate", "export", text(copy), "--id", "any", "--out", text(holder), "--overwrite"},
                         plant / "c56", "ws.cli.inside_workspace", "ALB-056",
                         "candidate export --out a folder that holds the workspace");
    }
    // ALB-058: --overwrite onto a link (or junction) to a folder outside the workspace.
    {
        const fs::path real = plant / "c58" / "real";
        fs::create_directories(real, ec);
        mgh::writeBytes(real / "keep.txt", "the person's own file\n");
        const fs::path link = plant / "c58" / "link";
        const std::string why = makeDirLink(real, link);
        if (!why.empty()) {
            std::printf("ALB-058 skipped: links cannot be made here (%s)\n", why.c_str());
        } else {
            const Tree wsBefore = treeOf(wsPath);
            refusedUnchanged(exe, {"album", "export", text(wsPath), "--out", text(link), "--overwrite"}, plant / "c58",
                             "ws.cli.exists", "ALB-058", "album export --overwrite onto a link");
            const JsonOut j = runJson(exe, {"album", "export", text(wsPath), "--out", text(link), "--overwrite"});
            check(errorMessage(j).find("the target is a link") != std::string::npos, "ALB-058",
                  "ALB-058 the refusal says the target is a link: " + shown(j.doc, j.err));
            check(isLink(link) && fs::is_regular_file(real / "keep.txt", ec) && folderNames(real) == std::vector<std::string>{"keep.txt"},
                  "ALB-058", "ALB-058 the link and the folder it points to are unchanged");
            check(treeOf(wsPath) == wsBefore, "ALB-058", "ALB-058 the workspace is unchanged");
        }
    }


    // ALB-059: --out a second path to the parent of DIR (the admin share; a subst drive as an extra row).
#ifdef _WIN32
    clearOwnSubst(plant);
    {
        const fs::path holder = plant / "c59" / "holder";
        const fs::path copy = placeCopy(wsPath, holder);
        const fs::path second = adminSharePath(holder);
        const std::string why = secondPathReady(second, holder, "ALB-059");
        if (!why.empty()) {
            std::printf("ALB-059 skipped: %s\n", why.c_str());
        } else {
            std::printf("ALB-059 form: admin share %s\n", text(second).c_str());
            refusedUnchanged(exe, {"album", "export", text(copy), "--out", text(second), "--overwrite"}, plant / "c59",
                             "ws.cli.inside_workspace", "ALB-059", "album export --out the admin-share path of the parent");
        }
        const char letter = substFreeLetter(plant / "c59");
        if (letter == 0) {
            std::printf("ALB-059 subst row skipped: no drive letter could be mapped with subst\n");
        } else {
            const std::string drive = std::string(1, letter) + ":";
            std::printf("ALB-059 form: subst %s\n", drive.c_str());
            refusedUnchanged(exe, {"album", "export", text(copy), "--out", drive + "\\holder", "--overwrite"}, plant / "c59",
                             "ws.cli.inside_workspace", "ALB-059", "album export --out the parent through a subst drive");
            runSubst({drive, "/D"});
        }
    }
    // ALB-061: --out a second path to an existing folder inside the workspace (N1).
    {
        const fs::path holder = plant / "c61";
        const fs::path copy = placeCopy(wsPath, holder);
        fs::path inner;
        for (const auto& e : fs::directory_iterator(copy, ec)) {
            if (e.is_directory(ec) && !isLink(e.path())) {
                inner = e.path();
                break;
            }
        }
        if (inner.empty()) {
            inner = copy / "inner";
            mgh::writeBytes(inner / "keep.txt", "a folder inside the workspace\n");
        }
        const fs::path second = adminSharePath(inner);
        const std::string why = secondPathReady(second, inner, "ALB-061");
        if (!why.empty()) {
            std::printf("ALB-061 skipped: %s\n", why.c_str());
        } else {
            std::printf("ALB-061 form: admin share %s\n", text(second).c_str());
            refusedUnchanged(exe, {"album", "export", text(copy), "--out", text(second), "--overwrite"}, holder,
                             "ws.cli.inside_workspace", "ALB-061", "album export --out a second path to a folder inside the workspace");
        }
    }
    // ALB-062: --out the root of a subst drive mapped to a scratch folder.
    {
        const fs::path scratch = plant / "c62" / "scratch";
        mgh::writeBytes(scratch / "keep.txt", "the person's own file\n");
        const fs::path copy = placeCopy(wsPath, plant / "c62" / "song");
        const char letter = substFreeLetter(scratch);
        const std::string drive = std::string(1, letter) + ":";
        if (letter == 0) {
            std::printf("ALB-062 skipped: no drive letter could be mapped with subst\n");
        } else {
            std::printf("ALB-062 form: subst %s\n", drive.c_str());
            refusedUnchanged(exe, {"album", "export", text(copy), "--out", drive + "\\", "--overwrite"}, scratch,
                             "ws.cli.usage", "ALB-062", "album export --out the root of a drive");
            runSubst({drive, "/D"});
            check(!fs::exists(u8path(drive + "\\"), ec), "ALB-062", "ALB-062 the subst mapping is removed");
        }
    }
#else
    std::printf("ALB-059 skipped: a second path needs the Windows admin share here (a bind mount needs root)\n");
    std::printf("ALB-061 skipped: a second path needs the Windows admin share here (a bind mount needs root)\n");
    std::printf("ALB-062 skipped: subst drives exist on Windows only\n");
#endif

    // ALB-051/052: a person's <out>.mgold and <out>.mgtmp0 survive an overwrite export; no run-owned folder is left.
    const fs::path keepOld = out.parent_path() / (text(out.filename()) + ".mgold");
    const fs::path keepTmp = out.parent_path() / (text(out.filename()) + ".mgtmp0");
    mgh::writeBytes(keepOld / "marker.txt", "mgold marker\n");
    mgh::writeBytes(keepTmp / "marker.txt", "mgtmp0 marker\n");
    const Tree oldBefore = treeOf(keepOld), tmpBefore = treeOf(keepTmp);
    const std::vector<std::string> besideBefore = folderNames(out.parent_path());
    {
        const JsonOut j = runJson(exe, {"album", "export", text(wsPath), "--out", text(out), "--overwrite"});
        check(j.code == 0, "ALB-051", "ALB-051 overwrite export with planted .mgold and .mgtmp0: " + shown(j.doc, j.err));
        check(treeOf(keepOld) == oldBefore && treeOf(keepTmp) == tmpBefore, "ALB-051",
              "ALB-051 the planted .mgold and .mgtmp0 folders are unchanged:" + treeDiff(oldBefore, treeOf(keepOld)) +
                  " /" + treeDiff(tmpBefore, treeOf(keepTmp)));
        check(folderNames(out) == expected, "ALB-051", "ALB-051 the target holds exactly the album files: " + pyStrList(folderNames(out)));
        const std::vector<std::string> besideAfter = folderNames(out.parent_path());
        check(besideAfter == besideBefore, "ALB-052",
              "ALB-052 the entries beside the target are the same: before " + pyStrList(besideBefore) + " after " + pyStrList(besideAfter));
    }
    // ALB-060: --out <out>/ --overwrite (a trailing separator); the names are derived beside the target, not inside it.
    {
        const JsonOut j = runJson(exe, {"album", "export", text(wsPath), "--out", text(out) + "/", "--overwrite"});
        check(j.code == 0, "ALB-060", "ALB-060 overwrite export with a trailing separator: " + shown(j.doc, j.err));
        check(folderNames(out) == expected, "ALB-060", "ALB-060 the target holds exactly the album files: " + pyStrList(folderNames(out)));
        check(folderNames(out.parent_path()) == besideBefore, "ALB-060",
              "ALB-060 the entries beside the target are the same: " + pyStrList(folderNames(out.parent_path())));
    }
    // ALB-063..ALB-067 (FR-013): --overwrite replaces only an unchanged earlier export.
    const auto exportCopy = [&](const std::string& name) {
        const fs::path c = plant / name / "export";
        fs::create_directories(c.parent_path(), ec);
        fs::copy(out, c, fs::copy_options::recursive, ec);
        return c;
    };
    const auto refusedNaming = [&](const fs::path& target, const std::string& id, const std::string& what,
                                   const std::vector<std::string>& mustSay) {
        refusedUnchanged(exe, {"album", "export", text(wsPath), "--out", text(target), "--overwrite"}, target, "ws.cli.exists", id, what);
        const JsonOut j = runJson(exe, {"album", "export", text(wsPath), "--out", text(target), "--overwrite"});
        for (const auto& s : mustSay) {
            check(errorMessage(j).find(s) != std::string::npos, id, id + " the refusal says '" + s + "': " + shown(j.doc, j.err));
        }
    };
    {
        const fs::path c = exportCopy("c63");
        mgh::writeBytes(c / "mix.wav", "the person's own mix\n");
        refusedNaming(c, "ALB-063", "album export --overwrite onto an old album plus mix.wav", {"mix.wav", "not an unchanged album export"});
        const fs::path c5 = exportCopy("c63b");
        for (const char* n : {"a1.txt", "a2.txt", "a3.txt", "a4.txt", "a5.txt"}) mgh::writeBytes(c5 / n, "extra\n");
        refusedNaming(c5, "ALB-063", "album export --overwrite onto an old album plus five files", {"a1.txt", "a3.txt", "and 2 more"});
    }
    {
        const fs::path c = exportCopy("c64");
        mgh::writeBytes(c / "01-ignition.mgl", "an edit by the person\n");
        refusedNaming(c, "ALB-064", "album export --overwrite onto an old album with an edited file", {"01-ignition.mgl"});
    }
    {
        const fs::path c = exportCopy("c65");
        fs::remove(c / "manifest.json", ec);
        refusedNaming(c, "ALB-065", "album export --overwrite onto a folder without manifest.json", {"no readable album manifest"});
    }
    {
        const fs::path c = exportCopy("c66");
        mgh::writeBytes(c / ".git", "gitdir: ../somewhere/.git/worktrees/x\n");
        refusedNaming(c, "ALB-066", "album export --overwrite onto a worktree root (.git file)", {".git"});
    }
    {
        const fs::path c = exportCopy("c67");
        const std::vector<std::string> beside = folderNames(c.parent_path());
        const JsonOut j = runJson(exe, {"album", "export", text(wsPath), "--out", text(c), "--overwrite"});
        check(j.code == 0 && folderNames(c) == expected, "ALB-067",
              "ALB-067 an unchanged old album is replaced: " + shown(j.doc, j.err) + " " + pyStrList(folderNames(c)));
        check(folderNames(c.parent_path()) == beside, "ALB-067", "ALB-067 the entries beside the target are the same");
    }
    // ALB-068 (FR-014): without --overwrite, a target that appears after the first check is refused and left untouched.
    {
        const fs::path dirOf = plant / "c68";
        fs::create_directories(dirOf, ec);
        const fs::path target = dirOf / "new";
        const fs::path gate = dirOf / "gate";
        mgh::RunSpec spec;
        spec.program = exe;
        spec.args = {"album", "export", text(wsPath), "--out", text(target), "--json"};
        spec.env = {{"MG_TEST_ALBUM_EXPORT_GATE", text(gate)}};
        spec.timeoutSeconds = 120;
        mgh::Session s(spec);
        bool waiting = false;
        for (int i = 0; i < 600 && s.started() && !waiting; ++i) {
            waiting = fs::exists(u8path(text(gate) + ".waiting"), ec);
            if (!waiting) std::this_thread::sleep_for(std::chrono::milliseconds(100));
        }
        check(waiting, "ALB-068", "ALB-068 the export reached the test pause");
        // The target that appears is a first export to the same new name (an unchanged export, so FR-013 alone would let
        // it be replaced): only the FR-014 re-check of --overwrite keeps it.
        fs::copy(out, target, fs::copy_options::recursive, ec);
        const Tree before = treeOf(target);
        mgh::writeBytes(gate, "go\n");
        const int rc = s.wait(120);
        const std::string outText = s.stdoutRest();
        std::string code;
        try {
            const JsonValue doc = mgh::parseJson(outText);
            if (const JsonValue* e = doc.find("error")) {
                if (const JsonValue* c = e->find("code")) code = c->text;
            }
        } catch (const mgh::JsonError&) {
        }
        check(rc != 0 && code == "ws.cli.exists", "ALB-068",
              "ALB-068 refused ws.cli.exists: rc=" + std::to_string(rc) + " " + outText + s.stderrText());
        check(outText.find("pass --overwrite to replace it") != std::string::npos, "ALB-068",
              "ALB-068 the refusal names the missing --overwrite: " + outText);
        check(treeOf(target) == before, "ALB-068", "ALB-068 the target that appeared is unchanged:" + treeDiff(before, treeOf(target)));
        check(namesStarting(dirOf, "new.mgtmp-").empty() && namesStarting(dirOf, "new.mgold-").empty(), "ALB-068",
              "ALB-068 no run-owned folder left");
    }

    // ALB-069..ALB-072 (J4721d, FR-015, FR-013): a file that cannot be removed keeps the whole set-aside copy, and a
    // .DS_Store does not count against an unchanged export. `during` runs while the export waits just before its final
    // removal (MG_TEST_ALBUM_EXPORT_REMOVE_GATE), on the set-aside folder; `undo` runs on the kept folder before clean-up.
    const auto keptWhole = [&](const std::string& id, const std::string& name, const std::function<void(const fs::path&)>& before,
                               const std::function<void(const fs::path&)>& during, const std::function<void(const fs::path&)>& undo) {
        const fs::path c = exportCopy(name);
        const fs::path gate = c.parent_path() / "gate";
        const Tree oldTree = treeOf(c);
        if (before) before(c);
        mgh::RunSpec spec;
        spec.program = exe;
        spec.args = {"album", "export", text(wsPath), "--out", text(c), "--overwrite", "--json"};
        spec.env = {{"MG_TEST_ALBUM_EXPORT_REMOVE_GATE", text(gate)}};
        spec.timeoutSeconds = 120;
        mgh::Session s(spec);
        bool waiting = false;
        for (int i = 0; i < 600 && s.started() && !waiting; ++i) {
            waiting = fs::exists(u8path(text(gate) + ".waiting"), ec);
            if (!waiting) std::this_thread::sleep_for(std::chrono::milliseconds(100));
        }
        check(waiting, id, id + " the export reached the pause before its final removal");
        const std::vector<std::string> aside = namesStarting(c.parent_path(), "export.mgold-");
        const fs::path setAside = aside.size() == 1 ? c.parent_path() / u8path(aside[0]) : fs::path{};
        if (during && !setAside.empty()) during(setAside);
        mgh::writeBytes(gate, "go\n");
        const int rc = s.wait(120);
        const std::string outText = s.stdoutRest();
        const std::string errText = s.stderrText();
        std::string kept;
        bool removedListed = false;
        try {
            const JsonValue doc = mgh::parseJson(outText);
            if (const JsonValue* k = doc.find("old_folder_kept")) kept = k->text;
            removedListed = doc.find("old_files_removed") != nullptr;
        } catch (const mgh::JsonError&) {
        }
        const fs::path keptPath = u8path(kept);
        check(rc == 0 && !kept.empty() && keptPath == setAside, id,
              id + " exit 0 and old_folder_kept names the set-aside folder: rc=" + std::to_string(rc) + " " + outText + errText);
        check(!removedListed, id, id + " no old file was removed, so none is listed: " + outText);
        check(errText.find("the old folder could not be removed and is kept as") != std::string::npos, id, id + " the notice: " + errText);
        check(folderNames(c) == expected, id, id + " the target holds exactly the album files: " + pyStrList(folderNames(c)));
        if (!kept.empty()) {
            if (undo) undo(keptPath);
            check(treeOf(keptPath) == oldTree, id, id + " the kept folder holds every old file with its bytes:" + treeDiff(oldTree, treeOf(keptPath)));
            fs::remove_all(keptPath, ec);  // made by this export, under the test's own folder
        }
    };
#ifdef _WIN32
    {
        HANDLE held = INVALID_HANDLE_VALUE;
        keptWhole("ALB-069", "c69", nullptr,
                  [&](const fs::path& aside) {  // another program holds one old file open without share-delete
                      held = ::CreateFileW((aside / L"01-ignition.mid").c_str(), GENERIC_READ, FILE_SHARE_READ | FILE_SHARE_WRITE, nullptr,
                                           OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, nullptr);
                      check(held != INVALID_HANDLE_VALUE, "ALB-069", "ALB-069 the test opened one old file");
                  },
                  [&](const fs::path&) {
                      if (held != INVALID_HANDLE_VALUE) ::CloseHandle(held);
                      held = INVALID_HANDLE_VALUE;
                  });
    }
    {
        const char* root = std::getenv("SystemRoot");
        const std::string icacls = std::string(root ? root : "C:\\Windows") + "\\System32\\icacls.exe";
        const auto acl = [&](const fs::path& p, const std::vector<std::string>& args) {
            mgh::RunSpec spec;
            spec.program = icacls;
            spec.args = {text(p)};
            spec.args.insert(spec.args.end(), args.begin(), args.end());
            spec.timeoutSeconds = 60;
            const auto r = mgh::run(spec);
            if (r.exitCode != 0) std::printf("note: icacls rc=%d %s\n", r.exitCode, r.out.c_str());
            return r.exitCode == 0;
        };
        keptWhole("ALB-070", "c70", nullptr,
                  [&](const fs::path& aside) {  // deletion of one old file denied: delete on the file, delete-child on the folder
                      check(acl(aside / "01-ignition.mgl", {"/deny", "*S-1-1-0:(DE)"}) && acl(aside, {"/deny", "*S-1-1-0:(DC)"}), "ALB-070",
                            "ALB-070 the test set its deny entries");
                  },
                  [&](const fs::path& kept) {
                      acl(kept, {"/remove:d", "*S-1-1-0"});
                      acl(kept / "01-ignition.mgl", {"/remove:d", "*S-1-1-0"});
                  });
        keptWhole("ALB-070", "c70b", nullptr,
                  [&](const fs::path& aside) {  // a read-only old file
                      check(::SetFileAttributesW((aside / L"02-long-watch.mgl").c_str(), FILE_ATTRIBUTE_READONLY) != 0, "ALB-070",
                            "ALB-070 the test made one old file read-only");
                  },
                  [&](const fs::path& kept) { ::SetFileAttributesW((kept / L"02-long-watch.mgl").c_str(), FILE_ATTRIBUTE_NORMAL); });
    }
    std::printf("ALB-071 skipped: chflags is macOS only\n");
#elif defined(__APPLE__)
    keptWhole("ALB-071", "c71",
              [&](const fs::path& c) {  // the Mac's case: one old file locked in the Finder before the export
                  check(::chflags((c / "01-ignition.mid").c_str(), UF_IMMUTABLE) == 0, "ALB-071", "ALB-071 the test locked one old file");
              },
              nullptr, [&](const fs::path& kept) { ::chflags((kept / "01-ignition.mid").c_str(), 0); });
#else
    std::printf("ALB-071 skipped: setting the immutable attribute needs root on Linux\n");
#endif
    // ALB-073 (research S1): a file added to the set-aside copy after the second check keeps the copy whole.
    keptWhole("ALB-073", "c73", nullptr,
              [&](const fs::path& aside) { mgh::writeBytes(aside / "late.txt", "written after the second check\n"); },
              [&](const fs::path& kept) {
                  check(mgh::readBytes(kept / "late.txt") == "written after the second check\n", "ALB-073",
                        "ALB-073 the added file is still there with its bytes");
                  fs::remove(kept / "late.txt", ec);  // planted by this test
              });
    // ALB-072 (FR-013): a .DS_Store beside an unchanged export does not stop the replace; beside mix.wav it stays.
    {
        const fs::path c = exportCopy("c72");
        mgh::writeBytes(c / ".DS_Store", "Finder view state\n");
        const JsonOut j = runJson(exe, {"album", "export", text(wsPath), "--out", text(c), "--overwrite"});
        check(j.code == 0 && folderNames(c) == expected, "ALB-072",
              "ALB-072 an unchanged old album with a .DS_Store is replaced: " + shown(j.doc, j.err) + " " + pyStrList(folderNames(c)));
        const fs::path r = exportCopy("c72b");
        mgh::writeBytes(r / ".DS_Store", "Finder view state\n");
        mgh::writeBytes(r / "mix.wav", "the person's own mix\n");
        refusedUnchanged(exe, {"album", "export", text(wsPath), "--out", text(r), "--overwrite"}, r, "ws.cli.exists", "ALB-072",
                         "album export --overwrite onto an old album plus mix.wav and a .DS_Store");
    }

    // ALB-074..ALB-077 (MG-4458): leftovers of a stopped export are named and kept; the only unchanged set-aside copy is put
    // back first; one export per parent folder at a time.
    const auto namesIn = [](const JsonOut& j, const char* key) {
        std::vector<std::string> names;
        if (j.doc)
            if (const JsonValue* v = j.doc->find(key))
                for (const auto& item : v->items) names.push_back(text(u8path(item.text).filename()));
        return names;
    };
    const auto pauseAt = [&](mgh::Session& s, const fs::path& gate) {
        bool waiting = false;
        std::error_code wec;
        for (int i = 0; i < 600 && s.started() && !waiting; ++i) {
            waiting = fs::exists(u8path(text(gate) + ".waiting"), wec);
            if (!waiting) std::this_thread::sleep_for(std::chrono::milliseconds(100));
        }
        return waiting;
    };
    {  // ALB-074: killed between the two moves, then two more runs
        const fs::path c = exportCopy("c74");
        const fs::path dirOf = c.parent_path();
        const Tree oldTree = treeOf(c);
        {
            mgh::RunSpec spec;
            spec.program = exe;
            spec.args = {"album", "export", text(wsPath), "--out", text(c), "--overwrite", "--json"};
            spec.env = {{"MG_TEST_ALBUM_EXPORT_MOVE_GATE", text(dirOf / "gate")}};
            spec.timeoutSeconds = 120;
            mgh::Session s(spec);
            check(pauseAt(s, dirOf / "gate"), "ALB-074", "ALB-074 the export reached the pause between the two moves");
        }  // the Session ends here and kills the export
        const std::vector<std::string> aside = namesStarting(dirOf, "export.mgold-");
        const std::vector<std::string> tmps = namesStarting(dirOf, "export.mgtmp-");
        check(!fs::exists(c, ec) && aside.size() == 1 && tmps.size() == 1, "ALB-074",
              "ALB-074 after the kill T is missing, one set-aside copy and one temporary folder are left: " + pyStrList(folderNames(dirOf)));
        // Without --overwrite: the copy is put back first, then the export is refused as for any existing target.
        const JsonOut first = runJson(exe, {"album", "export", text(wsPath), "--out", text(c)});
        check(first.code != 0 && errorCode(first) == "ws.cli.exists", "ALB-074", "ALB-074 the run without --overwrite is refused ws.cli.exists: " + shown(first.doc, first.err));
        check(first.err.find("after a stopped export and is put back") != std::string::npos && !aside.empty() &&
                  first.err.find(aside[0]) != std::string::npos,
              "ALB-074", "ALB-074 the notice names the put-back folder: " + first.err);
        check(treeOf(c) == oldTree, "ALB-074", "ALB-074 T holds the old album with its bytes again:" + treeDiff(oldTree, treeOf(c)));
        check(!tmps.empty() && first.err.find(tmps[0]) != std::string::npos, "ALB-074", "ALB-074 the left temporary folder is named: " + first.err);
        const JsonOut second = runJson(exe, {"album", "export", text(wsPath), "--out", text(c), "--overwrite"});
        check(second.code == 0 && folderNames(c) == expected && namesStarting(dirOf, "export.mgold-").empty(), "ALB-074",
              "ALB-074 the next --overwrite replaces it: " + shown(second.doc, second.err) + " " + pyStrList(folderNames(dirOf)));
        check(namesIn(second, "leftover_folders") == tmps && namesStarting(dirOf, "export.mgtmp-") == tmps, "ALB-074",
              "ALB-074 the left temporary folder is named in leftover_folders and kept: " + shown(second.doc, second.err));
        if (tmps.size() == 1) fs::remove_all(dirOf / u8path(tmps[0]), ec);  // left by this test's killed run
    }
    {  // ALB-075: two set-aside copies and no T: nothing is moved, both are named and kept
        const fs::path c = exportCopy("c75");
        const fs::path dirOf = c.parent_path();
        const fs::path one = dirOf / "export.mgold-0123456789abcdef";
        const fs::path two = dirOf / "export.mgold-fedcba9876543210";
        fs::copy(c, two, fs::copy_options::recursive, ec);
        fs::rename(c, one, ec);
        const Tree oneTree = treeOf(one), twoTree = treeOf(two);
        const JsonOut j = runJson(exe, {"album", "export", text(wsPath), "--out", text(c)});
        check(j.code == 0 && folderNames(c) == expected && j.doc && j.doc->find("restored_folder") == nullptr, "ALB-075",
              "ALB-075 T is written as a first export, nothing put back: " + shown(j.doc, j.err));
        check(namesIn(j, "leftover_folders") == std::vector<std::string>{"export.mgold-0123456789abcdef", "export.mgold-fedcba9876543210"},
              "ALB-075", "ALB-075 both copies are named: " + shown(j.doc, j.err));
        check(!oneTree.empty() && treeOf(one) == oneTree && treeOf(two) == twoTree, "ALB-075", "ALB-075 both copies are unchanged");
    }
    {  // ALB-076: a temporary folder left beside T is named and kept; a folder whose name only looks similar is not named
        const fs::path c = exportCopy("c76");
        const fs::path dirOf = c.parent_path();
        const fs::path left = dirOf / "export.mgtmp-00000000000000aa";
        const fs::path similar = dirOf / "export.mgold";
        fs::create_directories(left, ec);
        fs::create_directories(similar, ec);
        mgh::writeBytes(left / "01-ignition.mid", "half written\n");
        mgh::writeBytes(similar / "notes.txt", "the person's own folder\n");
        const Tree leftTree = treeOf(left), similarTree = treeOf(similar);
        const JsonOut j = runJson(exe, {"album", "export", text(wsPath), "--out", text(c), "--overwrite"});
        check(j.code == 0 && folderNames(c) == expected, "ALB-076", "ALB-076 the export replaces T: " + shown(j.doc, j.err));
        check(namesIn(j, "leftover_folders") == std::vector<std::string>{"export.mgtmp-00000000000000aa"} &&
                  j.err.find("folders left by an earlier export that did not finish are kept") != std::string::npos,
              "ALB-076", "ALB-076 only the left temporary folder is named: " + shown(j.doc, j.err));
        check(treeOf(left) == leftTree && treeOf(similar) == similarTree, "ALB-076", "ALB-076 both folders are unchanged");
    }
    {  // ALB-077: a second export to the same parent folder while the first holds its lock
        const fs::path dirOf = plant / "c77";
        fs::create_directories(dirOf, ec);
        mgh::RunSpec spec;
        spec.program = exe;
        spec.args = {"album", "export", text(wsPath), "--out", text(dirOf / "a"), "--json"};
        spec.env = {{"MG_TEST_ALBUM_EXPORT_GATE", text(dirOf / "gate")}};
        spec.timeoutSeconds = 120;
        mgh::Session s(spec);
        check(pauseAt(s, dirOf / "gate"), "ALB-077", "ALB-077 the first export reached its pause");
        const auto started = std::chrono::steady_clock::now();
        const JsonOut b = runJson(exe, {"album", "export", text(wsPath), "--out", text(dirOf / "b")});
        const auto took = std::chrono::duration<double>(std::chrono::steady_clock::now() - started).count();
        check(b.code != 0 && errorCode(b) == "ws.cli.busy" && errorMessage(b).find("another album export to this folder is running") != std::string::npos,
              "ALB-077", "ALB-077 the second export is refused ws.cli.busy: " + shown(b.doc, b.err));
        check(took < 15.0, "ALB-077", "ALB-077 the refusal came within 15 s: " + std::to_string(took));
        check(!fs::exists(dirOf / "b", ec) && namesStarting(dirOf, "b.mgtmp-").empty(), "ALB-077", "ALB-077 the second export wrote nothing");
        mgh::writeBytes(dirOf / "gate", "go\n");
        check(s.wait(120) == 0 && folderNames(dirOf / "a") == expected, "ALB-077", "ALB-077 the first export finishes: " + s.stderrText());
    }

    // ALB-078 (finding 2, FR-012): between the second check and the set-aside, T is swapped for a link (or junction) to a
    // byte-identical copy: refused with the link sentence; the copy and the link stay as they were.
    // ALB-079 (finding 2, FR-012/FR-015): between the third check and the removal, the set-aside folder is swapped for a link to a
    // byte-identical copy: the album is exported, the link is kept and named, and the copy stays whole.
    const auto swapForLink = [&](const fs::path& folder, const fs::path& copy) {
        std::error_code sec;
        fs::copy(folder, copy, fs::copy_options::recursive, sec);
        fs::remove_all(folder, sec);  // made by this test (an export copy under its own folder)
        return makeDirLink(copy, folder);
    };
    {
        const fs::path c = exportCopy("c78");
        const fs::path copy = c.parent_path() / "copy";
        mgh::RunSpec spec;
        spec.program = exe;
        spec.args = {"album", "export", text(wsPath), "--out", text(c), "--overwrite", "--json"};
        spec.env = {{"MG_TEST_ALBUM_EXPORT_GATE", text(c.parent_path() / "gate")}};
        spec.timeoutSeconds = 120;
        mgh::Session s(spec);
        check(pauseAt(s, c.parent_path() / "gate"), "ALB-078", "ALB-078 the export reached the pause before the set-aside");
        const std::string why = swapForLink(c, copy);
        const Tree copyBefore = treeOf(copy);
        mgh::writeBytes(c.parent_path() / "gate", "go\n");
        const int rc = s.wait(120);
        const std::string outText = s.stdoutRest();
        if (!why.empty()) {
            std::printf("ALB-078 skipped: links cannot be made here (%s)\n", why.c_str());
        } else {
            check(rc != 0 && outText.find("the target is a link") != std::string::npos, "ALB-078",
                  "ALB-078 refused with the link sentence: rc=" + std::to_string(rc) + " " + outText + s.stderrText());
            check(isLink(c) && treeOf(copy) == copyBefore, "ALB-078", "ALB-078 the link and the copy are unchanged:" + treeDiff(copyBefore, treeOf(copy)));
            check(namesStarting(c.parent_path(), "export.mgold-").empty() && namesStarting(c.parent_path(), "export.mgtmp-").empty(), "ALB-078",
                  "ALB-078 no run-owned folder left: " + pyStrList(folderNames(c.parent_path())));
        }
        fs::remove(c, ec);  // the link only
    }
    {
        const fs::path c = exportCopy("c79");
        const fs::path copy = c.parent_path() / "copy";
        const Tree oldTree = treeOf(c);
        mgh::RunSpec spec;
        spec.program = exe;
        spec.args = {"album", "export", text(wsPath), "--out", text(c), "--overwrite", "--json"};
        spec.env = {{"MG_TEST_ALBUM_EXPORT_REMOVE_GATE", text(c.parent_path() / "gate")}};
        spec.timeoutSeconds = 120;
        mgh::Session s(spec);
        check(pauseAt(s, c.parent_path() / "gate"), "ALB-079", "ALB-079 the export reached the pause before its final removal");
        const std::vector<std::string> aside = namesStarting(c.parent_path(), "export.mgold-");
        const fs::path setAside = aside.size() == 1 ? c.parent_path() / u8path(aside[0]) : fs::path{};
        // Its absence is a fault of the export, no limit of this machine: the test fails and doesn't count as skipped.
        check(!setAside.empty(), "ALB-079", "ALB-079 one set-aside folder is there at the pause: " + pyStrList(folderNames(c.parent_path())));
        const std::string why = setAside.empty() ? std::string() : swapForLink(setAside, copy);
        mgh::writeBytes(c.parent_path() / "gate", "go\n");
        const int rc = s.wait(120);
        const std::string outText = s.stdoutRest();
        if (!why.empty()) {
            std::printf("ALB-079 skipped: links cannot be made here (%s)\n", why.c_str());
        } else if (!setAside.empty()) {
            check(rc == 0 && folderNames(c) == expected, "ALB-079", "ALB-079 the album is exported: rc=" + std::to_string(rc) + " " + outText);
            check(treeOf(copy) == oldTree, "ALB-079", "ALB-079 the copy behind the link stays whole:" + treeDiff(oldTree, treeOf(copy)));
            check(isLink(setAside) && outText.find("old_folder_kept") != std::string::npos, "ALB-079",
                  "ALB-079 the link is kept and named: " + outText + s.stderrText());
            check(outText.find("old_files_removed") == std::string::npos, "ALB-079", "ALB-079 nothing was removed: " + outText);
        }
        if (!setAside.empty()) fs::remove(setAside, ec);  // the link only
    }
    // ALB-082 (Mac run at 723199c306, FR-017): a stopped export's only set-aside copy has lost 3 of the files its manifest.json
    // lists (a removal that stopped part way, or a power cut during it). It is never put back as the album: it is kept where it
    // is, with its other files and their bytes, and named with how many files are missing; the export writes a whole album.
    {
        const fs::path c = exportCopy("c82");
        const fs::path dirOf = c.parent_path();
        const fs::path aside = dirOf / "export.mgold-00000000000000dd";
        fs::rename(c, aside, ec);
        for (const char* name : {"01-ignition.mid", "02-long-watch.mgl", "04-first-light.mid"}) fs::remove(aside / name, ec);
        const Tree asideTree = treeOf(aside);
        const JsonOut j = runJson(exe, {"album", "export", text(wsPath), "--out", text(c)});
        check(j.err.find("after a stopped export and is put back") == std::string::npos && (!j.doc || j.doc->find("restored_folder") == nullptr),
              "ALB-082", "ALB-082 the copy with missing files is not put back: " + shown(j.doc, j.err));
        check(j.err.find("note: the earlier album set aside as '") != std::string::npos &&
                  j.err.find("export.mgold-00000000000000dd' is not put back: 3 of the 8 files its manifest.json lists are missing, so it is kept "
                             "where it is") != std::string::npos,
              "ALB-082", "ALB-082 it is named with how many files are missing: " + j.err);
        check(asideTree.size() == 6 && treeOf(aside) == asideTree, "ALB-082",
              "ALB-082 the copy keeps its 6 files with their bytes:" + treeDiff(asideTree, treeOf(aside)));
        check(j.code == 0 && folderNames(c) == expected, "ALB-082", "ALB-082 the export writes a whole album: " + shown(j.doc, j.err));
    }
    // ALB-083 (FR-017): a set-aside copy whose manifest.json is missing counts as incomplete: kept where it is and named.
    {
        const fs::path c = exportCopy("c83");
        const fs::path dirOf = c.parent_path();
        const fs::path aside = dirOf / "export.mgold-00000000000000ee";
        fs::rename(c, aside, ec);
        fs::remove(aside / "manifest.json", ec);
        const Tree asideTree = treeOf(aside);
        const JsonOut j = runJson(exe, {"album", "export", text(wsPath), "--out", text(c)});
        check(j.err.find("note: the earlier album set aside as '") != std::string::npos &&
                  j.err.find("export.mgold-00000000000000ee' is not put back: it has no readable manifest.json, so it is not known to be whole; "
                             "it is kept where it is") != std::string::npos,
              "ALB-083", "ALB-083 the copy without a manifest is named and not put back: " + j.err);
        check(asideTree.size() == 8 && treeOf(aside) == asideTree, "ALB-083", "ALB-083 the copy is unchanged:" + treeDiff(asideTree, treeOf(aside)));
        check(j.code == 0 && folderNames(c) == expected, "ALB-083", "ALB-083 the export writes a whole album: " + shown(j.doc, j.err));
    }
    // ALB-085 (MG-4458 FR-002 and FR-006 (g)): the only set-aside copy holds every listed file, but a person changed one of them. It
    // is not put back: it stays where it is with every byte, it is named, and T is written as a first export.
    {
        const fs::path c = exportCopy("c85");
        const fs::path aside = c.parent_path() / "export.mgold-00000000000000ff";
        fs::rename(c, aside, ec);
        const fs::path changed = aside / "02-long-watch.mgl";
        mgh::writeBytes(changed, mgh::readBytes(changed) + "\n// my own line\n");
        const Tree asideTree = treeOf(aside);
        const JsonOut j = runJson(exe, {"album", "export", text(wsPath), "--out", text(c)});
        check(j.err.find("after a stopped export and is put back") == std::string::npos && (!j.doc || j.doc->find("restored_folder") == nullptr),
              "ALB-085", "ALB-085 the changed copy is not put back: " + shown(j.doc, j.err));
        check(j.err.find("are kept: ") != std::string::npos && j.err.find("export.mgold-00000000000000ff") != std::string::npos &&
                  namesIn(j, "leftover_folders") == std::vector<std::string>{"export.mgold-00000000000000ff"},
              "ALB-085", "ALB-085 the changed copy is named: " + shown(j.doc, j.err));
        check(asideTree.size() == 9 && treeOf(aside) == asideTree, "ALB-085", "ALB-085 the changed copy keeps every byte:" + treeDiff(asideTree, treeOf(aside)));
        check(j.code == 0 && folderNames(c) == expected, "ALB-085", "ALB-085 T is written as a first export: " + shown(j.doc, j.err));
    }
#ifdef _WIN32
    // ALB-080 (finding 5a, Windows): the put-back of a stopped export's set-aside copy fails (a file in it is held open); the
    // refusal comes with the leftover notice, which names the other leftover too.
    {
        const fs::path c = exportCopy("c80");
        const fs::path dirOf = c.parent_path();
        const fs::path aside = dirOf / "export.mgold-00000000000000cc";
        fs::rename(c, aside, ec);
        const fs::path earlier = dirOf / "export.mgtmp-00000000000000aa";
        fs::create_directories(earlier, ec);
        JsonOut j;
        {
            std::ifstream held(aside / "manifest.json", std::ios::binary);
            j = runJson(exe, {"album", "export", text(wsPath), "--out", text(c), "--overwrite"});
        }
        check(j.code != 0 && errorMessage(j).find("could not be put back") != std::string::npos, "ALB-080",
              "ALB-080 the put-back is refused: " + shown(j.doc, j.err));
        check(j.err.find("export.mgtmp-00000000000000aa") != std::string::npos, "ALB-080",
              "ALB-080 the other leftover is named in that outcome too: " + j.err);
        check(fs::is_directory(aside, ec) && fs::is_directory(earlier, ec), "ALB-080", "ALB-080 both are kept");
    }
    // ALB-081 (finding 5b, Windows): a set-aside copy in other letter case ("EXPORT.mgold-<hex>" beside --out export) is named.
    {
        const fs::path c = exportCopy("c81");
        const fs::path other = c.parent_path() / "EXPORT.mgold-00000000000000bb";
        fs::create_directories(other, ec);
        mgh::writeBytes(other / "keep.txt", "kept\n");
        const JsonOut j = runJson(exe, {"album", "export", text(wsPath), "--out", text(c), "--overwrite"});
        check(j.err.find("EXPORT.mgold-00000000000000bb") != std::string::npos, "ALB-081",
              "ALB-081 the leftover in other case is named: " + shown(j.doc, j.err));
        check(fs::is_regular_file(other / "keep.txt", ec), "ALB-081", "ALB-081 and kept");
    }
#endif

    // ALB-055 (Windows): setting the old target aside fails while a file in it is open; nothing is changed.
#ifdef _WIN32
    {
        const Tree outBefore = treeOf(out);
        JsonOut j;
        {
            std::ifstream held(out / "manifest.json", std::ios::binary);
            j = runJson(exe, {"album", "export", text(wsPath), "--out", text(out), "--overwrite"});
        }
        const std::string base = text(out.filename());
        if (j.code == 0) {
            std::printf("ALB-055 skipped: an open file did not stop the folder from being set aside on this drive\n");
        } else {
            check(errorCode(j) == "ws.cli.io" && errorMessage(j).find("nothing was changed") != std::string::npos, "ALB-055",
                  "ALB-055 refused ws.cli.io with nothing changed: " + shown(j.doc, j.err));
            check(treeOf(out) == outBefore, "ALB-055", "ALB-055 the old target is unchanged:" + treeDiff(outBefore, treeOf(out)));
        }
        check(treeOf(keepOld) == oldBefore, "ALB-055", "ALB-055 the planted .mgold is unchanged:" + treeDiff(oldBefore, treeOf(keepOld)));
        check(namesStarting(work, base + ".mgtmp-").empty() && namesStarting(work, base + ".mgold-").empty(), "ALB-055",
              "ALB-055 no run-owned folder left");
    }
#else
    std::printf("ALB-055 skipped: holding a file open does not stop a folder rename on this platform\n");
#endif

    // ALB-057 (Linux, macOS): the final removal of the set-aside copy fails; the export is done and names the kept folder.
#ifdef _WIN32
    std::printf("ALB-057 skipped: Windows cannot let the rename succeed and the removal fail without a product hook\n");
#else
    if (::geteuid() == 0) {
        std::printf("ALB-057 skipped: run as root, so permissions are not enforced\n");
    } else {
        // T is an unchanged earlier export (FR-013); removing owner-write from T itself lets the rename within its parent
        // succeed and the removal of its files fail, so the best-effort pre-check keeps the copy whole (research R10).
        const Tree outBefore = treeOf(out);
        fs::permissions(out, fs::perms::owner_write, fs::perm_options::remove, ec);
        const JsonOut j = runJson(exe, {"album", "export", text(wsPath), "--out", text(out), "--overwrite"});
        std::string kept;
        if (j.doc) {
            if (const JsonValue* k = j.doc->find("old_folder_kept")) {
                kept = k->text;
            }
        }
        const fs::path keptPath = u8path(kept);
        const std::string base = text(out.filename());
        check(j.code == 0 && hex16After(text(keptPath.filename()), base + ".mgold-"), "ALB-057",
              "ALB-057 exit 0 and old_folder_kept names <out>.mgold-<16 hex>: " + shown(j.doc, j.err));
        check(j.err.find("the old folder could not be removed") != std::string::npos && j.err.find(text(keptPath.filename())) != std::string::npos,
              "ALB-057", "ALB-057 the notice names the kept folder: " + j.err);
        if (!kept.empty()) {
            fs::permissions(keptPath, fs::perms::owner_write, fs::perm_options::add, ec);
            check(!outBefore.empty() && treeOf(keptPath) == outBefore, "ALB-057",
                  "ALB-057 the kept folder holds every old file with the same bytes:" + treeDiff(outBefore, treeOf(keptPath)));
            fs::remove_all(keptPath, ec);  // made by this export, under the test's own folder
        }
        fs::permissions(out, fs::perms::owner_write, fs::perm_options::add, ec);
        check(folderNames(out) == expected, "ALB-057", "ALB-057 the target holds exactly the album files: " + pyStrList(folderNames(out)));
    }
#endif
    fs::remove_all(keepOld, ec);  // planted by this test
    fs::remove_all(keepTmp, ec);
}

int body(const std::string& exe, const fs::path& fixtures, const fs::path& work) {
    constexpr const char* kField = "ALB-042";       // a document missing a field the old check indexed
    constexpr const char* kFirstToken = "ALB-043";  // the set reply without its revision token
    constexpr const char* kApplyToken = "ALB-044";  // the apply reply without its revision token
    constexpr const char* kExportFile = "ALB-046";  // an exported file named by the manifest is unreadable
    std::error_code ec;
    fs::remove_all(work, ec);
    fs::create_directories(work, ec);
    const fs::path wsPath = (work / u8path("Lantern \xC3\xA4lbum")).make_preferred();
    const fs::path out = (work / "export").make_preferred();
    const std::string ws = text(wsPath);
    const std::vector<std::string> order4 = {"ignition", "long-watch", "squall-line", "first-light"};

    JsonOut j = runJson(exe, {"create", ws, "--title", "Lantern Hours"});
    check(j.code == 0, "ALB-001", "create: rc=" + std::to_string(j.code) + " " + j.err);

    j = runJson(exe, {"album", "show", ws});
    {
        const JsonValue* album = j.doc ? j.doc->find("album") : nullptr;
        check(j.code == 0 && truthy(j.doc) && (!album || album->kind == JsonValue::Kind::Null), "ALB-002",
              "show on an empty workspace: rc=" + std::to_string(j.code) + " " + shown(j.doc, j.err));
    }

    // MG-630: album metrics need an album, like album check.
    j = runJson(exe, {"album", "metrics", ws});
    check(j.code != 0 && truthy(j.doc) && isString(need(need(j.doc, "error", kField), "code", kField), "ws.album.none"),
          "ALB-003", "metrics without an album refused: rc=" + std::to_string(j.code) + " " + shown(j.doc, j.err));

    const std::string albumJson = text((fixtures / "album.json").make_preferred());
    j = runJson(exe, {"album", "set", ws, "--file", albumJson, "--reason", "bible and planned tracks"});
    check(j.code == 0 && truthy(j.doc) && numberIs(need(need(j.doc, "revision", kField), "number", kField), 1),
          "ALB-004", "set: rc=" + std::to_string(j.code) + " " + shown(j.doc, j.err));
    if (g_fails != 0) {
        return 1;
    }
    const std::string firstToken = need(need(j.doc, "revision", kFirstToken), "token", kFirstToken).text;
    std::string token = firstToken;

    // A second set without the base token is refused as stale and stores nothing.
    j = runJson(exe, {"album", "set", ws, "--file", albumJson});
    check(j.code == 7 && truthy(j.doc) && isString(need(need(j.doc, "error", kField), "code", kField), "ws.album.stale"),
          "ALB-005", "set without base: rc=" + std::to_string(j.code) + " " + shown(j.doc, j.err));

    const std::vector<std::pair<std::string, std::string>> plans = {{"first-light", "04_first_light.mgl"},
                                                                    {"ignition", "01_ignition.mgl"},
                                                                    {"squall-line", "03_squall_line.mgl"},
                                                                    {"long-watch", "02_long_watch.mgl"}};
    for (const auto& [tid, f] : plans) {
        j = runJson(exe, {"album", "add-track", ws, "--mgl", text((fixtures / f).make_preferred()), "--id", tid, "--base",
                          token});
        check(j.code == 0 && truthy(j.doc) && isString(need(j.doc, "branch", kField), "album-" + tid), "ALB-006",
              "add-track " + tid + ": rc=" + std::to_string(j.code) + " " + shown(j.doc, j.err));
        if (j.code != 0) {
            return 1;
        }
        token = need(need(j.doc, "revision", kField), "token", kField).text;
    }

    // Preview: no change.
    j = runJson(exe, {"album", "sequence", ws});
    {
        std::optional<std::vector<std::string>> order;
        if (truthy(j.doc)) {
            order = strings(need(need(j.doc, "sequence", kField), "order", kField), "", kField);
        }
        check(j.code == 0 && order && *order == order4, "ALB-007", "sequence preview: " + shown(j.doc, j.err));
        check(truthy(j.doc) && isString(need(need(j.doc, "sequence", kField), "method", kField), "exhaustive"),
              "ALB-008", "sequence method");
    }
    j = runJson(exe, {"album", "show", ws});
    check(truthy(j.doc) && isString(need(need(j.doc, "revision", kField), "token", kField), token), "ALB-009",
          "preview stored nothing");

    j = runJson(exe, {"album", "sequence", ws, "--apply", "--base", firstToken});
    check(j.code == 7 && truthy(j.doc) && isString(need(need(j.doc, "error", kField), "code", kField), "ws.album.stale"),
          "ALB-010", "stale apply refused: rc=" + std::to_string(j.code) + " " + shown(j.doc, j.err));
    j = runJson(exe, {"album", "sequence", ws, "--apply", "--base", token});
    check(j.code == 0 && truthy(j.doc) && numberIs(need(need(j.doc, "revision", kField), "number", kField), 6),
          "ALB-011", "apply: rc=" + std::to_string(j.code) + " " + shown(j.doc, j.err));
    token = need(need(j.doc, "revision", kApplyToken), "token", kApplyToken).text;

    j = runJson(exe, {"album", "check", ws});
    check(j.code == 0 && truthy(j.doc) && isTrue(need(need(j.doc, "arc", kField), "pass", kField)), "ALB-012",
          "check passes: " + shown(j.doc, j.err));
    if (truthy(j.doc)) {
        const JsonValue* arcAt = &need(j.doc, "arc", kField);  // a pointer: GCC 15 -Wdangling-reference
        const JsonValue& arc = *arcAt;
        check(isString(need(arc, "template", kField), "classic-v1") &&
                  std::fabs(num(need(arc, "margin", kField)) - 0.05) < 1e-9,
              "ALB-013", "template and margin reported");
        check(strings(need(arc, "tracks", kField), "track", kField) == order4, "ALB-014", "check order");
        for (const auto& t : need(arc, "tracks", kField).items) {
            const bool readings = isString(need(t, "source", kField), "measured") && t.find("plan_energy") &&
                                  t.find("notes_per_second") && t.find("mean_velocity") && t.find("energy");
            check(readings, "ALB-015", "readings of " + need(t, "track", kField).text);
        }
        check(need(arc, "rules", kField).items.size() == 8, "ALB-016", "8 rules");
    }
    check(truthy(j.doc) && !j.doc->find("motif_rule"), "ALB-MR1", "without --motifs the check shows no motif rule");
    j = runJson(exe, {"album", "check", ws, "--motifs"});
    check(j.code == 0 && truthy(j.doc) && isString(need(need(j.doc, "motif_rule", kField), "outcome", kField), "pass") &&
              strings(need(need(j.doc, "motif_rule", kField), "tracks", kField), "track", kField) == order4,
          "ALB-MR2", "--motifs shows the motif rule per song: " + shown(j.doc, j.err));

    j = runJson(exe, {"album", "history", ws});
    {
        bool ok = j.code == 0 && truthy(j.doc);
        if (ok) {
            const JsonValue* revsAt = &need(j.doc, "revisions", kField);  // a pointer: GCC 15 -Wdangling-reference
            const JsonValue& revs = *revsAt;
            ok = revs.items.size() == 6 && isString(need(revs.items.back(), "token", kField), token);
        }
        check(ok, "ALB-017", "history: " + shown(j.doc, j.err));
    }

    // Round trip: canonical bytes of the stored album equal those computed again after reopening.
    const JsonOut j1 = runJson(exe, {"album", "show", ws});
    const JsonOut j2 = runJson(exe, {"album", "show", ws});
    check(truthy(j1.doc) && truthy(j2.doc) &&
              !mgh::firstDifference(need(j1.doc, "album", kField), need(j2.doc, "album", kField)).has_value() &&
              !mgh::firstDifference(need(need(j1.doc, "revision", kField), "hash", kField),
                                    need(need(j2.doc, "revision", kField), "hash", kField))
                   .has_value(),
          "ALB-018", "stable after reopen");
    if (truthy(j1.doc)) {
        const std::string canon = pyCanonical(need(j1.doc, "album", kField));
        check(isString(need(need(j1.doc, "revision", kField), "hash", kField), mgh::sha256Hex(canon)), "ALB-019",
              "hash = SHA-256 of canonical album bytes");
        check(strings(need(need(j1.doc, "album", kField), "tracks", kField), "slot", kField) ==
                  std::vector<std::string>{"opener", "down", "up", "closer"},
              "ALB-020", "slots by position");
    }

    // Export.
    j = runJson(exe, {"album", "export", ws, "--out", text(wsPath / "inside")});
    check(j.code == 7 && truthy(j.doc) &&
              isString(need(need(j.doc, "error", kField), "code", kField), "ws.cli.inside_workspace"),
          "ALB-021", "export inside workspace refused: " + shown(j.doc, j.err));
    j = runJson(exe, {"album", "export", ws, "--out", text(out)});
    check(j.code == 0 && truthy(j.doc) && numberIs(need(j.doc, "files", kField), 9), "ALB-022",
          "export: rc=" + std::to_string(j.code) + " " + shown(j.doc, j.err));
    std::vector<std::string> expected = {"01-ignition.mid",    "01-ignition.mgl",    "02-long-watch.mid",
                                         "02-long-watch.mgl",  "03-squall-line.mid", "03-squall-line.mgl",
                                         "04-first-light.mid", "04-first-light.mgl", "manifest.json"};
    std::sort(expected.begin(), expected.end());
    const std::vector<std::string> names = folderNames(out);
    check(names == expected, "ALB-023", "export folder content: " + pyStrList(names));
    if (fs::exists(out / "manifest.json", ec)) {
        JsonValue m;
        try {
            m = mgh::parseJson(mgh::readBytes(out / "manifest.json"));
        } catch (const std::exception& e) {
            throw Missing{"ALB-045", std::string("manifest.json (") + e.what() + ")"};
        }
        check(isString(need(m, "schema", kField), "mg.album.export/1") && isString(need(m, "revision", kField), token) &&
                  need(m, "tracks", kField).items.size() == 4,
              "ALB-024", "manifest header");
        for (const auto& t : need(m, "tracks", kField).items) {
            for (const std::string kind : {"mid", "mgl"}) {
                const std::string file = need(t, kind, kField).text;
                std::string digest;
                try {
                    digest = mgh::sha256File(out / u8path(file));
                } catch (const std::exception& e) {
                    throw Missing{kExportFile, file + " (" + e.what() + ")"};
                }
                check(isString(need(t, kind + "_sha256", kField), digest), "ALB-025", "hash of " + file);
            }
            const std::string mid = need(t, "mid", kField).text;
            std::string bytes;
            try {
                bytes = mgh::readBytes(out / u8path(mid));
            } catch (const std::exception& e) {
                throw Missing{kExportFile, mid + " (" + e.what() + ")"};
            }
            check(bytes.substr(0, 4) == "MThd", "ALB-026", "SMF header " + mid);
        }
    }
    j = runJson(exe, {"album", "export", ws, "--out", text(out)});
    check(j.code == 7 && truthy(j.doc) && isString(need(need(j.doc, "error", kField), "code", kField), "ws.cli.exists"),
          "ALB-027", "existing folder refused: " + shown(j.doc, j.err));
    j = runJson(exe, {"album", "export", ws, "--out", text(out), "--overwrite"});
    check(j.code == 0, "ALB-028", "overwrite allowed: " + shown(j.doc, j.err));
    check(folderNames(out) == expected, "ALB-029", "overwrite leaves exactly the album files");
    std::vector<std::string> leftovers;
    for (const auto& n : folderNames(work)) {
        if (n != text(wsPath.filename()) && n != text(out.filename())) {
            leftovers.push_back(n);
        }
    }
    check(leftovers.empty(), "ALB-030", "no temporary folders left: " + pyStrList(leftovers));

    Out r = run(exe, {"album", "check", ws});
    check(r.code == 0 && r.out.find("classic-v1") != std::string::npos && r.out.find("pass") != std::string::npos,
          "ALB-031", "text check output");

    // MG-630: cross-track album metrics, read-only.
    j = runJson(exe, {"album", "metrics", ws});
    check(j.code == 0 && truthy(j.doc) && isTrue(need(j.doc, "ok", kField)), "ALB-032",
          "metrics: rc=" + std::to_string(j.code) + " " + shown(j.doc, j.err));
    const JsonValue* okV = j.doc ? j.doc->find("ok") : nullptr;
    if (truthy(j.doc) && okV && truthy(*okV)) {
        const JsonValue* mAt = &need(j.doc, "metrics", kField);  // a pointer: GCC 15 -Wdangling-reference
        const JsonValue& m = *mAt;
        check(isString(need(m, "schema", kField), "mg.album.metrics/1"), "ALB-033", "metrics schema");
        check(strings(need(m, "order", kField), "", kField) == order4, "ALB-034", "metrics order");
        std::map<std::string, const JsonValue*> motifs, curves;
        for (const auto& x : need(m, "motifs", kField).items) {
            motifs[need(x, "name", kField).text] = &x;
        }
        for (const auto& c : need(m, "curves", kField).items) {
            curves[need(c, "id", kField).text] = &c;
        }
        auto motif = [&](const std::string& name) -> const JsonValue& {
            const auto it = motifs.find(name);
            if (it == motifs.end()) {
                throw Missing{kField, "motif " + name};
            }
            return *it->second;
        };
        auto curve = [&](const std::string& id) -> const JsonValue& {
            const auto it = curves.find(id);
            if (it == curves.end()) {
                throw Missing{kField, "curve " + id};
            }
            return *it->second;
        };
        check(isTrue(need(motif("BEACON"), "recurring", kField)) &&
                  numberIs(need(motif("BEACON"), "tracks_with", kField), 3),
              "ALB-035", "BEACON recurs in 3 tracks");
        check(isTrue(need(motif("TIDE"), "recurring", kField)) && numberIs(need(motif("TIDE"), "tracks_with", kField), 4),
              "ALB-036", "TIDE recurs in 4 tracks");
        std::vector<double> tempo;
        for (const auto& v : need(curve("tempo"), "values", kField).items) {
            tempo.push_back(std::nearbyint(num(v)));
        }
        check(tempo == std::vector<double>{116, 92, 124, 84}, "ALB-037", "tempo curve");
        check(isString(need(curve("tempo"), "directions", kField), "dud"), "ALB-038", "tempo directions");
        check(isString(need(need(j.doc, "revision", kField), "token", kField), token), "ALB-039", "metrics stored nothing");
    }
    const JsonOut j3 = runJson(exe, {"album", "show", ws});
    check(truthy(j3.doc) && isString(need(need(j3.doc, "revision", kField), "token", kField), token), "ALB-040",
          "album unchanged after metrics");
    r = run(exe, {"album", "metrics", ws});
    check(r.code == 0 && r.out.find("BEACON") != std::string::npos && r.out.find("recurring") != std::string::npos &&
              r.out.find("tempo") != std::string::npos,
          "ALB-041", "text metrics output");

    mg4721Cases(exe, work, wsPath, out, expected);  // MG-4721: ALB-047..ALB-062

    if (g_fails != 0) {
        return 1;
    }
    std::printf("album_cli_check: OK\n");
    return 0;
}

}  // namespace

MG_TEST_MAIN_ARGS(album_cli_check, int argc, char** argv) {
    if (argc != 4) {
        std::printf("Usage: mg_core_tests album_cli_check WS_EXE FIXTURE_DIR WORK_DIR\n");
        return 2;
    }
    try {
        return body(argv[1], u8path(argv[2]), u8path(argv[3]));
    } catch (const Missing& m) {
        std::printf("FAIL %s: missing field %s\n", m.id.c_str(), m.field.c_str());
        std::fflush(stdout);
        return 1;
    }
}
