// MG-1044: attempt-record reader, closed status set, redaction, index.csv (see record.h).
#include "record.h"

#include "canonjson.h"
#include "refusals.h"
#include "secret.h"
#include "midigenesis/core/platform.h"

#include <algorithm>
#include <regex>
#include <sstream>

namespace mgevidence::kit::rec {

const std::set<std::string>& terminalStatuses() {
    static const std::set<std::string> s = {"ok",     "refused", "provider_error", "uncertain",    "invalid_export", "not_sent",
                                            "not_run", "failed",  "timeout",        "child_failed", "cancelled",      "incomplete"};
    return s;
}

bool isJournalState(const std::string& s) { return s == "planned" || s == "started"; }

void refuse7(const std::string& code, const std::string& message) {
    throw EvidenceError(kExitRefused, "evidence.kit." + code, message);
}
void fail5(const std::string& code, const std::string& message) {
    throw EvidenceError(kExitValidation, "evidence.kit." + code, message);
}
std::string need(const Args& a, const std::string& name) {
    const auto v = a.value(name);
    if (!v || v->empty()) throw EvidenceError(kExitUsage, "evidence.usage.argument", "--" + name + " is required");
    return *v;
}

const Attempt* Ledger::find(const std::string& id) const {
    const auto it = byId.find(id);
    return it == byId.end() ? nullptr : &attempts[it->second];
}

std::string unitOf(const mg::Json& merged, const std::string& id) {
    const std::string u = merged["unit"].isString() ? merged["unit"].asString() : "";
    return u.empty() ? id : u;
}

Ledger readLedger(const fs::path& dir) {
    Ledger L;
    L.dir = dir;
    const auto bytes = readBytes(dir / "attempts.jsonl");
    if (!bytes) return L;
    std::istringstream in(*bytes);
    long long n = 0;
    static const std::regex idRe("\"attempt_id\"\\s*:\\s*\"([^\"]*)\"");
    auto attemptFor = [&](const std::string& id, long long line) -> Attempt& {
        auto it = L.byId.find(id);
        if (it == L.byId.end()) {
            Attempt a;
            a.id = id;
            a.firstLine = line;
            a.merged = mg::Json::object();
            L.byId[id] = L.attempts.size();
            L.attempts.push_back(a);
            return L.attempts.back();
        }
        return L.attempts[it->second];
    };
    std::set<std::string> torn;
    for (std::string text; std::getline(in, text);) {
        ++n;
        if (!text.empty() && text.back() == '\r') text.pop_back();
        if (text.empty()) continue;
        auto parsed = mg::Json::parse(text);
        if (!parsed.ok() || !parsed.value().isObject() || !parsed.value()["attempt_id"].isString()) {
            mg::Json bad = mg::Json::object();
            bad["line"] = static_cast<std::int64_t>(n);
            std::smatch m;
            if (std::regex_search(text, m, idRe)) {
                bad["attempt_id"] = m[1].str();
                attemptFor(m[1].str(), n);
                torn.insert(m[1].str());
            } else {
                bad["attempt_id"] = nullptr;
            }
            bad["reason"] = parsed.ok() ? "not an attempt line" : "invalid or truncated JSON";
            L.invalidLines.push(bad);
            continue;
        }
        const mg::Json& doc = parsed.value();
        const std::string status = doc["status"].asString();
        if (!terminalStatuses().count(status) && !isJournalState(status))
            fail5("status_unknown", "attempts.jsonl line " + std::to_string(n) + ": status '" + status + "' is outside the closed set");
        Attempt& a = attemptFor(doc["attempt_id"].asString(), n);
        a.lines.push_back(Line{n, doc});
        for (const auto& [k, v] : doc.asObject()) a.merged[k] = v;
    }
    for (auto& a : L.attempts) {
        const std::string last = a.lines.empty() ? "" : a.lines.back().doc["status"].asString();
        a.terminal = terminalStatuses().count(last) > 0 && !torn.count(a.id);
        a.status = a.terminal ? last : "incomplete";
        a.unit = unitOf(a.merged, a.id);
        a.retryOf = a.merged["retry_of"].isString() ? a.merged["retry_of"].asString() : "";
    }
    return L;
}

namespace {
void replaceAll(std::string& s, const std::string& from, const std::string& to) {
    if (from.empty()) return;
    for (std::size_t p = s.find(from); p != std::string::npos; p = s.find(from, p + to.size())) s.replace(p, from.size(), to);
}
}  // namespace

std::string redact(const std::string& text) {
    std::string t = text;
    // user home paths with any user name (both separators)
    static const std::regex home(R"(([A-Za-z]:[\\/]+Users[\\/]+|/home/|/Users/)[^\\/\s"']+)", std::regex::icase);
    t = std::regex_replace(t, home, "<redacted>");
    for (const char* var : {"COMPUTERNAME", "HOSTNAME"})
        if (const auto h = mg::platform::getEnv(var); h && h->size() >= 2) replaceAll(t, *h, "<redacted>");
    std::string out, w;
    auto flush = [&] {
        if (w.empty()) return;
        out += secretLike({w}) ? std::string("<redacted>") : w;
        w.clear();
    };
    for (char c : t) {
        if (c == ' ' || c == '\t' || c == '\n' || c == '\r') {
            flush();
            out += c;
        } else {
            w += c;
        }
    }
    flush();
    if (out.size() > 300) out.resize(300);
    return out;
}

bool escapesRoot(const std::string& rel) {
    if (rel.empty() || rel[0] == '/' || rel[0] == '\\' || rel.find('\\') != std::string::npos) return true;
    if (rel.size() >= 2 && rel[1] == ':') return true;
    std::istringstream parts(rel);
    for (std::string seg; std::getline(parts, seg, '/');)
        if (seg == ".." || seg.empty()) return true;
    return false;
}

fs::path realPlace(const fs::path& file, const std::string& what, const std::optional<fs::path>& root) {
    std::error_code ec;
    fs::path place = fs::absolute(file, ec);
    if (!ec) place = fs::weakly_canonical(place, ec);
    if (ec) refuse7("path_escape", what + ": its real place cannot be found");
    if (hasSealedName(pathToUtf8(place))) refuse7("sealed_name", what + ": it is in, or links to, a place with a sealed name");
    if (root) {
        const fs::path inside = place.lexically_relative(*root);
        if (inside.empty() || *inside.begin() == "..") refuse7("path_escape", what + ": it is a link to a place outside the folder");
    }
    return place;
}

std::vector<IndexRow> readIndex(const fs::path& file) {
    std::vector<IndexRow> rows;
    const auto bytes = readBytes(file);
    if (!bytes) return rows;
    std::istringstream in(crlfToLf(*bytes));
    long long n = 0;
    for (std::string line; std::getline(in, line);) {
        ++n;
        if (line.empty() || (n == 1 && line == kIndexHeader)) continue;
        const auto c2 = line.rfind(','), c1 = c2 == std::string::npos ? c2 : line.rfind(',', c2 - 1);
        if (c1 == std::string::npos) fail5("index_row", "index.csv line " + std::to_string(n) + " is not path,bytes,sha256");
        IndexRow r;
        r.path = line.substr(0, c1);
        r.sha256 = line.substr(c2 + 1);
        r.line = n;
        try {
            r.bytes = std::stoll(line.substr(c1 + 1, c2 - c1 - 1));
        } catch (...) {
            fail5("index_row", "index.csv line " + std::to_string(n) + ": bytes is not an integer");
        }
        rows.push_back(r);
    }
    return rows;
}

std::string listingSha256(const fs::path& dir) {
    std::vector<std::string> rows;
    std::error_code ec;
    for (auto it = fs::recursive_directory_iterator(dir, ec); !ec && it != fs::recursive_directory_iterator(); it.increment(ec)) {
        if (!it->is_regular_file(ec)) continue;
        const auto b = readBytes(it->path());
        std::string rel = pathToUtf8(fs::relative(it->path(), dir, ec));
        std::replace(rel.begin(), rel.end(), '\\', '/');
        rows.push_back(rel + "\t" + std::to_string(b ? b->size() : 0) +
                       "\t" + (b ? sha256(*b) : std::string()) + "\n");
    }
    std::sort(rows.begin(), rows.end());
    std::string all;
    for (const auto& r : rows) all += r;
    return sha256(all);
}

}  // namespace mgevidence::kit::rec
