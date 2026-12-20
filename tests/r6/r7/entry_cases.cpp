// MG-978/MG-979: see entry_cases.h.
#include "entry_cases.h"

#include "files.h"
#include "subprocess.h"

#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <set>
#include <system_error>

namespace r7e {

namespace {

std::optional<std::string> option(int argc, char** argv, const std::string& name) {
    for (int i = 1; i + 1 < argc; ++i)
        if (name == argv[i]) return std::string(argv[i + 1]);
    return std::nullopt;
}

std::string replaceAll(std::string s, const std::string& from, const std::string& to) {
    if (from.empty()) return s;
    std::size_t at = 0;
    while ((at = s.find(from, at)) != std::string::npos) {
        s.replace(at, from.size(), to);
        at += to.size();
    }
    return s;
}

std::string tail(const std::string& s, std::size_t n) { return s.size() <= n ? s : s.substr(s.size() - n); }

std::string callPath(int call) {
    char buf[32];
    std::snprintf(buf, sizeof buf, "recorded/call-%04d.json", call);
    return buf;
}

bool textual(const std::string& name) {
    for (const char* ext : {".json", ".jsonl", ".mgl", ".txt", ".md", ".csv"}) {
        const std::string e(ext);
        if (name.size() >= e.size() && name.compare(name.size() - e.size(), e.size(), e) == 0) return true;
    }
    return false;
}

void copyTree(const fs::path& from, const fs::path& to) {
    std::error_code ec;
    fs::remove_all(to, ec);
    fs::create_directories(to.parent_path(), ec);
    fs::copy(from, to, fs::copy_options::recursive, ec);
    if (ec) throw std::runtime_error("copy " + from.generic_string() + ": " + ec.message());
}

}  // namespace

std::string join(const std::vector<std::string>& v, const std::string& sep) {
    std::string out;
    for (std::size_t i = 0; i < v.size(); ++i) out += (i ? sep : std::string()) + v[i];
    return out;
}

bool near(double a, double b, double tol) { return std::isfinite(a) && std::isfinite(b) && std::fabs(a - b) <= tol; }

mgh::JsonValue parse(const std::string& text) { return mgh::parseJson(text); }
std::string dump(const mgh::JsonValue& v) { return mgh::canonical(v); }

mgh::JsonValue jstr(const std::string& s) {
    mgh::JsonValue v;
    v.kind = mgh::JsonValue::Kind::String;
    v.text = s;
    return v;
}

mgh::JsonValue jnum(const std::string& spelling) {
    mgh::JsonValue v;
    v.kind = mgh::JsonValue::Kind::Number;
    v.text = spelling;
    return v;
}

mgh::JsonValue jnull() { return mgh::JsonValue(); }

namespace {

std::vector<std::string> splitPointer(const std::string& ptr) {
    std::vector<std::string> parts;
    if (ptr.empty()) return parts;
    std::size_t at = ptr[0] == '/' ? 1 : 0;
    while (true) {
        const auto next = ptr.find('/', at);
        std::string p = ptr.substr(at, next == std::string::npos ? std::string::npos : next - at);
        p = replaceAll(replaceAll(p, "~1", "/"), "~0", "~");
        parts.push_back(p);
        if (next == std::string::npos) break;
        at = next + 1;
    }
    return parts;
}

bool isIndex(const std::string& s) {
    if (s.empty()) return false;
    for (char c : s)
        if (c < '0' || c > '9') return false;
    return true;
}

mgh::JsonValue* walk(mgh::JsonValue& v, const std::vector<std::string>& parts, std::size_t n) {
    mgh::JsonValue* cur = &v;
    for (std::size_t i = 0; i < n; ++i) {
        if (cur->kind == mgh::JsonValue::Kind::Object) {
            auto it = cur->members.find(parts[i]);
            if (it == cur->members.end()) return nullptr;
            cur = &it->second;
        } else if (cur->kind == mgh::JsonValue::Kind::Array && isIndex(parts[i])) {
            const auto k = static_cast<std::size_t>(std::stoul(parts[i]));
            if (k >= cur->items.size()) return nullptr;
            cur = &cur->items[k];
        } else {
            return nullptr;
        }
    }
    return cur;
}

}  // namespace

const mgh::JsonValue* pointer(const mgh::JsonValue& v, const std::string& ptr) {
    const auto parts = splitPointer(ptr);
    return walk(const_cast<mgh::JsonValue&>(v), parts, parts.size());
}

bool erase(mgh::JsonValue& doc, const std::string& ptr) {
    const auto parts = splitPointer(ptr);
    if (parts.empty()) return false;
    mgh::JsonValue* parent = walk(doc, parts, parts.size() - 1);
    if (!parent) return false;
    if (parent->kind == mgh::JsonValue::Kind::Object) return parent->members.erase(parts.back()) > 0;
    if (parent->kind == mgh::JsonValue::Kind::Array && isIndex(parts.back())) {
        const auto k = static_cast<std::size_t>(std::stoul(parts.back()));
        if (k >= parent->items.size()) return false;
        parent->items.erase(parent->items.begin() + static_cast<std::ptrdiff_t>(k));
        return true;
    }
    return false;
}

bool set(mgh::JsonValue& doc, const std::string& ptr, mgh::JsonValue v) {
    const auto parts = splitPointer(ptr);
    if (parts.empty()) return false;
    mgh::JsonValue* parent = walk(doc, parts, parts.size() - 1);
    if (!parent) return false;
    if (parent->kind == mgh::JsonValue::Kind::Object) {
        parent->members[parts.back()] = std::move(v);
        return true;
    }
    if (parent->kind == mgh::JsonValue::Kind::Array && isIndex(parts.back())) {
        const auto k = static_cast<std::size_t>(std::stoul(parts.back()));
        if (k >= parent->items.size()) return false;
        parent->items[k] = std::move(v);
        return true;
    }
    return false;
}

std::string text(const mgh::JsonValue* v) {
    if (!v) return std::string();
    if (v->kind == mgh::JsonValue::Kind::String || v->kind == mgh::JsonValue::Kind::Number) return v->text;
    if (v->kind == mgh::JsonValue::Kind::Bool) return v->boolean ? "true" : "false";
    return std::string();
}

// ------------------------------------------------------------------------------------------------------- Envelope
const mgh::JsonValue* Envelope::at(const std::string& ptr) const { return parsed ? pointer(doc, ptr) : nullptr; }
bool Envelope::has(const std::string& ptr) const { return at(ptr) != nullptr; }
bool Envelope::isNull(const std::string& ptr) const {
    const auto* v = at(ptr);
    return v && v->kind == mgh::JsonValue::Kind::Null;
}
std::string Envelope::str(const std::string& ptr) const { return text(at(ptr)); }
double Envelope::num(const std::string& ptr) const {
    const auto* v = at(ptr);
    if (!v || v->kind != mgh::JsonValue::Kind::Number) return std::nan("");
    return std::strtod(v->text.c_str(), nullptr);
}
long long Envelope::integer(const std::string& ptr) const {
    const auto* v = at(ptr);
    if (!v || v->kind != mgh::JsonValue::Kind::Number || v->text.find_first_of(".eE") != std::string::npos) return -1;
    return std::strtoll(v->text.c_str(), nullptr, 10);
}
std::size_t Envelope::count(const std::string& ptr) const {
    const auto* v = at(ptr);
    if (!v) return 0;
    return v->kind == mgh::JsonValue::Kind::Array ? v->items.size() : v->members.size();
}
std::vector<std::string> Envelope::keys(const std::string& ptr) const {
    std::vector<std::string> v_;
    if (const auto* n = at(ptr))
        for (const auto& [k, _] : n->members) v_.push_back(k);
    return v_;
}
std::vector<std::string> Envelope::strings(const std::string& ptr) const {
    std::vector<std::string> v_;
    if (const auto* n = at(ptr))
        for (const auto& x : n->items) v_.push_back(text(&x));
    return v_;
}
std::vector<std::string> Envelope::technicalFailureReasons() const {
    std::vector<std::string> v_;
    if (const auto* n = at("/result/technical_failures"))
        for (const auto& x : n->items) v_.push_back(text(x.find("reason")));
    return v_;
}
std::optional<mgh::JsonValue> Envelope::file(const std::string& rel) const {
    std::error_code ec;
    if (!fs::is_regular_file(run / rel, ec)) return std::nullopt;
    try {
        return mgh::parseJson(mgh::readBytes(run / rel));
    } catch (const std::exception&) {
        return std::nullopt;
    }
}
std::string Envelope::brief() const {
    return "exit " + std::to_string(exit) + (timedOut ? " (timed out)" : "") + " error [" + str("/error/code") + " " +
           str("/error/message") + "] stdout [" + tail(out, 300) + "] stderr [" + tail(err, 300) + "]";
}

// ---------------------------------------------------------------------------------------------------------- Args
fs::path recordedRoot();

Args parseArgs(int argc, char** argv, const std::string& entryFolder) {
    Args a;
    const auto take = [&](const char* name, fs::path& into, bool required) {
        if (auto v = option(argc, argv, name)) {
            into = fs::path(*v);
        } else if (required && a.error.empty()) {
            a.error = std::string("missing option ") + name;
        }
    };
    take("--evidence", a.evidence, true);
    take("--src", a.src, true);
    take("--work", a.work, true);
    take("--python", a.python, false);
    take("--recorded", a.recorded, false);
    take("--dev-bin", a.devBin, false);
    if (auto v = option(argc, argv, "--mutate")) a.mutate = *v;
    for (int i = 1; i + 1 < argc; ++i) {
        const std::string opt = argv[i];
        if (opt != "--plant-override" && opt != "--case-alias") continue;
        const std::string v = argv[i + 1];
        const auto eq = v.find('=');
        if (eq == std::string::npos) {
            a.error = opt + " needs NAME=VALUE";
        } else if (opt == "--plant-override") {
            a.plants.emplace_back(v.substr(0, eq), v.substr(eq + 1));
        } else {
            a.aliases.emplace_back(v.substr(0, eq), v.substr(eq + 1));
        }
    }
    fs::path root;
    take("--recorded-root", root, false);
    if (root.empty()) root = recordedRoot();
    if (a.recorded.empty()) a.recorded = root / entryFolder;
    return a;
}

fs::path srcFile(const Args& a, const std::string& rel) {
    static const std::string kPre = "tests/r6/";
    // tests/r6/eNN/recorded/<file> (a recorded file of another case or entry): now inside the packed archive, read from
    // the extracted folder beside this entry's (manifest.json stays in the source tree).
    if (rel.size() > kPre.size() + 13 && rel.compare(0, kPre.size(), kPre) == 0 && rel[kPre.size()] == 'e' &&
        rel.compare(kPre.size() + 3, 10, "/recorded/") == 0 && !a.recorded.empty()) {
        const std::string rest = rel.substr(kPre.size() + 13);
        if (rest != "manifest.json") return a.recorded.parent_path() / rel.substr(kPre.size(), 3) / rest;
    }
    return a.src / rel;
}

fs::path recordedRoot() {
#ifdef MG_R6_RECORDED_ROOT
    return fs::path(MG_R6_RECORDED_ROOT);
#else
    return fs::path();
#endif
}

Work::Work(fs::path p) : p_(std::move(p)) {
    std::error_code ec;
    fs::remove_all(p_, ec);
    fs::create_directories(p_, ec);
}
Work::~Work() {
    std::error_code ec;
    fs::remove_all(p_, ec);
}

// --------------------------------------------------------------------------------------------------------- Entry
Entry::Entry(Args args, std::string entry) : a_(std::move(args)), entry_(std::move(entry)) {}

std::optional<std::string> Entry::withPlants(const std::optional<std::string>& overridesJson) const {
    if (a_.plants.empty()) return overridesJson;
    mgh::JsonValue o;
    o.kind = mgh::JsonValue::Kind::Object;
    if (overridesJson) o = mgh::parseJson(*overridesJson);
    for (const auto& [k, v] : a_.plants) o.members[k] = mgh::parseJson(v);
    return mgh::canonical(o);
}

std::string Entry::subst(const std::string& bytes, const fs::path& run) const {
    std::string s = replaceAll(bytes, "@RUN@", run.generic_string());
    s = replaceAll(s, "@WORK@", run.parent_path().generic_string());
    // @BIN@ (E15 steps.json bin_dir): the folder of the mg_evidence under test, i.e. the build's Release binaries.
    s = replaceAll(s, "@BIN@", a_.evidence.parent_path().generic_string());
    return replaceAll(s, "@SRC@", a_.src.generic_string());
}

mgh::JsonValue Entry::caseDoc(const std::string& name) const {
    mgh::JsonValue c = mgh::parseJson(mgh::readBytes(a_.recorded / "cases" / (name + ".json")));
    const auto* base = c.find("base");
    if (!base) return c;
    mgh::JsonValue b = caseDoc(base->text);
    std::vector<mgh::JsonValue> rows;
    std::set<std::string> drop;
    if (const auto* rm = c.find("remove"))
        for (const auto& x : rm->items) drop.insert(x.text);
    std::set<std::string> own;
    for (const auto& f : c.members.at("files").items) own.insert(f.find("path")->text);
    for (const auto& f : b.members.at("files").items) {
        const std::string p = f.find("path")->text;
        if (!drop.count(p) && !own.count(p)) rows.push_back(f);
    }
    for (const auto& f : c.members.at("files").items) rows.push_back(f);
    c.members["files"].items = rows;
    return c;
}

fs::path Entry::build(const std::string& caseName, const std::string& folder) const {
    const fs::path run = a_.work / (folder.empty() ? caseName : folder);
    std::error_code ec;
    fs::remove_all(run, ec);
    fs::create_directories(run, ec);
    std::string recordedName = caseName;
    for (const auto& [from, to] : a_.aliases)
        if (from == caseName) recordedName = to;
    const mgh::JsonValue c = caseDoc(recordedName);
    std::string index;
    for (const auto& f : c.members.at("files").items) {
        const std::string rel = f.find("path")->text;
        std::string bytes;
        if (const auto* s = f.find("src")) {
            bytes = mgh::readBytes(srcFile(a_, s->text));
        } else {
            const auto* b = f.find("blob") ? f.find("blob") : f.find("index");
            bytes = mgh::readBytes(a_.recorded / "blobs" / b->text);
            if (textual(b->text)) bytes = subst(bytes, run);
        }
        if (f.find("index")) {
            index = bytes;
            continue;
        }
        mgh::writeBytes(run / rel, bytes);
    }
    mgh::writeBytes(run / "recorded" / "index.jsonl", index);
    relist(run);
    return run;
}

std::vector<mgh::JsonValue> Entry::listing(const fs::path& run) {
    std::vector<mgh::JsonValue> rows;
    std::error_code ec;
    if (!fs::is_regular_file(run / "recorded" / "index.jsonl", ec)) return rows;
    const std::string t = mgh::readBytes(run / "recorded" / "index.jsonl");
    std::size_t at = 0;
    while (at < t.size()) {
        auto nl = t.find('\n', at);
        if (nl == std::string::npos) nl = t.size();
        std::string line = t.substr(at, nl - at);
        if (!line.empty() && line.back() == '\r') line.pop_back();
        if (!line.empty()) rows.push_back(mgh::parseJson(line));
        at = nl + 1;
    }
    return rows;
}

void Entry::relist(const fs::path& run) {
    auto rows = listing(run);
    std::string out;
    for (auto& r : rows) {
        const std::string p = r.members["path"].text;
        std::error_code ec;
        r.members["sha256"] = jstr(fs::is_regular_file(run / p, ec) ? mgh::sha256File(run / p) : std::string());
        out += mgh::canonical(r) + "\n";
    }
    mgh::writeBytes(run / "recorded" / "index.jsonl", out);
}

void Entry::setCall(const fs::path& run, int call, const std::string& bytes, std::optional<int> exitCode) {
    mgh::writeBytes(run / callPath(call), bytes);
    auto rows = listing(run);
    std::string out;
    for (auto& r : rows) {
        if (r.members["path"].text == callPath(call)) {
            r.members["sha256"] = jstr(mgh::sha256Hex(bytes));
            if (exitCode) r.members["exit"] = jnum(std::to_string(*exitCode));
        }
        out += mgh::canonical(r) + "\n";
    }
    mgh::writeBytes(run / "recorded" / "index.jsonl", out);
}

std::string Entry::callBytes(const fs::path& run, int call) { return mgh::readBytes(run / callPath(call)); }

Envelope Entry::evidence(std::vector<std::string> args, double timeout) const {
    args.push_back("--json");
    mgh::RunSpec spec;
    spec.program = a_.evidence.string();
    spec.args = args;
    spec.timeoutSeconds = timeout;
    const mgh::RunResult r = mgh::run(spec);
    Envelope e;
    e.exit = r.exitCode;
    e.timedOut = r.timedOut;
    e.out = r.out;
    e.err = r.err;
    try {
        e.doc = mgh::parseJson(r.out);
        e.parsed = true;
    } catch (const std::exception&) {
        e.parsed = false;
    }
    return e;
}

Envelope Entry::analyze(const fs::path& run, const std::vector<std::string>& args,
                        const std::optional<std::string>& overridesJson) const {
    std::vector<std::string> a = {"entry", "analyze", "--entry", entry_, "--run", run.string()};
    a.insert(a.end(), args.begin(), args.end());
    const std::optional<std::string> ovrJson = withPlants(overridesJson);
    if (ovrJson) {
        const fs::path ovr = run.parent_path() / (run.filename().string() + "-overrides.json");
        mgh::writeBytes(ovr, *ovrJson);
        a.push_back("--test-overrides");
        a.push_back(ovr.string());
    }
    a.push_back("--root");
    a.push_back(a_.src.string());
    Envelope e = evidence(a);
    e.run = run;
    return e;
}

Envelope Entry::analyzeCase(const std::string& caseName, const fs::path& run) const {
    const mgh::JsonValue c = caseDoc(caseName);
    std::vector<std::string> args;
    for (const auto& x : c.members.at("args").items) args.push_back(x.text);
    std::optional<std::string> ovr;
    if (const auto* o = c.find("overrides"); o && o->kind != mgh::JsonValue::Kind::Null) ovr = mgh::canonical(*o);
    return analyze(run, args, ovr);
}

Envelope Entry::run(const std::string& caseName, const std::string& folder) const {
    return analyzeCase(caseName, build(caseName, folder));
}

Envelope Entry::describe(const std::optional<std::string>& overridesJson) const {
    std::vector<std::string> a = {"entry", "describe", "--entry", entry_};
    const std::optional<std::string> ovrJson = withPlants(overridesJson);
    if (ovrJson) {
        const fs::path ovr = a_.work / "describe-overrides.json";
        mgh::writeBytes(ovr, *ovrJson);
        a.push_back("--test-overrides");
        a.push_back(ovr.string());
    }
    return evidence(a);
}

void Entry::verifyFixtures(mgh::Report& r, const std::string& id) const {
    std::map<std::string, std::string> listed;
    try {
        const auto m = mgh::parseJson(mgh::readBytes(a_.recorded / "manifest.json"));
        r.check(text(m.find("entry")) == entry_, id + ".entry", "manifest.json names " + text(m.find("entry")));
        for (const auto& f : m.members.at("files").items) {
            const std::string p = text(f.find("path"));
            const std::string cls = text(f.find("class"));
            listed[p] = text(f.find("sha256"));
            r.check(cls == "D" || cls == "S" || cls == "P" || cls == "I", id + ".class", p + " class " + cls);
        }
    } catch (const std::exception& e) {
        r.check(false, id + ".manifest", std::string("manifest.json unreadable: ") + e.what());
        return;
    }
    int files = 0;
    std::error_code ec;
    for (const auto& de : fs::recursive_directory_iterator(a_.recorded, ec)) {
        if (!de.is_regular_file()) continue;
        const std::string rel = fs::relative(de.path(), a_.recorded).generic_string();
        if (rel == "manifest.json") continue;
        ++files;
        const auto it = listed.find(rel);
        if (!r.check(it != listed.end(), id + ".listed", rel + " is not listed in manifest.json")) continue;
        r.equal(mgh::sha256File(de.path()), it->second, id + ".sha256." + rel);
    }
    r.equal(files, static_cast<int>(listed.size()), id + ".count");
    for (const auto& de : fs::directory_iterator(a_.recorded / "cases", ec)) {
        const auto c = caseDoc(de.path().stem().string());
        for (const auto& f : c.members.at("files").items) {
            fs::path p;
            if (const auto* s = f.find("src")) p = srcFile(a_, s->text);
            else p = a_.recorded / "blobs" / text(f.find("blob") ? f.find("blob") : f.find("index"));
            const bool ok = fs::is_regular_file(p, ec) && mgh::sha256File(p) == text(f.find("sha256"));
            r.check(ok, id + ".row", de.path().stem().string() + ": " + text(f.find("path")) + " source hash");
        }
    }
}

void Entry::missingKey(mgh::Report& r, const std::string& baseCase, int call, const std::string& replyJson,
                       const std::string& id) const {
    const fs::path run = build(baseCase, id);
    setCall(run, call, replyJson, 0);
    const Envelope e = analyzeCase(baseCase, run);
    r.check(e.exit == 5 && e.errorCode() == "entry.validation.missing_key" &&
                e.errorMessage().find(callPath(call)) != std::string::npos,
            id, "a reply without its required key fails with exit 5 naming " + callPath(call) + ": " + e.brief());
}

void Entry::o10(mgh::Report& r, const std::string& baseCase, const std::string& id, int targetCall) const {
    const fs::path base = build(baseCase, id + "-base");
    const auto rows = listing(base);
    if (!r.check(rows.size() >= 2, id + ".calls", "the base run lists at least two calls")) return;
    std::string target = text(rows.back().find("path"));
    if (targetCall > 0) {
        target.clear();
        for (const auto& x : rows)
            if (text(x.find("call")) == std::to_string(targetCall)) target = text(x.find("path"));
        if (!r.check(!target.empty(), id + ".target", "the base run lists call " + std::to_string(targetCall))) return;
    }
    const auto refusal = [&](const std::string& reason, auto mutate) {
        const fs::path d = a_.work / (id + "-" + reason);
        copyTree(base, d);
        mutate(d);
        const Envelope e = analyzeCase(baseCase, d);
        const auto tf = e.technicalFailureReasons();
        bool asFailure = false;
        for (const auto& t : tf) asFailure = asFailure || t == "recorded." + reason;
        r.check((e.exit == 0 && asFailure) || (e.exit == 7 && e.errorCode() == "entry.refused.recorded." + reason),
                id + "." + reason,
                "recorded." + reason + " is a technical failure or a refusal: " + e.brief() + " tf [" + join(tf) + "]");
    };
    refusal("hash_mismatch", [&](const fs::path& d) {
        mgh::writeBytes(d / target, "{\"ok\": true, \"result\": {\"tampered\": 1}}");
    });
    refusal("missing", [&](const fs::path& d) {
        std::error_code ec;
        fs::remove(d / target, ec);
    });
    refusal("unlisted", [&](const fs::path& d) {
        std::string out;
        for (const auto& x : listing(d))
            if (text(x.find("path")) != target) out += mgh::canonical(x) + "\n";
        mgh::writeBytes(d / "recorded" / "index.jsonl", out);
    });
    refusal("other_run", [&](const fs::path& d) {
        auto s = mgh::parseJson(mgh::readBytes(d / "steps.json"));
        s.members["run_id"] = jstr("another-run");
        mgh::writeBytes(d / "steps.json", mgh::canonical(s));
    });
    refusal("no_manifest", [&](const fs::path& d) {
        std::error_code ec;
        fs::remove(d / "recorded" / "index.jsonl", ec);
    });

    // The call log (MG-909 call_log_difference through `run step call-log`): the listing against an expected log with
    // one call fewer (the run has an extra call) and with the first two calls swapped (reordered).
    const fs::path d = a_.work / (id + "-calllog");
    copyTree(base, d);
    const auto steps = mgh::parseJson(mgh::readBytes(d / "steps.json"));
    mgh::JsonValue state = mgh::parseJson(
        "{\"root\":\"\",\"out\":\"\",\"songs_dir\":\"\",\"entry\":\"\",\"number\":\"\",\"mode\":\"dry\",\"run_id\":\"\","
        "\"mock\":false,\"seeds\":[],\"bin_dirs\":[],\"fixture_manifest\":null,\"fallback_active\":false,"
        "\"methods_refused\":[],\"tool\":\"\",\"poller\":\"\",\"seq\":0,\"calls\":0,\"exclusions\":0,\"song_count\":0}");
    state.members["root"] = jstr(a_.src.generic_string());
    state.members["out"] = jstr(d.generic_string());
    state.members["entry"] = jstr(entry_);
    state.members["run_id"] = jstr(text(steps.find("run_id")));
    mgh::writeBytes(d / ".mg-run" / "state.json", mgh::canonical(state));
    const auto callLog = [&](std::vector<mgh::JsonValue> expected, const std::string& name) {
        mgh::JsonValue call;
        call.kind = mgh::JsonValue::Kind::Object;
        call.members["expected"].kind = mgh::JsonValue::Kind::Array;
        call.members["expected"].items = std::move(expected);
        const fs::path f = a_.work / (id + "-calllog-" + name + ".json");
        mgh::writeBytes(f, mgh::canonical(call));
        return evidence({"run", "step", "call-log", "--run", d.string(), "--call", f.string()});
    };
    const auto kindOf = [](const Envelope& e) {
        for (const char* p : {"/result/difference/kind", "/difference/kind", "/result/answer/difference/kind"})
            if (e.has(p)) return e.str(p);
        return std::string(e.isNull("/result/difference") || e.isNull("/difference") ? "none" : "?");
    };
    const auto same = callLog(rows, "same");
    r.equal(kindOf(same), std::string("none"), id + ".calllog_same");
    std::vector<mgh::JsonValue> fewer(rows.begin(), rows.end() - 1);
    const auto extra = callLog(fewer, "extra");
    r.check(kindOf(extra) == "extra", id + ".calllog_extra", "one extra recorded call is reported: " + extra.brief());
    std::vector<mgh::JsonValue> swapped = rows;
    const auto argvOf = [](const mgh::JsonValue& x) { return x.find("argv") ? mgh::canonical(*x.find("argv")) : std::string(); };
    std::size_t other = 1;
    while (other + 1 < swapped.size() && argvOf(swapped[other]) == argvOf(swapped[0])) ++other;
    std::swap(swapped[0], swapped[other]);
    const auto reordered = callLog(swapped, "reordered");
    r.check(kindOf(reordered) == "reordered", id + ".calllog_reordered",
            "two swapped calls are reported as reordered: " + reordered.brief());
}

// -------------------------------------------------------------------------------------------------------- DryRun
namespace {

std::string lfText(const fs::path& p) { return replaceAll(mgh::readBytes(p), "\r\n", "\n"); }

// freeze.entry_texts: {Exx: text from its `## Exx` line up to the next `## ` line, trailing newlines removed}.
std::string entryText(const std::string& text, const std::string& eid) {
    const std::string head = "## " + eid;
    std::size_t at = 0;
    while (at < text.size()) {
        auto nl = text.find('\n', at);
        if (nl == std::string::npos) nl = text.size();
        std::string line = text.substr(at, nl - at);
        while (!line.empty() && (line.back() == ' ' || line.back() == '\t')) line.pop_back();
        if (line == head) {
            std::size_t end = nl;
            while (end < text.size()) {
                const std::size_t next = end + 1;
                if (text.compare(next, 3, "## ") == 0) break;
                const auto nl2 = text.find('\n', next);
                end = nl2 == std::string::npos ? text.size() : nl2;
            }
            std::string body = text.substr(at, end - at);
            while (!body.empty() && body.back() == '\n') body.pop_back();
            return body;
        }
        at = nl + 1;
    }
    return std::string();
}

std::string indexRow(const std::string& text, const std::string& eid) {
    const std::string prefix = "| [" + eid + "](#";
    std::size_t at = 0;
    while (at < text.size()) {
        auto nl = text.find('\n', at);
        if (nl == std::string::npos) nl = text.size();
        if (text.compare(at, prefix.size(), prefix) == 0) return text.substr(at, nl - at);
        at = nl + 1;
    }
    return std::string();
}

}  // namespace

std::string DryRun::brief() const {
    return "exit " + std::to_string(exit) + (timedOut ? " (timed out)" : "") + " freeze [" + tail(freeze, 200) +
           "] stdout [" + tail(out, 400) + "] stderr [" + tail(err, 400) + "]";
}

std::vector<std::vector<std::string>> DryRun::callArgs() const {
    std::vector<std::vector<std::string>> out_;
    for (const auto& x : attempts) {
        if (text(x.find("kind")) != "call") continue;
        std::vector<std::string> args;
        if (const auto* v = x.find("args"))
            for (const auto& s : v->items) args.push_back(s.text);
        out_.push_back(args);
    }
    return out_;
}

DryRun dryRun(const Args& a, const std::string& entry, const std::vector<std::string>& copies,
              const std::vector<std::pair<std::string, std::string>>& writes,
              const std::optional<std::string>& overridesJson, double timeout,
              const std::vector<std::string>& runnerArgs) {
    DryRun d;
    std::string nn = entry.substr(1);
    if (nn.size() < 2) nn = "0" + nn;
    const fs::path tmp = a.work / ("dry-" + entry);
    std::error_code ec;
    fs::remove_all(tmp, ec);
    d.root = tmp / "root";
    const std::string experiments = "docs/lab/round6/experiments-r6.md";
    const std::string text = lfText(a.src / experiments);
    const std::string head =
        "# Planted experiments file\n\n## Index\n\n| Entry | Title | Weight | Family | Moves | Features | Cost | sha256 |\n"
        "|---|---|---|---|---|---|---|---|\n";
    mgh::writeBytes(d.root / experiments, head + indexRow(text, entry) + "\n\n" + entryText(text, entry) + "\n");
    const auto copy = [&](const std::string& rel) {  // a file, or a whole folder when rel ends with '/'
        fs::create_directories((d.root / rel).parent_path(), ec);
        if (!rel.empty() && rel.back() == '/') {
            fs::copy(a.src / rel, d.root / rel, fs::copy_options::recursive | fs::copy_options::overwrite_existing, ec);
        } else {
            fs::copy_file(a.src / rel, d.root / rel, fs::copy_options::overwrite_existing, ec);
        }
    };
    copy("docs/lab/engineering/rounds/round6/claim-table-rules.md");
    copy("docs/lab/engineering/rounds/round6/results/sealed-entries-2026-12-20.json");  // MG-2084: the guard fails closed without it
    copy("tests/fixtures/r6/manifest.json");
    for (const auto& de : fs::directory_iterator(a.src / "scripts" / "experiments" / ("e" + nn), ec))
        if (de.is_regular_file() && de.path().extension() == ".py")
            copy("scripts/experiments/e" + nn + "/" + de.path().filename().string());
    for (const auto& rel : copies) copy(rel);
    for (const auto& [rel, bytes] : writes) mgh::writeBytes(d.root / rel, bytes);
    // --plant-override (mutation runs only): one bound changed through the test overrides, as the old side's mutated
    // bound line changes it (merged over the dry run's own overrides).
    std::optional<std::string> ov = overridesJson;
    if (!a.plants.empty()) {
        mgh::JsonValue o;
        o.kind = mgh::JsonValue::Kind::Object;
        if (ov) o = mgh::parseJson(*ov);
        for (const auto& [k, v] : a.plants) o.members[k] = mgh::parseJson(v);
        ov = mgh::canonical(o);
    }
    if (ov) mgh::writeBytes(d.root / "scripts" / "experiments" / ("e" + nn) / "test-overrides.json", *ov);
    mgh::RunSpec fz;
    fz.program = a.evidence.string();
    fz.args = {"freeze", "write", "--root", d.root.string()};
    fz.timeoutSeconds = 300;
    const auto fr = mgh::run(fz);
    d.freeze = fr.out + fr.err;
    if (fr.exitCode != 0) {
        d.freeze = "freeze write exit " + std::to_string(fr.exitCode) + ": " + d.freeze;
        return d;
    }
    mgh::RunSpec rs;
    rs.program = a.python.string();
    rs.args = {"-I", (a.src / "scripts" / "experiments" / "run_experiment.py").string(), entry, "--root", d.root.string(),
               "--dev-bin", a.devBin.string()};
    rs.args.insert(rs.args.end(), runnerArgs.begin(), runnerArgs.end());
    rs.workingDir = tmp.string();
    rs.timeoutSeconds = timeout;
    rs.env = {{"QT_QPA_PLATFORM", "offscreen"}};
    const auto r = mgh::run(rs);
    d.exit = r.exitCode;
    d.timedOut = r.timedOut;
    d.out = r.out;
    d.err = r.err;
    d.outDir = d.root / "out" / "r6-dry" / ("E-" + nn);
    if (fs::is_regular_file(d.outDir / "result.json", ec)) {
        try {
            d.result = mgh::parseJson(mgh::readBytes(d.outDir / "result.json"));
        } catch (const std::exception&) {
        }
    }
    if (fs::is_regular_file(d.outDir / "attempts.jsonl", ec)) {
        const std::string t = mgh::readBytes(d.outDir / "attempts.jsonl");
        std::size_t at = 0;
        while (at < t.size()) {
            auto nl = t.find('\n', at);
            if (nl == std::string::npos) nl = t.size();
            std::string line = t.substr(at, nl - at);
            if (!line.empty() && line.back() == '\r') line.pop_back();
            if (!line.empty()) {
                try {
                    d.attempts.push_back(mgh::parseJson(line));
                } catch (const std::exception&) {
                }
            }
            at = nl + 1;
        }
    }
    return d;
}

// A root row's source as the recording read it. .gitattributes checks some sources out as CRLF on every platform
// (tests/fixtures/mgl/**, eol=crlf) while the rows were recorded from LF checkouts: the bytes on disk are kept when
// they match the recorded sha256, otherwise their LF form when that matches (CRLF->LF, as the fixture manifests are
// hashed); a source matching neither is returned unchanged, and the root check reports it.
std::string recordedSource(const fs::path& file, const std::string& sha256) {
    std::string bytes = mgh::readBytes(file);
    if (mgh::sha256Hex(bytes) == sha256 || bytes.find("\r\n") == std::string::npos) return bytes;
    std::string lf = replaceAll(bytes, "\r\n", "\n");
    return mgh::sha256Hex(lf) == sha256 ? lf : bytes;
}

void plantCaseRoot(const Args& a, const std::string& rootName, const fs::path& dir) {
    std::error_code ec;
    fs::remove_all(dir, ec);
    fs::create_directories(dir, ec);
    const auto doc = parse(mgh::readBytes(a.recorded / "roots" / (rootName + ".json")));
    for (const auto& f : doc.find("files")->items) {
        std::string bytes;
        if (const auto* s = f.find("src"))
            bytes = recordedSource(srcFile(a, s->text), text(f.find("sha256")));
        else
            bytes = replaceAll(replaceAll(mgh::readBytes(a.recorded / "blobs" / text(f.find("blob"))), "@WORK@",
                                          dir.generic_string()),
                               "@SRC@", dir.generic_string());
        mgh::writeBytes(dir / text(f.find("path")), bytes);
    }
}

void verifyRoots(mgh::Report& r, const Args& a, const std::string& idPrefix) {
    std::error_code ec;
    int rows = 0, bad = 0;
    std::string first;
    for (const auto& de : fs::directory_iterator(a.recorded / "roots", ec)) {
        const auto doc = parse(mgh::readBytes(de.path()));
        for (const auto& f : doc.find("files")->items) {
            ++rows;
            const bool ok = f.find("src") ? mgh::sha256Hex(recordedSource(srcFile(a, f.find("src")->text),
                                                                          text(f.find("sha256")))) ==
                                                text(f.find("sha256"))
                                          : f.find("blob") && mgh::sha256File(a.recorded / "blobs" / text(f.find("blob"))) ==
                                                                  text(f.find("sha256"));
            if (!ok && bad++ == 0) first = de.path().filename().string() + ": " + text(f.find("path"));
        }
    }
    r.check(rows > 0 && bad == 0, idPrefix + "-roots",
            "planted root rows " + std::to_string(rows) + ", source hash mismatches " + std::to_string(bad) + " " + first);
}

Entry rootedEntry(const Args& a, const std::string& entry, const std::string& caseName) {
    std::string recorded = caseName;  // --case-alias (mutation runs)
    for (const auto& [from, to] : a.aliases)
        if (from == caseName) recorded = to;
    const Entry e(a, entry);
    const fs::path root = a.work / ("root-" + caseName);
    plantCaseRoot(a, text(e.caseDoc(recorded).find("root")), root);
    Args b = a;
    b.src = root;
    b.work = root;
    return Entry(b, entry);
}

std::string recordedFrozen(const Args& a, const std::string& entry) {
    const auto rec = parse(mgh::readBytes(a.src / "scripts" / "experiments" / "frozen.json"));
    const auto* entries = rec.find("entries");
    const auto* row = entries ? entries->find(entry) : nullptr;
    const auto field = [&](const char* k) { return rec.find(k) ? mgh::canonical(*rec.find(k)) : std::string("null"); };
    return "{\"schema\":" + field("schema") + ",\"runner_version\":" + field("runner_version") + ",\"entries\":{\"" + entry +
           "\":" + (row ? mgh::canonical(*row) : std::string("null")) +
           "},\"claim_table_rules\":{\"path\":\"docs/lab/engineering/rounds/round6/claim-table-rules.md\",\"sha256\":null}}";
}

}  // namespace r7e
