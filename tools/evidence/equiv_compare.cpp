// See equiv_compare.h. Files of a run folder (classes D, S, P): result.json, raw.json, the input hashes of
// manifest.json (`inputs` and every top-level key ending in `_sha256`), songs/index.csv and the song files it lists.
// Class I: every other file (intermediates), refusing a folder that holds a statistic.
#include "equiv_compare.h"

#include "canonjson.h"
#include "cli.h"
#include "refusals.h"

#include <algorithm>
#include <cmath>
#include <map>
#include <optional>

namespace mgevidence {

namespace {

enum class Verdict { Identical = 0, WithinTolerance = 1, NotReproduced = 2, Different = 3 };

const char* verdictName(Verdict v) {
    switch (v) {
        case Verdict::Identical: return "identical";
        case Verdict::WithinTolerance: return "within_tolerance";
        case Verdict::NotReproduced: return "not_reproduced";
        case Verdict::Different: return "different";
    }
    return "different";
}

constexpr double kRatioTol = 1e-9;
constexpr double kLogExpTol = 1e-7;
constexpr double kStatisticFactor = 10.0;

const std::set<std::string> kStatisticKeys = {"estimate", "interval", "lo", "hi", "p", "p_raw", "hl", "mde"};
const std::set<std::string> kClassIForbidden = {"p", "p_raw", "interval", "estimate", "outcome", "holm_p"};
// manifest.json keys compared besides every top-level `*_sha256` (the runner's manifest(): inputs and identity of the
// run, condition 9: names taken from real run folders, tests/evidence/equiv/real/).
const std::set<std::string> kManifestKeys = {"seeds", "outcome", "exit_code", "raw_tables"};
const std::set<std::string> kAllowedCauses = {"library_unspecified", "toolchain_version", "input_drift"};

std::string lower(std::string s) {
    for (char& c : s)
        if (c >= 'A' && c <= 'Z') c = static_cast<char>(c - 'A' + 'a');
    return s;
}

bool has(const std::string& hay, const char* needle) { return hay.find(needle) != std::string::npos; }

// research D1-D2: the tolerance of a float pair at a field whose last object key is `key` (0: exact).
double tolerance(const std::string& key, double a, double b) {
    const std::string k = lower(key);
    const bool logExp = has(k, "log") || has(k, "exp") || has(k, "entropy") || has(k, "information") ||
                        has(k, "tension") || has(k, "fit");
    const bool ratio = has(k, "corr") || has(k, "rate") || has(k, "ratio") || (a >= 0 && a <= 1 && b >= 0 && b <= 1);
    if (kStatisticKeys.count(k)) return (logExp ? kLogExpTol : kRatioTol) * kStatisticFactor;
    if (logExp) return kLogExpTol;
    if (ratio) return kRatioTol;
    return 0.0;
}

bool plainKey(const std::string& k) {
    if (k.empty()) return false;
    for (char c : k)
        if (!((c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') || (c >= '0' && c <= '9') || c == '_' || c == '-'))
            return false;
    return true;
}

std::string childPath(const std::string& parent, const std::string& key) {
    if (plainKey(key)) return parent + "." + key;
    return parent + "[" + dumps(mg::Json(key), Form::Compact) + "]";
}

struct Diff {
    std::string path;
    mg::Json oldValue, newValue;
    std::string cause;
};

struct FileResult {
    Verdict verdict = Verdict::Identical;
    std::int64_t fields = 0;
    std::optional<Diff> first;
};

const mg::Json kAbsent("<absent>");
const mg::Json kPresent("<present>");

class Comparer {
public:
    Comparer(const std::set<std::string>& excluded, std::map<std::pair<std::string, std::string>, std::string> causes,
             std::vector<std::string> oldPrefixes, std::vector<std::string> newPrefixes)
        : excluded_(excluded), causes_(std::move(causes)), oldPrefixes_(std::move(oldPrefixes)),
          newPrefixes_(std::move(newPrefixes)) {}

    void record(const std::string& file, Verdict v, const std::string& path, const mg::Json& a, const mg::Json& b,
                std::string cause) {
        FileResult& fr = files_[file];
        ++fr.fields;
        if (v == Verdict::Different) {
            if (auto it = causes_.find({file, path}); it != causes_.end()) {
                v = Verdict::NotReproduced;
                cause = it->second;
            }
        }
        ++counts_[static_cast<int>(v)];
        if (v != Verdict::Identical && !fr.first) fr.first = Diff{path, a, b, cause};
        if (static_cast<int>(v) > static_cast<int>(fr.verdict)) fr.verdict = v;
    }

    void walk(const std::string& file, const mg::Json& a, const mg::Json& b, const std::string& path,
              const std::string& lastKey) {
        using T = mg::Json::Type;
        if (a.type() != b.type()) {
            record(file, Verdict::Different, path, a, b, "type");
            return;
        }
        switch (a.type()) {
            case T::Object: {
                const auto& oa = a.asObject();
                const auto& ob = b.asObject();
                std::set<std::string> keys;
                for (const auto& [k, v] : oa) keys.insert(k);
                for (const auto& [k, v] : ob) keys.insert(k);
                for (const auto& k : keys) {
                    if (excluded_.count(k)) {
                        seen_.insert(k);
                        continue;
                    }
                    const auto ia = oa.find(k);
                    const auto ib = ob.find(k);
                    const std::string p = childPath(path, k);
                    if (ia == oa.end()) record(file, Verdict::Different, p, kAbsent, ib->second, "missing");
                    else if (ib == ob.end()) record(file, Verdict::Different, p, ia->second, kAbsent, "missing");
                    else walk(file, ia->second, ib->second, p, k);
                }
                if (keys.empty()) record(file, Verdict::Identical, path, a, b, "");
                return;
            }
            case T::Array: {
                const auto& xa = a.asArray();
                const auto& xb = b.asArray();
                const std::size_t n = std::max(xa.size(), xb.size());
                for (std::size_t i = 0; i < n; ++i) {
                    const std::string p = path + "[" + std::to_string(i) + "]";
                    if (i >= xa.size()) record(file, Verdict::Different, p, kAbsent, xb[i], "missing");
                    else if (i >= xb.size()) record(file, Verdict::Different, p, xa[i], kAbsent, "missing");
                    else walk(file, xa[i], xb[i], p, lastKey);
                }
                if (n == 0) record(file, Verdict::Identical, path, a, b, "");
                return;
            }
            case T::Double: {
                const double x = a.asDouble(), y = b.asDouble();
                if (pyFloatRepr(x) == pyFloatRepr(y)) {
                    record(file, Verdict::Identical, path, a, b, "");
                    return;
                }
                const double tol = tolerance(lastKey, x, y);
                if (tol > 0 && std::fabs(x - y) <= tol) record(file, Verdict::WithinTolerance, path, a, b, "float_order");
                else record(file, Verdict::Different, path, a, b, "unexplained");
                return;
            }
            case T::String: {
                const std::string sa = normalise(a.asString(), oldPrefixes_);
                const std::string sb = normalise(b.asString(), newPrefixes_);
                if (sa == sb) record(file, Verdict::Identical, path, mg::Json(sa), mg::Json(sb), "");
                else record(file, Verdict::Different, path, mg::Json(sa), mg::Json(sb), "unexplained");
                return;
            }
            default:
                if (a == b) record(file, Verdict::Identical, path, a, b, "");
                else record(file, Verdict::Different, path, a, b, "unexplained");
                return;
        }
    }

    void missingFile(const std::string& file, bool oldHas) {
        record(file, Verdict::Different, "$", oldHas ? kPresent : kAbsent, oldHas ? kAbsent : kPresent, "missing");
    }

    const std::map<std::string, FileResult>& files() const { return files_; }
    const std::int64_t* counts() const { return counts_; }
    const std::set<std::string>& seen() const { return seen_; }

private:
    static std::string normalise(std::string s, const std::vector<std::string>& prefixes) {
        for (const auto& p : prefixes) {
            if (p.empty()) continue;
            std::size_t pos = 0;
            while ((pos = s.find(p, pos)) != std::string::npos) {
                s.replace(pos, p.size(), "<run>");
                pos += 5;
            }
        }
        return s;
    }

    const std::set<std::string>& excluded_;
    std::map<std::pair<std::string, std::string>, std::string> causes_;
    std::vector<std::string> oldPrefixes_, newPrefixes_;
    std::map<std::string, FileResult> files_;
    std::int64_t counts_[4] = {0, 0, 0, 0};
    std::set<std::string> seen_;
};

std::optional<mg::Json> loadJson(const fs::path& p, std::string* why) {
    const auto bytes = readBytes(p);
    if (!bytes) {
        if (why) *why = "cannot read";
        return std::nullopt;
    }
    return parseJson(*bytes, why);
}

bool isFile(const fs::path& p) {
    std::error_code ec;
    return fs::is_regular_file(p, ec);
}

std::vector<std::string> textLines(const std::string& bytes) {
    std::vector<std::string> lines;
    const std::string t = crlfToLf(bytes);
    std::size_t start = 0;
    while (start < t.size()) {
        const std::size_t nl = t.find('\n', start);
        if (nl == std::string::npos) {
            lines.push_back(t.substr(start));
            break;
        }
        lines.push_back(t.substr(start, nl - start));
        start = nl + 1;
    }
    return lines;
}

// The first CSV field of a line (Python csv quoting: "a""b" -> a"b).
std::string firstCsvField(const std::string& line) {
    if (line.empty() || line[0] != '"') return line.substr(0, line.find(','));
    std::string out;
    for (std::size_t i = 1; i < line.size(); ++i) {
        if (line[i] == '"') {
            if (i + 1 < line.size() && line[i + 1] == '"') {
                out.push_back('"');
                ++i;
            } else {
                break;
            }
        } else {
            out.push_back(line[i]);
        }
    }
    return out;
}

bool safeRelative(const std::string& rel) {
    if (rel.empty() || rel[0] == '/' || rel[0] == '\\' || rel.find(':') != std::string::npos) return false;
    for (const auto& part : pathFromUtf8(rel))
        if (pathToUtf8(part) == ".." || refusedComponent(pathToUtf8(part))) return false;
    return true;
}

void collectFiles(const fs::path& dir, const fs::path& base, std::set<std::string>& out) {
    std::error_code ec;
    for (fs::directory_iterator it(dir, ec), end; !ec && it != end; it.increment(ec)) {
        const std::string name = pathToUtf8(it->path().filename());
        if (refusedComponent(name)) continue;  // never descend into a refused location
        if (it->is_directory(ec)) collectFiles(it->path(), base, out);
        else if (it->is_regular_file(ec)) out.insert(relativeUtf8(it->path(), base));
    }
}

bool hasForbiddenKey(const mg::Json& v) {
    if (v.isObject()) {
        for (const auto& [k, x] : v.asObject())
            if (kClassIForbidden.count(k) || hasForbiddenKey(x)) return true;
    } else if (v.isArray()) {
        for (const auto& x : v.asArray())
            if (hasForbiddenKey(x)) return true;
    }
    return false;
}

std::map<std::pair<std::string, std::string>, std::string> loadCauses(const fs::path& file) {
    std::map<std::pair<std::string, std::string>, std::string> out;
    if (file.empty()) return out;
    std::string why;
    const auto v = loadJson(file, &why);
    auto bad = [&](const std::string& m) {
        return EvidenceError(kExitValidation, "evidence.validation.causes", pathToUtf8(file) + ": " + m);
    };
    if (!v) throw bad(why);
    if (!v->isObject() || (*v)["schema"].asString() != "mg.evidence.equiv.causes/1" || !(*v)["causes"].isArray())
        throw bad("expected {schema: mg.evidence.equiv.causes/1, causes: [...]}");
    for (const auto& c : (*v)["causes"].asArray()) {
        if (!c.isObject() || !c["file"].isString() || !c["path"].isString() || !c["cause"].isString())
            throw bad("each cause needs string file, path and cause");
        if (!kAllowedCauses.count(c["cause"].asString()))
            throw bad("cause " + c["cause"].asString() +
                      " is not one of library_unspecified, toolchain_version, input_drift (float_order is assigned by the tool)");
        out[{c["file"].asString(), c["path"].asString()}] = c["cause"].asString();
    }
    return out;
}

std::vector<std::string> prefixesOf(const fs::path& dir) {
    std::error_code ec;
    fs::path a = fs::absolute(dir, ec).lexically_normal();
    std::string g = pathToUtf8(a);
    while (!g.empty() && g.back() == '/') g.pop_back();
    std::string native = g;
    std::replace(native.begin(), native.end(), '/', '\\');
    if (native == g) return {g};
    return {g, native};
}

mg::Json diffJson(const std::string& file, const Diff& d) {
    mg::JsonObject o;
    o["file"] = file;
    o["path"] = d.path;
    o["old"] = d.oldValue;
    o["new"] = d.newValue;
    o["cause"] = d.cause;
    return mg::Json(std::move(o));
}

}  // namespace

const std::set<std::string>& defaultExclusions() {
    static const std::set<std::string> names = {"started_utc", "ended_utc", "utc",     "timestamp", "duration_s",
                                                "duration_ms", "elapsed_s", "elapsed_ms", "host",   "hostname",
                                                "pid",         "cwd",       "run_id",  "run_utc"};
    return names;
}

mg::Json compareRunFolders(const fs::path& oldDir, const fs::path& newDir, const std::string& oldLabel,
                           const std::string& newLabel, const CompareOptions& opt) {
    const fs::path root = opt.root.empty() ? fs::current_path() : opt.root;
    for (const auto& [dir, pos] : {std::pair{oldDir, std::string("argument 1 (A)")}, std::pair{newDir, std::string("argument 2 (B)")}})
        if (auto r = refusedPath(dir, root, pos)) throw EvidenceError(kExitRefused, r->code, r->message);
    if (!opt.causesFile.empty())
        if (auto r = refusedPath(opt.causesFile, root, "--causes")) throw EvidenceError(kExitRefused, r->code, r->message);
    if (opt.inputClass != "D" && opt.inputClass != "S" && opt.inputClass != "P" && opt.inputClass != "I")
        throw EvidenceError(kExitUsage, "evidence.usage.class", "--class takes D, S, P or I");
    for (const auto& [dir, label] : {std::pair{oldDir, oldLabel}, std::pair{newDir, newLabel}}) {
        std::error_code ec;
        if (!fs::is_directory(dir, ec))
            throw EvidenceError(kExitIo, "evidence.io.missing_folder", "run folder " + label + " does not exist");
    }
    std::set<std::string> excluded = defaultExclusions();
    excluded.insert(opt.exclude.begin(), opt.exclude.end());
    Comparer cmp(excluded, loadCauses(opt.causesFile), prefixesOf(oldDir), prefixesOf(newDir));

    auto compareJsonFile = [&](const std::string& rel, bool manifestOnly) {
        const fs::path pa = oldDir / pathFromUtf8(rel), pb = newDir / pathFromUtf8(rel);
        const bool ha = isFile(pa), hb = isFile(pb);
        if (!ha && !hb) return;
        if (ha != hb) {
            cmp.missingFile(rel, ha);
            return;
        }
        std::string wa, wb;
        auto ja = loadJson(pa, &wa), jb = loadJson(pb, &wb);
        if (!ja || !jb) {
            if (!ja && !jb) {
                const auto ba = readBytes(pa), bb = readBytes(pb);
                const bool same = ba && bb && *ba == *bb;
                cmp.record(rel, same ? Verdict::Identical : Verdict::Different, "$",
                           mg::Json(ba ? sha256(*ba) : std::string()), mg::Json(bb ? sha256(*bb) : std::string()),
                           same ? "" : "parse");
            } else {
                cmp.record(rel, Verdict::Different, "$", mg::Json(ja ? "<json>" : "<not json: " + wa + ">"),
                           mg::Json(jb ? "<json>" : "<not json: " + wb + ">"), "parse");
            }
            return;
        }
        if (manifestOnly) {
            auto filter = [&](const mg::Json& m) {
                mg::JsonObject o;
                if (!m.isObject()) return mg::Json(std::move(o));
                for (const auto& [k, v] : m.asObject()) {
                    const bool hash = k.size() > 7 && k.compare(k.size() - 7, 7, "_sha256") == 0;
                    if (hash || kManifestKeys.count(k)) o[k] = v;
                }
                return mg::Json(std::move(o));
            };
            ja = filter(*ja);
            jb = filter(*jb);
        }
        cmp.walk(rel, *ja, *jb, "$", "");
    };

    if (opt.inputClass == "I") {
        std::set<std::string> fa, fb, all;
        collectFiles(oldDir, oldDir, fa);
        collectFiles(newDir, newDir, fb);
        all.insert(fa.begin(), fa.end());
        all.insert(fb.begin(), fb.end());
        for (const auto& rel : all) {
            if (rel == "result.json" || rel == "raw.json")
                throw EvidenceError(kExitRefused, "evidence.refused.class_i_statistic",
                                    "class I compares intermediates only; a folder holds " + rel);
        }
        for (const auto& rel : all) {
            if (rel == "result.md") continue;
            const bool json = rel.size() > 5 && rel.compare(rel.size() - 5, 5, ".json") == 0;
            if (json) {
                for (const auto& dir : {oldDir, newDir}) {
                    std::string why;
                    const auto v = isFile(dir / pathFromUtf8(rel)) ? loadJson(dir / pathFromUtf8(rel), &why) : std::nullopt;
                    if (v && hasForbiddenKey(*v))
                        throw EvidenceError(kExitRefused, "evidence.refused.class_i_statistic",
                                            "class I never compares a statistic; " + rel +
                                                " holds a field named p, p_raw, interval, estimate, outcome or holm_p");
                }
                compareJsonFile(rel, false);
            } else {
                const bool ha = fa.count(rel) > 0, hb = fb.count(rel) > 0;
                if (ha != hb) {
                    cmp.missingFile(rel, ha);
                    continue;
                }
                const auto sa = fileSha256(oldDir / pathFromUtf8(rel)), sb = fileSha256(newDir / pathFromUtf8(rel));
                cmp.record(rel, sa == sb ? Verdict::Identical : Verdict::Different, "$", mg::Json(sa.value_or("")),
                           mg::Json(sb.value_or("")), sa == sb ? "" : "unexplained");
            }
        }
    } else {
        compareJsonFile("result.json", false);
        compareJsonFile("raw.json", false);
        compareJsonFile("manifest.json", true);
        // songs/index.csv as text lines, then every song file it lists by sha256
        const std::string idx = "songs/index.csv";
        const auto ba = readBytes(oldDir / "songs" / "index.csv"), bb = readBytes(newDir / "songs" / "index.csv");
        if (ba || bb) {
            if (!ba || !bb) {
                cmp.missingFile(idx, ba.has_value());
            } else {
                mg::JsonArray la, lb;
                for (auto& l : textLines(*ba)) la.emplace_back(l);
                for (auto& l : textLines(*bb)) lb.emplace_back(l);
                cmp.walk(idx, mg::Json(la), mg::Json(lb), "$", "");
            }
            std::set<std::string> listed;
            for (const auto* bytes : {&ba, &bb}) {
                if (!*bytes) continue;
                const auto lines = textLines(**bytes);
                for (std::size_t i = 1; i < lines.size(); ++i) {  // line 0 is the header
                    const std::string f = firstCsvField(lines[i]);
                    if (!f.empty()) listed.insert(f);
                }
            }
            for (const auto& f : listed) {
                const std::string rel = "songs/" + f;
                if (!safeRelative(f)) {
                    cmp.record(rel, Verdict::Different, "$", mg::Json("<unsafe path>"), mg::Json("<unsafe path>"), "parse");
                    continue;
                }
                const fs::path pa = oldDir / "songs" / pathFromUtf8(f), pb = newDir / "songs" / pathFromUtf8(f);
                const bool ha = isFile(pa), hb = isFile(pb);
                if (!ha && !hb) continue;
                if (ha != hb) {
                    cmp.missingFile(rel, ha);
                    continue;
                }
                const auto sa = fileSha256(pa), sb = fileSha256(pb);
                cmp.record(rel, sa == sb ? Verdict::Identical : Verdict::Different, "$", mg::Json(sa.value_or("")),
                           mg::Json(sb.value_or("")), sa == sb ? "" : "unexplained");
            }
        }
    }

    // assemble
    Verdict overall = Verdict::Identical;
    mg::JsonArray files;
    mg::Json first;  // null
    for (const auto& [rel, fr] : cmp.files()) {
        mg::JsonObject f;
        f["path"] = rel;
        f["verdict"] = verdictName(fr.verdict);
        f["fields_compared"] = fr.fields;
        f["first_difference"] = fr.first ? diffJson(rel, *fr.first) : mg::Json();
        if (static_cast<int>(fr.verdict) > static_cast<int>(overall)) overall = fr.verdict;
        if (fr.first && first.isNull()) first = diffJson(rel, *fr.first);
        files.emplace_back(std::move(f));
    }
    mg::JsonObject counts;
    for (int v = 0; v < 4; ++v) counts[verdictName(static_cast<Verdict>(v))] = cmp.counts()[v];
    mg::JsonArray excludedSeen;
    for (const auto& k : cmp.seen()) excludedSeen.emplace_back(k);
    mg::JsonObject folders;
    folders["old"] = oldLabel;
    folders["new"] = newLabel;
    mg::JsonObject tol;
    tol["ratio"] = kRatioTol;
    tol["log_exp"] = kLogExpTol;
    tol["statistic_factor"] = static_cast<std::int64_t>(kStatisticFactor);
    mg::JsonObject r;
    r["schema"] = "mg.evidence.equiv.compare/1";
    r["class"] = opt.inputClass;
    r["folders"] = mg::Json(std::move(folders));
    r["verdict"] = verdictName(overall);
    r["counts"] = mg::Json(std::move(counts));
    r["files"] = mg::Json(std::move(files));
    r["first_difference"] = first;
    r["excluded"] = mg::Json(std::move(excludedSeen));
    r["tolerances"] = mg::Json(std::move(tol));
    return mg::Json(std::move(r));
}

}  // namespace mgevidence
