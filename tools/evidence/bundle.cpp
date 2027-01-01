// See bundle.h. The volatile patterns of evidence.py (ISO, ABS, a leading "/" and letter) are matched by hand on code
// points with Python's Unicode classes for \d (decimal digits), \s (str.isspace) and \w (letters, digits, underscore;
// non-ASCII letters by block tables), so no std::regex differs from Python's re here.
#include "bundle.h"

#include "canonjson.h"
#include "cli.h"
#include "coverage.h"
#include "experiments.h"
#include "pyfmt.h"
#include "refusals.h"
#include "midigenesis/core/platform.h"

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <set>
#include <vector>
#ifndef _WIN32
#include <unistd.h>  // gethostname (MAC-TEST-044)
#endif

namespace mgevidence {

namespace {

using mg::Json;

const char* const kEnvFiles[] = {"run.log", "journal.jsonl", "resume.json", "selfcheck-probe.json"};
const char* const kBinary[] = {".mid", ".midi", ".zip", ".wav", ".png", ".gz"};
const std::set<std::string> kVolatileKeys = {
    "started_utc", "ended_utc", "utc", "timestamp", "duration_s", "duration_ms", "elapsed_s", "elapsed_ms", "host",
    "hostname", "pid", "cwd", "binary_sha256_informational", "envelope_sha256", "manifest_sha256", "samples",
    "achieved_interval_ms", "bound_sweeps", "recorded_inputs", "run_environment"};

struct Text {
    std::vector<std::uint32_t> cps;
    std::vector<std::size_t> at;  // byte offset of each code point, plus the end
};

Text decode(const std::string& s) {
    Text t;
    for (std::size_t i = 0; i < s.size();) {
        const auto b = static_cast<unsigned char>(s[i]);
        std::size_t n = b < 0x80 ? 1 : b >= 0xF0 ? 4 : b >= 0xE0 ? 3 : b >= 0xC0 ? 2 : 1;
        if (i + n > s.size()) n = 1;
        std::uint32_t cp = n == 1 ? b : b & (0xFFu >> (n + 1));
        for (std::size_t k = 1; k < n; ++k) cp = (cp << 6) | (static_cast<unsigned char>(s[i + k]) & 0x3Fu);
        t.cps.push_back(cp);
        t.at.push_back(i);
        i += n;
    }
    t.at.push_back(s.size());
    return t;
}

bool digitAt(const Text& t, std::size_t i) { return i < t.cps.size() && pyIsDigitCp(t.cps[i]); }
bool charAt(const Text& t, std::size_t i, std::uint32_t c) { return i < t.cps.size() && t.cps[i] == c; }

// ISO `\d{4}-\d\d-\d\dT\d\d:\d\d(?::\d\d)?(?:\.\d+)?(?:Z|[+-]\d\d:?\d\d)` at i: the end, or 0.
std::size_t isoAt(const Text& t, std::size_t i) {
    std::size_t k = i;
    auto digits = [&](int n) {
        for (int j = 0; j < n; ++j)
            if (!digitAt(t, k + j)) return false;
        k += n;
        return true;
    };
    auto ch = [&](std::uint32_t c) {
        if (!charAt(t, k, c)) return false;
        ++k;
        return true;
    };
    if (!(digits(4) && ch('-') && digits(2) && ch('-') && digits(2) && ch('T') && digits(2) && ch(':') && digits(2)))
        return 0;
    if (charAt(t, k, ':') && digitAt(t, k + 1) && digitAt(t, k + 2)) k += 3;
    if (charAt(t, k, '.') && digitAt(t, k + 1)) {
        ++k;
        while (digitAt(t, k)) ++k;
    }
    if (ch('Z')) return k;
    if (!(charAt(t, k, '+') || charAt(t, k, '-'))) return 0;
    ++k;
    if (!digits(2)) return 0;
    if (digitAt(t, k) && digitAt(t, k + 1)) return k + 2;
    if (charAt(t, k, ':') && digitAt(t, k + 1) && digitAt(t, k + 2)) return k + 3;
    return 0;
}

// ABS `(?:\b[A-Za-z]:[\\/]|\\\\[^\\\s])[^\s"'<>|*?]*` at i: the end, or 0.
std::size_t absAt(const Text& t, std::size_t i) {
    std::size_t k = 0;
    const std::size_t n = t.cps.size();
    if (i + 2 < n) {
        const std::uint32_t c = t.cps[i];
        const bool letter = (c >= 'A' && c <= 'Z') || (c >= 'a' && c <= 'z');
        if (letter && (i == 0 || !pyIsWordCp(t.cps[i - 1])) && charAt(t, i + 1, ':') &&
            (charAt(t, i + 2, '\\') || charAt(t, i + 2, '/')))
            k = i + 3;
        else if (c == '\\' && charAt(t, i + 1, '\\') && i + 2 < n && t.cps[i + 2] != '\\' && !pyIsSpaceCp(t.cps[i + 2]))
            k = i + 3;
    }
    if (!k) return 0;
    while (k < n) {
        const std::uint32_t c = t.cps[k];
        if (pyIsSpaceCp(c) || c == '"' || c == '\'' || c == '<' || c == '>' || c == '|' || c == '*' || c == '?') break;
        ++k;
    }
    return k;
}

std::string sub(const std::string& s, std::size_t (*matchAt)(const Text&, std::size_t), const char* with) {
    const Text t = decode(s);
    std::string out;
    std::size_t i = 0;
    while (i < t.cps.size()) {
        const std::size_t e = matchAt(t, i);
        if (e > i) {
            out += with;
            i = e;
        } else {
            out.append(s, t.at[i], t.at[i + 1] - t.at[i]);
            ++i;
        }
    }
    return out;
}

bool search(const std::string& s, std::size_t (*matchAt)(const Text&, std::size_t)) {
    const Text t = decode(s);
    for (std::size_t i = 0; i < t.cps.size(); ++i)
        if (matchAt(t, i) > i) return true;
    return false;
}

std::string lowerAscii(std::string s) { return asciiLower(std::move(s)); }

bool binaryName(const std::string& rel) {
    const std::string l = lowerAscii(rel);
    for (const char* b : kBinary)
        if (endsWith(l, b)) return true;
    return false;
}

std::string basename(const std::string& rel) {
    const auto at = rel.rfind('/');
    return at == std::string::npos ? rel : rel.substr(at + 1);
}

std::vector<std::string> splitOnSlash(const std::string& s) {
    std::vector<std::string> out;
    std::size_t start = 0;
    for (;;) {
        const auto at = s.find('/', start);
        out.push_back(s.substr(start, at == std::string::npos ? std::string::npos : at - start));
        if (at == std::string::npos) return out;
        start = at + 1;
    }
}

// rel.split("/")[-2:-1] == ["recorded"]: the direct parent folder is named recorded (D7 of G1).
bool underRecorded(const std::string& rel) {
    const auto parts = splitOnSlash(rel);
    return parts.size() >= 2 && parts[parts.size() - 2] == "recorded";
}

bool envFile(const std::string& rel) {
    const std::string b = basename(rel);
    for (const char* e : kEnvFiles)
        if (b == e) return true;
    return underRecorded(rel);
}

// utf8_sorted: byte order of the UTF-8 names (std::string order).
std::vector<std::string> sortedNames(const std::map<std::string, std::string>& m) {
    std::vector<std::string> v;
    for (const auto& kv : m) v.push_back(kv.first);
    return v;
}

Json rowsOf(const std::map<std::string, std::string>& entries) {
    Json rows = Json::array();
    for (const auto& [n, data] : entries) {
        Json r = Json::object();
        r["path"] = Json(n);
        r["part"] = Json(n.substr(0, n.find('/')));
        r["size"] = Json(static_cast<std::int64_t>(data.size()));
        r["sha256"] = Json(sha256(data));
        rows.push(r);
    }
    return rows;
}

// part_root over rows that may come from a manifest: r["part"] and the three keys are required (KeyError otherwise,
// which evidence.py does not catch: an internal error here).
std::string partRoot(const std::vector<Json>& rows, const std::string& part) {
    Json list = Json::array();
    for (const auto& r : rows) {
        try {
            if (!pyEqual(pyItem(r, "part"), Json(part))) continue;
            Json x = Json::object();
            for (const char* k : {"path", "size", "sha256"}) x[k] = pyItem(r, k);
            list.push(x);
        } catch (const PyError& e) {
            throw EvidenceError(kExitInternal, "evidence.internal.manifest_row", e.type + ": " + e.text);
        }
    }
    return sha256(dumps(list, Form::Compact));
}

std::string hostName() {
    if (auto h = mg::platform::getEnv("COMPUTERNAME"); h && !h->empty()) return *h;
    if (auto h = mg::platform::getEnv("HOSTNAME"); h && !h->empty()) return *h;
#ifndef _WIN32
    // MAC-TEST-044: macOS and most Linux shells do not export HOSTNAME; evidence.py's platform.node() is the uname
    // node name, which gethostname() gives (Windows keeps COMPUTERNAME, as before).
    char buf[256] = {};
    if (::gethostname(buf, sizeof buf - 1) == 0 && buf[0]) return buf;
#endif
    return "";
}

// Chore C30(b): the runtime block of environment.json, as evidence.py runtime_record() writes it for a bundle (no
// build tree): crt_mode, ucrtbase, math_runtime, job_desktop and the record-only note. Recorded, never a gate.
std::string jobDesktop(const std::vector<std::string>& texts) {
    static const std::string fallback = "mg_job_run: no private desktop (";
    for (const auto& t : texts) {
        for (auto at = t.find(fallback); at != std::string::npos; at = t.find(fallback, at + 1)) {
            const auto from = at + fallback.size();
            const auto end = t.find_first_of(")\n", from);
            if (end != std::string::npos && t[end] == ')') return "fallback:" + t.substr(from, end - from);
        }
    }
    for (const auto& t : texts)
        for (const char* p : {"mg_job_run: private desktop", "mg_job_run: using a private desktop", "mg_job_run: on a private desktop"})
            if (t.find(p) != std::string::npos) return "private";
    return "none";
}

}  // namespace

// bundle.h (also `mg_evidence freeze-env`)
Json runtimeRecord(const std::vector<std::string>& texts) {
    const std::string rt = mg::platform::mathRuntime();
    Json r = Json::object();
#if defined(_WIN32) && defined(_DLL)
    r["crt_mode"] = Json("dynamic (MultiThreadedDLL, the CMake default)");
#elif defined(_WIN32)
    r["crt_mode"] = Json("static (/MT)");
#else
    r["crt_mode"] = Json("shared libc");
#endif
    r["ucrtbase"] = rt.rfind("ucrtbase ", 0) == 0 ? Json(rt.substr(9)) : Json();
    r["math_runtime"] = Json(rt);
    r["job_desktop"] = Json(jobDesktop(texts));
    r["note"] = Json("recorded only (chore C30b); no compiler or runtime pin");
    return r;
}

namespace {

bool logLike(const std::string& rel) { return endsWith(rel, ".log") || endsWith(rel, ".jsonl") || endsWith(rel, ".txt"); }

std::string readOrIo(const fs::path& p, const std::string& what) {
    auto b = readBytes(p);
    if (!b) throw EvidenceError(kExitIo, "evidence.io.read", "cannot read " + what);
    return *b;
}

std::string bundleName(const fs::path& p) { return pathToUtf8(p.filename()); }

// zipfile.ZipFile(path): the archive, or exit 3 with zipfile's reason.
ZipArchive readArchive(const fs::path& zip) {
    std::error_code ec;
    const std::string name = bundleName(zip);
    if (!fs::exists(zip, ec))
        throw EvidenceError(kExitIo, "evidence.io.bundle",
                            "cannot read bundle " + name + ": [Errno 2] No such file or directory: " + pyReprStr(pathToUtf8(zip)));
    if (fs::is_directory(zip, ec))
        throw EvidenceError(kExitIo, "evidence.io.bundle",
                            "cannot read bundle " + name + ": [Errno 13] Permission denied: " + pyReprStr(pathToUtf8(zip)));
    const auto bytes = readBytes(zip);
    if (!bytes) throw EvidenceError(kExitIo, "evidence.io.bundle", "cannot read bundle " + name + ": cannot open it");
    auto [arc, err] = zipRead(*bytes);
    if (!arc) throw EvidenceError(kExitIo, "evidence.io.bundle", "cannot read bundle " + name + ": " + err.message);
    return std::move(*arc);
}

std::string manifestError(const std::string& name, const std::string& detail) {
    return "bundle " + name + " has no valid bundle-manifest.json (" + detail + ")";
}

// The manifest and its listed rows in first-key order (a repeated path keeps its first position and its last row).
struct Listed {
    Json man;
    std::vector<std::pair<Json, Json>> rows;  // path value -> row
};

Listed readManifest(const ZipArchive& z, const std::string& name) {
    bool crc = true;
    const std::string* data = z.find("bundle-manifest.json", &crc);
    if (!data)
        throw EvidenceError(kExitValidation, "evidence.validation.manifest",
                            manifestError(name, pyReprStr("There is no item named 'bundle-manifest.json' in the archive")));
    if (!crc) throw EvidenceError(kExitInternal, "evidence.internal.crc", badCrcMessage("bundle-manifest.json"));
    std::string why;
    std::string_view view(*data);
    if (view.substr(0, 3) == "\xEF\xBB\xBF") view.remove_prefix(3);
    const auto man = parseJson(view, &why);
    if (!man) throw EvidenceError(kExitValidation, "evidence.validation.manifest", manifestError(name, why));
    Listed out;
    out.man = *man;
    try {
        for (const auto& r : pyIter(pyItem(*man, "files"))) {
            const Json& path = pyItem(r, "path");
            hashable(path);
            const std::string key = dumps(path, Form::Compact);
            bool found = false;
            for (auto& [p, row] : out.rows)
                if (dumps(p, Form::Compact) == key) {
                    row = r;
                    found = true;
                }
            if (!found) out.rows.emplace_back(path, r);
        }
        if (!pyEqual(man->isObject() ? (*man)["schema"] : Json(), Json(kBundleSchema))) raise("ValueError", "schema");
    } catch (const PyError& e) {
        throw EvidenceError(kExitValidation, "evidence.validation.manifest", manifestError(name, e.text));
    }
    return out;
}

Json mismatch(const Json& path, const char* reason) {
    Json m = Json::object();
    m["path"] = path;
    m["reason"] = Json(reason);
    return m;
}

Json verifyArchive(const ZipArchive& z, const std::string& name) {
    const Listed l = readManifest(z, name);
    Json bad = Json::array();
    std::vector<std::string> names;
    for (const auto& e : z.entries) names.push_back(e.first);
    auto listedHas = [&](const std::string& n) {
        for (const auto& [p, r] : l.rows)
            if (p.isString() && p.asString() == n) return true;
        return false;
    };
    for (const auto& n : names)
        if (n != "bundle-manifest.json" && !listedHas(n)) bad.push(mismatch(Json(n), "unlisted"));
    for (const auto& [p, r] : l.rows) {
        const std::string* data = p.isString() ? z.find(p.asString()) : nullptr;
        if (!data) {
            bad.push(mismatch(p, "missing"));
            continue;
        }
        bool crc = true;
        z.find(p.asString(), &crc);
        if (!crc) throw EvidenceError(kExitInternal, "evidence.internal.crc", badCrcMessage(p.asString()));
        if (!pyEqual(Json(static_cast<std::int64_t>(data->size())), r["size"])) bad.push(mismatch(p, "size"));
        else if (!pyEqual(Json(sha256(*data)), r["sha256"])) bad.push(mismatch(p, "sha256"));
    }
    std::vector<Json> rows;
    for (const auto& pr : l.rows) rows.push_back(pr.second);
    for (const char* part : {"content", "environment"})
        if (!pyEqual(Json(partRoot(rows, part)), l.man[std::string(part) + "_root"]))
            bad.push(mismatch(Json(std::string(part) + "_root"), "root"));
    Json r = Json::object();
    r["schema"] = Json(kVerifySchema);
    r["outcome"] = Json(bad.asArray().empty() ? "verified" : "bundle_mismatch");
    r["files"] = Json(static_cast<std::int64_t>(l.rows.size()));
    r["content_root"] = l.man["content_root"];
    r["mismatches"] = bad;
    return r;
}

// field_diff: dotted names of the leaves that differ.
void fieldDiff(const Json& a, const Json& b, const std::string& at, std::vector<std::string>& out) {
    if (a.isObject() && b.isObject()) {
        std::set<std::string> keys;
        for (const auto& kv : a.asObject()) keys.insert(kv.first);
        for (const auto& kv : b.asObject()) keys.insert(kv.first);
        for (const auto& k : keys) {
            const std::string name = at.empty() ? k : at + "." + k;
            if (a.contains(k) != b.contains(k)) out.push_back(name);
            else fieldDiff(a[k], b[k], name, out);
        }
        return;
    }
    if (a.isArray() && b.isArray() && a.asArray().size() == b.asArray().size()) {
        for (std::size_t i = 0; i < a.asArray().size(); ++i)
            fieldDiff(a.asArray()[i], b.asArray()[i], at + "[" + std::to_string(i) + "]", out);
        return;
    }
    if (!pyEqual(a, b)) out.push_back(at.empty() ? "." : at);
}

// bytes.splitlines() (\n, \r, \r\n only) and bytes.strip() (ASCII whitespace).
std::vector<std::string> byteLines(const std::string& s) {
    std::vector<std::string> out;
    std::string cur;
    for (std::size_t i = 0; i < s.size(); ++i) {
        if (s[i] == '\n' || s[i] == '\r') {
            out.push_back(cur);
            cur.clear();
            if (s[i] == '\r' && i + 1 < s.size() && s[i + 1] == '\n') ++i;
        } else {
            cur.push_back(s[i]);
        }
    }
    if (!cur.empty()) out.push_back(cur);
    return out;
}

bool blankBytes(const std::string& s) {
    for (char c : s)
        if (!(c == ' ' || (c >= '\t' && c <= '\r'))) return false;
    return true;
}

Json envFields(const std::string& name, const std::string& a, const std::string& b) {
    std::vector<std::string> fields;
    auto bytesOnly = [] {
        Json f = Json::array();
        f.push(Json("bytes"));
        return f;
    };
    if (endsWith(name, ".json")) {
        const auto ja = loadsBytes(a);
        const auto jb = ja ? loadsBytes(b) : std::nullopt;
        if (!ja || !jb) return bytesOnly();
        fieldDiff(*ja, *jb, "", fields);
    } else if (endsWith(name, ".jsonl")) {
        Json la = Json::array(), lb = Json::array();
        for (auto* side : {&a, &b})
            for (const auto& ln : byteLines(*side)) {
                if (blankBytes(ln)) continue;
                const auto v = loadsBytes(ln);
                if (!v) return bytesOnly();
                (side == &a ? la : lb).push(*v);
            }
        fieldDiff(la, lb, "", fields);
    } else {
        return bytesOnly();
    }
    if (fields.empty()) return bytesOnly();
    Json f = Json::array();
    for (const auto& s : fields) f.push(Json(s));
    return f;
}

struct Side {
    Json verify;
    std::map<std::string, std::string> entries;
    Json man;
};

Side bundleEntries(const fs::path& path) {
    const ZipArchive z = readArchive(path);
    Side s;
    s.verify = verifyArchive(z, bundleName(path));
    for (std::size_t i = 0; i < z.entries.size(); ++i) {
        const auto& [n, data] = z.entries[i];
        if (n == "bundle-manifest.json") continue;
        bool crc = true;
        const std::string* last = z.find(n, &crc);
        if (!crc) throw EvidenceError(kExitInternal, "evidence.internal.crc", badCrcMessage(n));
        s.entries[n] = *last;
    }
    s.man = *loadsBytes(*z.find("bundle-manifest.json"));
    return s;
}

}  // namespace

bool volatileString(const std::string& s) {
    if (search(s, isoAt) || search(s, absAt)) return true;
    return s.size() >= 2 && s[0] == '/' && ((s[1] >= 'A' && s[1] <= 'Z') || (s[1] >= 'a' && s[1] <= 'z'));
}

Json stripVolatile(const Json& v) {
    auto vol = [](const Json& x) { return x.isString() && volatileString(x.asString()); };
    if (v.isObject()) {
        Json o = Json::object();
        for (const auto& [k, x] : v.asObject())
            if (!kVolatileKeys.count(k) && !vol(x)) o[k] = stripVolatile(x);
        return o;
    }
    if (v.isArray()) {
        Json a = Json::array();
        for (const auto& x : v.asArray())
            if (!vol(x)) a.push(stripVolatile(x));
        return a;
    }
    if (v.type() == Json::Type::Double) {
        char buf[64];
        std::snprintf(buf, sizeof buf, "%.12g", v.asDouble());
        return Json(std::strtod(buf, nullptr));
    }
    return v;
}

std::string canonicalFile(const std::string& rel, const std::string& raw) {
    if (binaryName(rel)) return raw;
    if (!validUtf8(raw)) return raw;
    const std::string text = replaceAll(raw, "\r\n", "\n");
    try {
        if (endsWith(rel, ".json")) {
            if (auto v = parseJson(text)) return dumps(stripVolatile(*v), Form::PrettyUnicode) + "\n";
        } else if (endsWith(rel, ".jsonl")) {
            std::string out;
            bool ok = true;
            for (const auto& ln : splitLf(text)) {
                if (pyStrip(ln).empty()) continue;
                const auto v = parseJson(ln);
                if (!v) {
                    ok = false;
                    break;
                }
                out += dumps(stripVolatile(*v), Form::Compact) + "\n";
            }
            if (ok) return out;
        }
    } catch (const CanonError&) {
    }
    return sub(sub(text, isoAt, "<utc>"), absAt, "<path>");
}

Json bundleWrite(const fs::path& run, const fs::path& out) {
    std::error_code ec;
    const std::string runName = pathToUtf8(run.filename());
    if (!fs::is_directory(run, ec))
        throw EvidenceError(kExitIo, "evidence.io.run", "run folder " + runName + " missing or not a folder");
    const auto listed = [&] {
        try {
            return listAll(run);
        } catch (const EvidenceError& e) {  // MG-4089: an incomplete bundle is never written, and never replaces an earlier one
            const bool zip = fs::exists(out, ec), man = fs::exists(out.parent_path() / "bundle-manifest.json", ec);
            const std::string old = zip && man ? bundleName(out) + " and bundle-manifest.json there are from an earlier run and are unchanged"
                                    : zip      ? bundleName(out) + " there is from an earlier run and is unchanged"
                                    : man      ? std::string("bundle-manifest.json there is from an earlier run and is unchanged")
                                               : std::string();
            throw EvidenceError(e.exit, e.code, std::string(e.what()) + "; no bundle was written" + (old.empty() ? "" : "; " + old));
        }
    }();
    std::vector<std::string> files;
    for (const auto& f : listed) {
        if (!f.regular) continue;
        const std::string rel = relativeUtf8(f.path, run);
        if (rel == "bundle.zip" || rel == "bundle-manifest.json" || endsWith(pathToUtf8(f.path.filename()), ".tmp"))
            continue;
        files.push_back(rel);
    }
    std::sort(files.begin(), files.end());
    if (files.empty()) throw EvidenceError(kExitIo, "evidence.io.run", "run folder " + runName + " is empty");
    std::map<std::string, std::string> entries;
    Json whole = Json::array(), kept = Json::array();
    std::vector<std::string> logs;
    for (const auto& rel : files) {
        const std::string raw = readOrIo(run / pathFromUtf8(rel), rel);
        if (logLike(rel)) logs.push_back(raw);
        if (envFile(rel)) {
            entries["environment/raw/" + rel] = raw;
            whole.push(Json(rel));
            continue;
        }
        const std::string c = canonicalFile(rel, raw);
        entries["content/" + rel] = c;
        if (c != raw) {
            entries["environment/raw/" + rel] = raw;
            kept.push(Json(rel));
        }
    }
    Json env = Json::object();
    env["host"] = Json(hostName());
    env["python"] = Json();  // record identity: no Python takes part (MG-910 decision)
    env["whole"] = whole;
    env["raw_kept"] = kept;
    env["runtime"] = runtimeRecord(logs);
    entries["environment/environment.json"] = dumps(env, Form::Pretty);
    const Json rows = rowsOf(entries);
    Json man = Json::object();
    man["schema"] = Json(kBundleSchema);
    man["run_id"] = Json(runName);
    man["files"] = rows;
    man["content_root"] = Json(partRoot(rows.asArray(), "content"));
    man["environment_root"] = Json(partRoot(rows.asArray(), "environment"));
    const auto summary = readJson(run / "summary.json");  // MG-3811: which entries the run skipped, and why
    const bool partial = summary && coverage::has(*summary);
    if (partial) man["coverage"] = (*summary)["coverage"];
    entries["bundle-manifest.json"] = dumps(man, Form::Pretty);
    ZipEntries zipped;
    for (const auto& n : sortedNames(entries)) zipped.emplace_back(n, entries[n]);
    const auto zip = zipStore(zipped);
    killPoint("bundle:mid");  // MG-950: evidence.py:625 fires it while zipping, before the zip's atomic write
    if (!zip) throw EvidenceError(kExitIo, "evidence.io.zip64", "bundle of " + runName + " would need zip64");
    if (!atomicWrite(out, *zip) || !atomicWrite(out.parent_path() / "bundle-manifest.json", entries["bundle-manifest.json"]))
        throw EvidenceError(kExitIo, "evidence.io.write", "cannot write bundle " + bundleName(out));
    Json r = Json::object();
    r["schema"] = Json(kBundleSchema);
    r["outcome"] = Json("bundled");
    r["run_id"] = Json(runName);
    r["files"] = Json(static_cast<std::int64_t>(rows.asArray().size()));
    r["content_root"] = man["content_root"];
    r["environment_root"] = man["environment_root"];
    if (partial) r["coverage"] = man["coverage"];
    return r;
}

Json bundleVerify(const fs::path& zip) { return verifyArchive(readArchive(zip), bundleName(zip)); }

BundleContent bundleVerifyBytes(const std::string& bytes) {
    BundleContent out;
    const auto [archive, zipError] = zipRead(bytes);
    if (!archive) {
        out.error = zipError.message;
        return out;
    }
    Listed list;
    try {
        list = readManifest(*archive, "bundle.zip");
    } catch (const EvidenceError& e) {
        out.error = e.what();
        return out;
    }
    out.manifest = *archive->find("bundle-manifest.json");
    std::set<std::string> listed;
    std::vector<Json> rows;
    for (const auto& [path, row] : list.rows) {
        rows.push_back(row);
        const std::string name = path.asString();
        listed.insert(name);
        if (hasSealedName(name)) {
            ++out.skipped;
            continue;
        }
        bool goodCrc = true;
        const std::string* data = archive->find(name, &goodCrc);
        if (!data) {
            out.mismatches.push_back({name, "missing"});
            continue;
        }
        ++out.files;
        if (!goodCrc) out.mismatches.push_back({name, "damaged (check sum of the archive)"});
        else if (!pyEqual(Json(static_cast<std::int64_t>(data->size())), row["size"])) out.mismatches.push_back({name, "size"});
        else if (!pyEqual(Json(sha256(*data)), row["sha256"])) out.mismatches.push_back({name, "sha256"});
    }
    for (const auto& entry : archive->entries) {
        const std::string& name = entry.first;
        if (name == "bundle-manifest.json" || listed.count(name)) continue;
        if (hasSealedName(name)) ++out.skipped;
        else out.mismatches.push_back({name, "unlisted"});
    }
    for (const std::string part : {"content", "environment"})
        if (!pyEqual(Json(partRoot(rows, part)), list.man[part + "_root"])) out.mismatches.push_back({part + "_root", "root"});
    return out;
}

std::map<std::string, std::string> openBundle(const fs::path& zip) {
    const ZipArchive z = readArchive(zip);
    std::map<std::string, std::string> out;
    for (std::size_t i = 0; i < z.entries.size(); ++i) {
        if (!z.crcOk[i]) {
            bool lastOk = true;
            z.find(z.entries[i].first, &lastOk);
            // zipfile reads each name once (its last entry); only that entry's CRC matters
            if (!lastOk)
                throw EvidenceError(kExitIo, "evidence.io.bundle",
                                    "cannot read bundle " + bundleName(zip) + ": " + badCrcMessage(z.entries[i].first));
        }
        out[z.entries[i].first] = *z.find(z.entries[i].first);
    }
    return out;
}

Json compareReport(const fs::path& reference, const fs::path& candidate) {
    const Side r = bundleEntries(reference), c = bundleEntries(candidate);
    Json doc = Json::object();
    auto sideDoc = [](const fs::path& p, const Json& man) {
        Json s = Json::object();
        s["bundle"] = Json(bundleName(p));
        s["content_root"] = man.isObject() ? man["content_root"] : Json();
        return s;
    };
    doc["reference"] = sideDoc(reference, r.man);
    doc["candidate"] = sideDoc(candidate, c.man);
    Json content = Json::array(), environment = Json::array(), invalid = Json::array();
    const std::pair<const char*, const Json*> sides[] = {{"reference", &r.verify}, {"candidate", &c.verify}};
    for (const auto& [side, v] : sides) {
        if ((*v)["outcome"].asString() != "verified") {
            Json i = Json::object();
            i["bundle"] = Json(side);
            i["mismatches"] = (*v)["mismatches"];
            invalid.push(i);
        }
    }
    std::string outcome;
    if (!invalid.asArray().empty()) {
        outcome = "invalid_bundle";
    } else {
        std::set<std::string> names;
        for (const auto& kv : r.entries) names.insert(kv.first);
        for (const auto& kv : c.entries) names.insert(kv.first);
        for (const auto& name : names) {
            const auto ia = r.entries.find(name), ib = c.entries.find(name);
            const bool ha = ia != r.entries.end(), hb = ib != c.entries.end();
            if (ha && hb && ia->second == ib->second) continue;
            const auto slash = name.find('/');
            if (slash == std::string::npos)
                throw EvidenceError(kExitInternal, "evidence.internal.entry_name", "IndexError: list index out of range");
            const std::string rel = name.substr(slash + 1);
            if (startsWith(name, "content/")) {
                Json d = Json::object();
                d["path"] = Json(rel);
                if (!ha || !hb) {
                    d["kind"] = Json(!ha ? "missing_in_reference" : "missing_in_candidate");
                } else {
                    const std::string &a = ia->second, &b = ib->second;
                    std::size_t k = 0;
                    const std::size_t n = std::min(a.size(), b.size());
                    while (k < n && a[k] == b[k]) ++k;
                    d["kind"] = Json("bytes");
                    d["offset"] = Json(static_cast<std::int64_t>(k));
                }
                content.push(d);
            } else {
                Json d = Json::object();
                d["path"] = Json(rel);
                if (!ha || !hb) {
                    Json f = Json::array();
                    f.push(Json("missing"));
                    d["fields"] = f;
                } else {
                    d["fields"] = envFields(name, ia->second, ib->second);
                }
                environment.push(d);
            }
        }
        const bool same = pyEqual(doc["reference"]["content_root"], doc["candidate"]["content_root"]) &&
                          content.asArray().empty();
        outcome = same ? "identical" : "content_differs";
    }
    doc["content_differences"] = content;
    doc["environment_differences"] = environment;
    doc["invalid"] = invalid;
    doc["outcome"] = Json(outcome);
    doc["schema"] = Json(kCleanroomSchema);
    doc["failed_step"] = Json();
    doc["mode"] = Json("compare");
    doc["commit"] = Json();
    doc["steps"] = Json::array();
    doc["worktree"] = Json();
    doc["worktree_removed"] = Json();
    doc["main_checkout"] = Json();
    return doc;
}

std::string cleanroomMd(const Json& doc) {
    auto sideRoot = [&](const char* k) {
        const Json& s = doc[k];
        return pyStr(pyTruthy(s) && s.isObject() ? s["content_root"] : Json());
    };
    std::vector<std::string> lines = {"# Clean-room report (" + pyStr(doc["mode"]) + ")", "",
                                      "- Outcome: **" + pyStr(doc["outcome"]) + "**",
                                      "- Commit: " + (pyTruthy(doc["commit"]) ? pyStr(doc["commit"]) : std::string("n/a")),
                                      "- Reference content root: " + sideRoot("reference"),
                                      "- Candidate content root: " + sideRoot("candidate")};
    if (pyTruthy(doc["failed_step"])) lines.push_back("- Failed step: " + pyStr(doc["failed_step"]));
    if (pyTruthy(doc["main_checkout"]))
        lines.push_back("- Main checkout unchanged: " + pyStr(doc["main_checkout"]["unchanged"]) +
                        "; worktree removed: " + pyStr(doc["worktree_removed"]));
    if (doc.contains("worktree_kept"))
        for (const auto& l : doc["worktree_kept"].asArray()) lines.push_back("- Worktree kept: " + pyStr(l));
    lines.insert(lines.end(), {"", "## Content differences", ""});
    const auto& cd = doc["content_differences"].asArray();
    for (const auto& d : cd)
        lines.push_back("- " + pyStr(d["path"]) + ": " + pyStr(d["kind"]) +
                        (d.contains("offset") ? " at offset " + pyStr(d["offset"]) : std::string()));
    if (cd.empty()) lines.push_back("- none");
    lines.insert(lines.end(), {"", "## Environment differences", ""});
    const auto& ed = doc["environment_differences"].asArray();
    for (const auto& d : ed) {
        std::string f;
        for (const auto& x : d["fields"].asArray()) f += (f.empty() ? "" : ", ") + pyStr(x);
        lines.push_back("- " + pyStr(d["path"]) + ": " + f);
    }
    if (ed.empty()) lines.push_back("- none");
    for (const auto& inv : doc["invalid"].asArray()) {
        std::string m;
        for (const auto& x : inv["mismatches"].asArray())
            m += (m.empty() ? "" : ", ") + pyStr(x["path"]) + " (" + pyStr(x["reason"]) + ")";
        lines.push_back("- invalid " + pyStr(inv["bundle"]) + " bundle: " + m);
    }
    std::string out;
    for (std::size_t i = 0; i < lines.size(); ++i) out += (i ? "\n" : "") + lines[i];
    return out + "\n";
}

}  // namespace mgevidence
