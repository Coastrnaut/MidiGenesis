// MG-1324 (CAP-0038): `mg_evidence record-scan`
// (specs/1324-mg-1324-privacy-provider-experiment-runner-mg-evidence-operator-meas/contracts/record-scan.md).
// Before a record leaves the private repositories, every line of every file in it (and of every entry of a stored zip)
// is checked for four kinds of leak: a key (the secret-like rule of secret.h), a provider request id, an absolute path,
// and a personal string (this computer's account and computer names, e-mail addresses, a personal list). Only the file,
// line and kind of a hit are reported, never the matched text, a name or a list entry. Compressed archives are refused,
// since their bytes hide text. Read-only: nothing written, no program started, no connection opened.
#include "cli.h"
#include "commands.h"
#include "files.h"
#include "refusals.h"
#include "secret.h"
#include "zipstore.h"

#include "midigenesis/core/json.h"
#include "midigenesis/core/platform.h"

#include <algorithm>
#include <array>
#include <cctype>
#include <cstdint>
#include <map>
#include <set>
#include <string>
#include <string_view>
#include <system_error>
#include <tuple>
#include <vector>

namespace mgevidence {

namespace {

constexpr const char* kSchema = "mg.evidence.record_scan/1";
constexpr std::size_t kMinName = 3;
const std::array<const char*, 4> kKinds = {"key", "request_id", "absolute_path", "personal"};

bool alnum(char c) { return std::isalnum(static_cast<unsigned char>(c)) != 0; }
bool alpha(char c) { return std::isalpha(static_cast<unsigned char>(c)) != 0; }
bool wordChar(char c) { return alnum(c) || c == '_'; }
char low(char c) { return static_cast<char>(std::tolower(static_cast<unsigned char>(c))); }
bool pathChar(char c) { return alnum(c) || c == '.' || c == '_' || c == '-' || c == '~'; }

[[noreturn]] void refuse(const std::string& rule, const std::string& message) {
    throw EvidenceError(kExitRefused, "evidence.record_scan." + rule, message);
}

// --- request ids -------------------------------------------------------------------------------------------------------

bool requestId(std::string_view t) {
    for (std::size_t i = 0; i + 4 <= t.size(); ++i) {
        if ((t.compare(i, 4, "req_") == 0 || t.compare(i, 4, "msg_") == 0) && (i == 0 || !alnum(t[i - 1]))) {
            std::size_t n = 0;
            while (i + 4 + n < t.size() && alnum(t[i + 4 + n])) ++n;
            if (n >= 16) return true;
        }
    }
    // The value of a request-id, x-request-id or request_id field or header (any case).
    for (std::size_t i = 0; i < t.size(); ++i) {
        if (t[i] != ':' && t[i] != '=') continue;
        std::size_t e = i;
        while (e > 0 && (t[e - 1] == ' ' || t[e - 1] == '\t')) --e;
        if (e > 0 && t[e - 1] == '"') --e;
        std::size_t b = e;
        while (b > 0 && (alnum(t[b - 1]) || t[b - 1] == '-' || t[b - 1] == '_')) --b;
        std::string name;
        for (std::size_t k = b; k < e; ++k) name.push_back(low(t[k]));
        if (name != "request-id" && name != "x-request-id" && name != "request_id") continue;
        std::size_t v = i + 1;
        while (v < t.size() && (t[v] == ' ' || t[v] == '\t')) ++v;
        if (v < t.size() && t[v] == '"') ++v;
        std::size_t n = 0;
        while (v + n < t.size() && t[v + n] != '"' && t[v + n] != ',' && t[v + n] != ' ' && t[v + n] != '}' &&
               t[v + n] != '\r')
            ++n;
        const std::string_view value = t.substr(v, n);
        if (!value.empty() && value != "null") return true;
    }
    return false;
}

// --- absolute paths ----------------------------------------------------------------------------------------------------

// Marks the text of every `scheme://...` URL (up to the next space or quote) so that its path part is not a hit.
std::vector<bool> urlMask(std::string_view t) {
    std::vector<bool> m(t.size(), false);
    for (std::size_t i = 0; i + 3 <= t.size(); ++i) {
        if (t.compare(i, 3, "://") != 0) continue;
        std::size_t b = i;
        while (b > 0 && (alnum(t[b - 1]) || t[b - 1] == '+' || t[b - 1] == '.' || t[b - 1] == '-')) --b;
        if (b == i || !alpha(t[b])) continue;
        std::size_t e = i + 3;
        while (e < t.size() && t[e] != ' ' && t[e] != '"' && t[e] != '\'' && t[e] != '\t') ++e;
        for (std::size_t k = b; k < e; ++k) m[k] = true;
        i = e;
    }
    return m;
}

bool absolutePath(std::string_view t) {
    const std::vector<bool> url = urlMask(t);
    auto posixStart = [&](std::size_t i) { return i == 0 || !(alnum(t[i - 1]) || t[i - 1] == '.' || t[i - 1] == ':'); };
    for (std::size_t i = 0; i < t.size(); ++i) {
        if (url[i]) continue;
        // X:\ or X:/ not after a letter or digit.
        if (i + 2 < t.size() && alpha(t[i]) && t[i + 1] == ':' && (t[i + 2] == '\\' || t[i + 2] == '/') &&
            (i == 0 || !alnum(t[i - 1])))
            return true;
        // \\host\ (also inside JSON escaping, where it reads \\\\host\\).
        if (i + 3 < t.size() && t[i] == '\\' && t[i + 1] == '\\' && (i == 0 || t[i - 1] != '\\')) {
            std::size_t k = i + 2;
            while (k < t.size() && t[k] == '\\') ++k;
            std::size_t n = 0;
            while (k + n < t.size() && (alnum(t[k + n]) || t[k + n] == '.' || t[k + n] == '-' || t[k + n] == '_')) ++n;
            if (n > 0 && k + n < t.size() && t[k + n] == '\\') return true;
        }
        if (t[i] != '/' || !posixStart(i)) continue;
        for (const char* home : {"/home/", "/Users/", "/root/"})
            if (t.compare(i, std::string_view(home).size(), home) == 0) return true;
        // /mnt/<letter>/ and /<letter>/ followed by a path character (MSYS and WSL drive folders).
        if (t.compare(i, 5, "/mnt/") == 0 && i + 6 < t.size() && alpha(t[i + 5]) && t[i + 6] == '/') return true;
        if (i + 3 < t.size() && alpha(t[i + 1]) && t[i + 2] == '/' && pathChar(t[i + 3])) return true;
    }
    return false;
}

// --- personal strings --------------------------------------------------------------------------------------------------

bool wholeWord(std::string_view t, std::string_view word) {
    if (word.empty() || t.size() < word.size()) return false;
    for (std::size_t i = 0; i + word.size() <= t.size(); ++i) {
        bool same = true;
        for (std::size_t k = 0; k < word.size() && same; ++k) same = low(t[i + k]) == low(word[k]);
        if (!same) continue;
        const bool before = i == 0 || !wordChar(t[i - 1]);
        const bool after = i + word.size() == t.size() || !wordChar(t[i + word.size()]);
        if (before && after) return true;
    }
    return false;
}

bool email(std::string_view t) {
    auto localChar = [](char c) { return alnum(c) || c == '.' || c == '_' || c == '%' || c == '+' || c == '-'; };
    for (std::size_t at = 1; at + 1 < t.size(); ++at) {
        if (t[at] != '@' || !localChar(t[at - 1])) continue;
        std::size_t e = at + 1, lastDot = std::string_view::npos;
        while (e < t.size() && (alnum(t[e]) || t[e] == '.' || t[e] == '-')) {
            if (t[e] == '.') lastDot = e;
            ++e;
        }
        if (lastDot == std::string_view::npos || lastDot == at + 1) continue;
        std::size_t tld = 0;
        for (std::size_t k = lastDot + 1; k < e && alpha(t[k]); ++k) ++tld;
        if (tld >= 2 && lastDot + 1 + tld == e) return true;
    }
    return false;
}

struct Personal {
    std::vector<std::string> words;  // account, computer and list entries in use (never printed)
    std::string account = "unavailable", computer = "unavailable";
    std::int64_t listEntries = 0;
};

std::string nameState(const std::optional<std::string>& name, Personal& p) {
    if (!name || name->empty()) return "unavailable";
    if (name->size() < kMinName) return "short";
    p.words.push_back(*name);
    return "checked";
}

Personal readPersonal(const Args& a, const fs::path& base) {
    Personal p;
    for (const char* opt : {"account", "computer"})
        if (const auto v = a.value(opt); v && v->empty())
            throw EvidenceError(kExitUsage, "evidence.usage.argument", std::string("--") + opt + " cannot be empty");
    auto account = a.value("account");
    if (!account) account = mg::platform::getEnv("USERNAME");
    if (!account || account->empty()) account = mg::platform::getEnv("USER");
    auto computer = a.value("computer");
    if (!computer) computer = mg::platform::getEnv("COMPUTERNAME");
    if (!computer || computer->empty()) computer = mg::platform::getEnv("HOSTNAME");
    p.account = nameState(account, p);
    p.computer = nameState(computer, p);
    if (const auto list = a.value("personal")) {
        const fs::path lp = fs::absolute(pathFromUtf8(*list)).lexically_normal();
        if (auto r = refusedPath(lp, base, "--personal")) throw EvidenceError(kExitRefused, r->code, r->message);
        const auto bytes = readBytes(lp);
        if (!bytes) refuse("input", "the personal list cannot be read");
        std::size_t start = 0, lineNo = 0;
        while (start <= bytes->size()) {
            std::size_t end = bytes->find('\n', start);
            if (end == std::string::npos) end = bytes->size();
            ++lineNo;
            std::string entry = bytes->substr(start, end - start);
            while (!entry.empty() && (entry.back() == '\r' || entry.back() == ' ' || entry.back() == '\t')) entry.pop_back();
            std::size_t lead = 0;
            while (lead < entry.size() && (entry[lead] == ' ' || entry[lead] == '\t')) ++lead;
            entry.erase(0, lead);
            if (!entry.empty() && entry[0] != '#') {
                if (entry.size() < kMinName)
                    throw EvidenceError(kExitUsage, "evidence.usage.argument",
                                        "personal list line " + std::to_string(lineNo) + ": an entry needs at least 3 characters");
                p.words.push_back(entry);
                ++p.listEntries;
            }
            if (end == bytes->size()) break;
            start = end + 1;
        }
    }
    return p;
}

// --- the walk ----------------------------------------------------------------------------------------------------------

struct Hit {
    std::string file;
    std::int64_t line = 0;
    std::string kind;
    bool operator<(const Hit& o) const { return std::tie(file, line, kind) < std::tie(o.file, o.line, o.kind); }
};

struct Scan {
    const Personal* personal = nullptr;
    std::set<Hit> hits;
    std::int64_t files = 0;

    void text(const std::string& file, std::string_view bytes) {
        ++files;
        std::size_t start = 0;
        std::int64_t lineNo = 0;
        while (start < bytes.size()) {
            std::size_t end = bytes.find('\n', start);
            if (end == std::string_view::npos) end = bytes.size();
            ++lineNo;
            const std::string_view line = bytes.substr(start, end - start);
            if (secretLikeText(line)) hits.insert({file, lineNo, "key"});
            if (requestId(line)) hits.insert({file, lineNo, "request_id"});
            if (absolutePath(line)) hits.insert({file, lineNo, "absolute_path"});
            bool mine = email(line);
            for (const auto& w : personal->words)
                if (!mine && wholeWord(line, w)) mine = true;
            if (mine) hits.insert({file, lineNo, "personal"});
            start = end + 1;
        }
    }

    void file(const std::string& rel, const std::string& bytes) {
        const auto starts = [&](std::string_view sig) { return bytes.compare(0, sig.size(), sig) == 0; };
        if (starts(std::string_view("\x1f\x8b", 2)) || starts(std::string_view("7z\xbc\xaf\x27\x1c", 6)))
            refuse("compressed", rel + " is a compressed archive; its text cannot be checked");
        if (starts(std::string_view("PK\x03\x04", 4))) {
            const auto [zip, err] = zipRead(bytes);
            if (err.kind == ZipReadError::Unsupported)
                refuse("compressed", rel + " holds a compressed or zip64 entry; its text cannot be checked");
            if (zip) {
                for (const auto& [name, data] : zip->entries) text(rel + "!" + name, data);
                return;
            }
        }
        text(rel, bytes);  // text, or other binary bytes read as they are
    }
};

void walk(const fs::path& root, Scan& scan) {
    std::error_code ec;
    if (fs::is_regular_file(root, ec)) {
        const auto bytes = readBytes(root);
        if (!bytes) refuse("input", "the record cannot be read");
        scan.file(pathToUtf8(root.filename()), *bytes);
        return;
    }
    if (!fs::is_directory(root, ec)) refuse("input", "the record is missing");
    std::vector<std::pair<std::string, fs::path>> files;
    fs::recursive_directory_iterator it(root, fs::directory_options::none, ec), end;
    if (ec) refuse("input", "the record folder cannot be read");
    for (; it != end; it.increment(ec)) {
        if (ec) refuse("input", "an entry of the record cannot be read");
        const fs::path p = it->path();
        const std::string rel = relativeUtf8(p, root);
        const std::string leaf = pathToUtf8(p.filename());
        if (refusedComponent(leaf)) refuse("input", rel + " is a sealed location and is never read");
        if (it->is_directory(ec)) {
            if (leaf == ".git") refuse("repository", rel + " is a repository folder; scan an exported record instead");
            continue;
        }
        if (it->is_regular_file(ec)) files.emplace_back(rel, p);
    }
    if (files.empty()) refuse("input", "the record folder holds no file");
    std::sort(files.begin(), files.end());
    for (const auto& [rel, p] : files) {
        const auto bytes = readBytes(p);
        if (!bytes) refuse("input", rel + " cannot be read");
        scan.file(rel, *bytes);
    }
}

Outcome runScan(const Args& a) {
    const fs::path base = fs::absolute(pathFromUtf8(".")).lexically_normal();
    const fs::path record = fs::absolute(pathFromUtf8(a.positional.at(0))).lexically_normal();
    if (auto r = refusedPath(record, base, "record")) throw EvidenceError(kExitRefused, r->code, r->message);
    const Personal personal = readPersonal(a, base);
    Scan scan;
    scan.personal = &personal;
    walk(record, scan);

    std::map<std::string, std::int64_t> byKind;
    for (const char* k : kKinds) byKind[k] = 0;
    mg::JsonArray findings;
    std::string text;
    for (const auto& h : scan.hits) {
        ++byKind[h.kind];
        mg::Json row = mg::Json::object();
        row["file"] = h.file;
        row["line"] = h.line;
        row["kind"] = h.kind;
        findings.push_back(row);
        text += h.file + ":" + std::to_string(h.line) + ": " + h.kind + "\n";
    }
    const auto hits = static_cast<std::int64_t>(scan.hits.size());
    mg::Json r = mg::Json::object();
    r["schema"] = kSchema;
    r["files"] = scan.files;
    r["hits"] = hits;
    mg::Json kinds = mg::Json::object();
    for (const auto& [k, n] : byKind) kinds[k] = n;
    r["by_kind"] = kinds;
    r["account_name"] = personal.account;
    r["computer_name"] = personal.computer;
    r["personal_list"] = personal.listEntries;
    r["findings"] = mg::Json(std::move(findings));

    text += "record scan: " + std::to_string(scan.files) + " files, " + std::to_string(hits) + " hits (";
    if (hits) {
        for (std::size_t i = 0; i < kKinds.size(); ++i)
            text += std::string(i ? ", " : "") + kKinds[i] + " " + std::to_string(byKind[kKinds[i]]);
    } else {
        text += "account name " + personal.account + ", computer name " + personal.computer + ", personal list " +
                std::to_string(personal.listEntries);
    }
    text += ")\n";
    Outcome o = Outcome::ok(r);
    o.text = text;
    if (hits) o.exit = kExitValidation;
    return o;
}

}  // namespace

Command recordScanCommand() {
    Command c;
    c.name = "record-scan";
    c.summary = "check a record for keys, request ids, absolute paths and personal strings before it leaves (MG-1324)";
    c.schema = kSchema;
    c.usage = "<record file or folder> [--personal FILE] [--account NAME] [--computer NAME] [--json]";
    c.valueOptions = {"personal", "account", "computer"};
    c.minPositional = 1;
    c.maxPositional = 1;
    c.run = runScan;
    return c;
}

}  // namespace mgevidence
