// MG-980..MG-982 (Round 7 HE): shared test code of the converted entry tests; see he_entry.h.
#include "he_entry.h"

#include "files.h"

#include <algorithm>
#include <cctype>
#include <cstdio>
#include <cstdlib>
#include <random>
#include <sstream>
#include <stdexcept>
#include <system_error>

namespace he {

namespace {

std::string generic(const fs::path& p) { return p.generic_string(); }

std::string readOr(const fs::path& p) {
    try {
        return mgh::readBytes(p);
    } catch (const std::exception&) {
        return std::string();
    }
}

std::vector<std::string> splitLines(const std::string& s) {
    std::vector<std::string> out;
    std::size_t start = 0;
    while (start < s.size()) {
        std::size_t nl = s.find('\n', start);
        if (nl == std::string::npos) nl = s.size();
        std::string ln = s.substr(start, nl - start);
        if (!ln.empty() && ln.back() == '\r') ln.pop_back();
        out.push_back(ln);
        start = nl + 1;
    }
    return out;
}

std::string lf(std::string s) {
    std::string out;
    out.reserve(s.size());
    for (std::size_t i = 0; i < s.size(); ++i)
        if (!(s[i] == '\r' && i + 1 < s.size() && s[i + 1] == '\n')) out.push_back(s[i]);
    return out;
}

}  // namespace

// ------------------------------------------------------------------------------------------------------- Args
Args parseArgs(int argc, char** argv) {
    Args a;
    auto take = [&](const char* name, fs::path& into, bool required) {
        if (auto v = hb::option(argc, argv, name)) into = fs::path(*v);
        else if (required && a.error.empty()) a.error = std::string("missing option ") + name;
    };
    take("--evidence", a.evidence, true);
    take("--python", a.python, true);
    take("--src", a.src, true);
    take("--dev-bin", a.devBin, false);
    take("--work", a.work, false);
    if (auto m = hb::option(argc, argv, "--mutate")) {
        std::stringstream ss(*m);
        std::string id;
        while (std::getline(ss, id, ','))
            if (!id.empty()) a.mutate.insert(id);
    }
    return a;
}

// ----------------------------------------------------------------------------------------------------- Checks
Checks::Checks(std::string name, std::set<std::string> mutate) : report_(std::move(name)), mutate_(std::move(mutate)) {}

bool Checks::expect(bool cond, const std::string& id, const std::string& message) {
    const bool flipped = mutate_.count(id) ? !cond : cond;
    return report_.check(flipped, id, mutate_.count(id) ? "(mutated) " + message : message);
}

int Checks::done() { return report_.finish(); }

// ------------------------------------------------------------------------------------------------------- JSON
JsonValue J(const std::string& text) { return mgh::parseJson(text); }

std::optional<JsonValue> parse(const std::string& text) {
    if (text.find_first_not_of(" \t\r\n") == std::string::npos) return std::nullopt;
    try {
        return mgh::parseJson(text);
    } catch (const std::exception&) {
        return std::nullopt;
    }
}

const JsonValue* at(const JsonValue& v, const std::string& path) {
    const JsonValue* cur = &v;
    std::stringstream ss(path);
    std::string part;
    while (cur && std::getline(ss, part, '.')) {
        if (cur->kind == JsonValue::Kind::Object) {
            cur = cur->find(part);
        } else if (cur->kind == JsonValue::Kind::Array) {
            if (part.empty() || part.find_first_not_of("0123456789") != std::string::npos) return nullptr;
            const std::size_t i = static_cast<std::size_t>(std::stoul(part));
            cur = i < cur->items.size() ? &cur->items[i] : nullptr;
        } else {
            return nullptr;
        }
    }
    return cur;
}

std::string str(const JsonValue* v) {
    if (!v) return std::string();
    if (v->kind == JsonValue::Kind::String || v->kind == JsonValue::Kind::Number) return v->text;
    return std::string();
}

double num(const JsonValue* v, double fallback) {
    if (!v || v->kind != JsonValue::Kind::Number) return fallback;
    try {
        return std::stod(v->text);
    } catch (const std::exception&) {
        return fallback;
    }
}

long long integer(const JsonValue* v, long long fallback) {
    if (!v || v->kind != JsonValue::Kind::Number) return fallback;
    if (v->text.find_first_of(".eE") != std::string::npos) return fallback;
    try {
        return std::stoll(v->text);
    } catch (const std::exception&) {
        return fallback;
    }
}

bool isNull(const JsonValue* v) { return !v || v->kind == JsonValue::Kind::Null; }
bool isTrue(const JsonValue* v) { return v && v->kind == JsonValue::Kind::Bool && v->boolean; }

std::size_t size(const JsonValue* v) {
    if (!v) return 0;
    if (v->kind == JsonValue::Kind::Array) return v->items.size();
    if (v->kind == JsonValue::Kind::Object) return v->members.size();
    return 0;
}

std::vector<std::string> strings(const JsonValue* v) { return hb::strings(v); }

std::string dump(const JsonValue& v) { return mgh::canonical(v); }

std::string quote(const std::string& s) { return mgh::canonical(hb::jstring(s)); }

std::string list(const std::vector<std::string>& items) {
    std::string out = "[";
    for (std::size_t i = 0; i < items.size(); ++i) out += (i ? ", " : "") + quote(items[i]);
    return out + "]";
}

bool contains(const std::string& hay, const std::string& needle) { return hay.find(needle) != std::string::npos; }

std::string lower(std::string s) {
    for (auto& ch : s) ch = static_cast<char>(std::tolower(static_cast<unsigned char>(ch)));
    return s;
}

std::string fmt2(long long n) {
    char b[32];
    std::snprintf(b, sizeof b, "%02lld", n);
    return b;
}

// -------------------------------------------------------------------------------------------------------- Run
Run::Run(const Args& args, const fs::path& dir, std::string entry, std::string runId)
    : args_(args), dir_(dir), out_(dir / "out"), entry_(std::move(entry)), runId_(std::move(runId)) {
    std::error_code ec;
    fs::remove_all(dir_, ec);
    fs::create_directories(out_ / "recorded", ec);
}

long long Run::studio(const std::vector<std::string>& argv, Exit exit, const std::string& stdoutBytes,
                      const std::string& program, const std::string& config) {
    ++calls_;
    const std::string rel = "recorded/call-" + [&] {
        char b[32];
        std::snprintf(b, sizeof b, "%04lld", calls_);
        return std::string(b);
    }() + ".json";
    mgh::writeBytes(out_ / rel, stdoutBytes);
    std::vector<std::string> full = {program, "studio"};
    full.insert(full.end(), argv.begin(), argv.end());
    // The runner's listing line (json.dumps order of the record dict: run_id, call, seq, path, sha256, program,
    // config, argv, exit); key order does not matter to the reader.
    std::string line = "{\"run_id\": " + quote(runId_) + ", \"call\": " + std::to_string(calls_) +
                       ", \"seq\": " + std::to_string(calls_) + ", \"path\": " + quote(rel) +
                       ", \"sha256\": " + quote(mgh::sha256Hex(stdoutBytes)) + ", \"program\": " + quote(program) +
                       ", \"config\": " + quote(config) + ", \"argv\": " + list(full) +
                       ", \"exit\": " + (exit.timeout ? std::string("\"timeout\"") : std::to_string(exit.code)) + "}";
    lines_.push_back(line);
    return calls_;
}

void Run::writeIndex() const {
    std::string text;
    for (const auto& l : lines_) text += l + "\n";
    mgh::writeBytes(out_ / "recorded" / "index.jsonl", text);
}

void Run::writeSteps(const std::string& jsonText) const { mgh::writeBytes(out_ / "steps.json", jsonText); }

void Run::setOverrides(const std::string& jsonText) {
    if (jsonText.empty()) {
        overrides_.clear();
        return;
    }
    overrides_ = dir_ / "overrides.json";
    mgh::writeBytes(overrides_, jsonText);
}

std::string Run::relFromOut(const fs::path& p) const {
    // A path on another drive has no relative form (fs::relative gives an empty path, which the entry would read as
    // the run folder itself): give the absolute path then; the entry joins runDir / root, so an absolute root stands.
    // windows-ci keeps the checkout on D: and the work folders in TEMP on C: (research.r6_e05, run 48192522761).
    std::error_code ec;
    const fs::path abs = fs::absolute(p, ec);
    const fs::path r = fs::relative(abs, fs::absolute(out_, ec), ec);
    return generic(ec || r.empty() ? abs : r);
}

hb::EvidenceRun Run::evidence(std::vector<std::string> args, double timeoutSeconds) const {
    if (!args.empty() && args[0] == "entry" && !overrides_.empty()) {
        args.push_back("--test-overrides");
        args.push_back(overrides_.string());
    }
    args.push_back("--json");
    mgh::RunSpec spec;
    spec.program = args_.evidence.string();
    spec.args = args;
    spec.workingDir = dir_.string();
    spec.timeoutSeconds = timeoutSeconds;
    return hb::runJson(spec);
}

hb::EvidenceRun Run::describe() const { return evidence({"entry", "describe", "--entry", entry_}); }

hb::EvidenceRun Run::step(const std::string& name, const std::string& mode, const std::vector<std::string>& extra) const {
    std::vector<std::string> a = {"entry", "step", "--entry", entry_, "--step", name, "--run", out_.string(), "--mode", mode};
    a.insert(a.end(), extra.begin(), extra.end());
    return evidence(a);
}

hb::EvidenceRun Run::analyze(const std::string& mode, const std::vector<std::string>& extra) const {
    writeIndex();
    std::vector<std::string> a = {"entry", "analyze", "--entry", entry_, "--run", out_.string(), "--mode", mode};
    if (!root_.empty()) {
        a.push_back("--root");
        a.push_back(root_.string());
    }
    a.insert(a.end(), extra.begin(), extra.end());
    return evidence(a);
}

Describe describe(const Args& args, const std::string& entry) {
    Describe d;
    mgh::RunSpec spec;
    spec.program = args.evidence.string();
    spec.args = {"entry", "describe", "--entry", entry, "--json"};
    spec.timeoutSeconds = 120.0;
    const auto r = hb::runJson(spec);
    if (r.code() != 0 || !r.hasDoc) return d;
    d.doc = r.doc;
    const JsonValue* cs = at(r.doc, "result.constants");
    if (!cs || cs->kind != JsonValue::Kind::Object) return d;
    for (const auto& [name, c] : cs->members) {
        if (const auto* v = c.find("value")) d.constants[name] = *v;
        if (isTrue(c.find("overridable"))) d.overridable.insert(name);
    }
    d.ok = true;
    return d;
}

const JsonValue* result(const hb::EvidenceRun& r) { return r.hasDoc ? at(r.doc, "result.result") : nullptr; }
std::string errorCode(const hb::EvidenceRun& r) { return r.hasDoc ? str(at(r.doc, "error.code")) : std::string(); }
std::string errorMessage(const hb::EvidenceRun& r) { return r.hasDoc ? str(at(r.doc, "error.message")) : std::string(); }

// --------------------------------------------------------------------------------------------- O10 plantings
namespace {

void copyTree(const fs::path& src, const fs::path& dest) {
    std::error_code ec;
    fs::remove_all(dest, ec);
    fs::create_directories(dest.parent_path(), ec);
    fs::copy(src, dest, fs::copy_options::recursive, ec);
    if (ec) throw std::runtime_error("cannot copy " + src.string() + ": " + ec.message());
}

std::string callRel(long long call) {
    char b[48];
    std::snprintf(b, sizeof b, "recorded/call-%04lld.json", call);
    return b;
}

// The listing lines with one line dropped (call) or kept.
void rewriteIndex(const fs::path& dir, long long dropCall, const std::string& otherRun) {
    const fs::path idx = dir / "recorded" / "index.jsonl";
    std::string text;
    for (const auto& ln : splitLines(readOr(idx))) {
        if (ln.find_first_not_of(" \t") == std::string::npos) continue;
        auto v = parse(ln);
        if (v && dropCall > 0 && integer(v->find("call")) == dropCall) continue;
        std::string out = ln;
        if (!otherRun.empty() && v) {
            const std::string want = "\"run_id\": " + quote(str(v->find("run_id")));
            const auto pos = out.find(want);
            if (pos != std::string::npos) out.replace(pos, want.size(), "\"run_id\": " + quote(otherRun));
        }
        text += out + "\n";
    }
    mgh::writeBytes(idx, text);
}

}  // namespace

fs::path plantCopy(const fs::path& src, const fs::path& dest, Plant kind, long long call) {
    copyTree(src, dest);
    switch (kind) {
    case Plant::Unlisted:
        rewriteIndex(dest, call, std::string());
        break;
    case Plant::HashMismatch: {
        const fs::path f = dest / callRel(call);
        std::string b = readOr(f);
        b += " ";  // one byte more than the listing pins
        mgh::writeBytes(f, b);
        break;
    }
    case Plant::OtherRun:
        rewriteIndex(dest, 0, "another-run");
        break;
    case Plant::Missing: {
        std::error_code ec;
        fs::remove(dest / callRel(call), ec);
        break;
    }
    case Plant::NoListing: {
        std::error_code ec;
        fs::remove(dest / "recorded" / "index.jsonl", ec);
        break;
    }
    }
    return dest;
}

fs::path replaceCall(const fs::path& src, const fs::path& dest, long long call, const std::string& bytes) {
    copyTree(src, dest);
    const std::string rel = callRel(call);
    const std::string old = readOr(dest / rel);
    mgh::writeBytes(dest / rel, bytes);
    const fs::path idx = dest / "recorded" / "index.jsonl";
    std::string text = readOr(idx);
    const std::string from = quote(mgh::sha256Hex(old));
    const auto pos = text.find(from);
    if (pos != std::string::npos) text.replace(pos, from.size(), quote(mgh::sha256Hex(bytes)));
    mgh::writeBytes(idx, text);
    return dest;
}

namespace {

hb::EvidenceRun analyzeFolder(const Args& args, const fs::path& out, const std::string& entry, const std::string& mode,
                              const std::vector<std::string>& extra) {
    std::vector<std::string> a = {"entry", "analyze", "--entry", entry, "--run", out.string(), "--mode", mode};
    a.insert(a.end(), extra.begin(), extra.end());
    a.push_back("--json");
    mgh::RunSpec spec;
    spec.program = args.evidence.string();
    spec.args = a;
    spec.workingDir = out.parent_path().string();
    spec.timeoutSeconds = 900.0;
    return hb::runJson(spec);
}

// The reason appears as a technical failure or an exclusion of the analysis, or as the exit-7 refusal code.
bool refusedAs(const hb::EvidenceRun& r, const std::string& reason) {
    if (r.code() == 7) return errorCode(r) == "entry.refused." + reason;
    if (r.code() != 0 || !r.hasDoc) return false;
    for (const char* key : {"result.technical_failures", "result.exclusions"}) {
        const JsonValue* v = at(r.doc, key);
        if (!v || v->kind != JsonValue::Kind::Array) continue;
        for (const auto& t : v->items)
            if (contains(str(t.find("reason")), reason)) return true;
    }
    return false;
}

}  // namespace

void o10Group(Checks& c, const Args& args, const Run& base, const std::string& entry, const std::string& mode,
              long long call, const std::string& prefix, const std::vector<std::string>& extraAnalyze) {
    base.writeIndex();
    // copies at the same depth as the base folder, so a steps.json "root" relative to the run folder still resolves
    const fs::path parent = base.out().parent_path().parent_path();
    const std::string stem = base.out().parent_path().filename().string() + "-o10-";
    auto at_ = [&](const std::string& name) { return parent / (stem + name) / "out"; };
    struct Case {
        Plant kind;
        const char* name;
        const char* reason;
    };
    const Case cases[] = {{Plant::Unlisted, "unlisted", "recorded.unlisted"},
                          {Plant::HashMismatch, "hash", "recorded.hash_mismatch"},
                          {Plant::Missing, "missing", "recorded.missing"}};
    for (const auto& k : cases) {
        const fs::path d = plantCopy(base.out(), at_(k.name), k.kind, call);
        const auto r = analyzeFolder(args, d, entry, mode, extraAnalyze);
        c.expect(refusedAs(r, k.reason), prefix + "-" + k.name,
                 std::string("O10: ") + k.reason + " of call " + std::to_string(call) +
                     " -> technical failure, exclusion or exit 7: " + r.brief());
    }
    {
        const fs::path d = plantCopy(base.out(), at_("no-listing"), Plant::NoListing, call);
        const auto r = analyzeFolder(args, d, entry, mode, extraAnalyze);
        // An entry on the shared recorded reader (m4) keeps every unread call as a technical failure, so a missing
        // listing is a technical failure there and an exit 7 refusal in the entries that check the listing first.
        c.expect((r.code() == 7 && contains(errorCode(r), "entry.refused.recorded")) || refusedAs(r, "recorded.no_manifest"),
                 prefix + "-no-listing",
                 "O10: no listing -> exit 7 entry.refused.recorded.* or a recorded.no_manifest technical failure: " + r.brief());
    }
    {
        const fs::path d = plantCopy(base.out(), at_("other-run"), Plant::OtherRun, call);
        const auto r = analyzeFolder(args, d, entry, mode, extraAnalyze);
        c.expect(r.code() == 7 && errorCode(r) == "entry.refused.recorded.other_run", prefix + "-other-run",
                 "O10: a listing of another run -> exit 7 entry.refused.recorded.other_run: " + r.brief());
    }
    // The runner's call-log check (the retained run_experiment.call_log_difference, run as a subprocess, T4) on the
    // first three listed calls: a planted extra call and a planted reordered call give their records.
    std::vector<std::string> rows;
    for (const auto& l : base.indexLines()) {
        if (rows.size() == 3) break;
        rows.push_back(l);
    }
    if (rows.size() < 2) {
        c.expect(false, prefix + "-call-log", "O10: fewer than two recorded calls for the call-log plantings");
        return;
    }
    const std::string third = rows.size() > 2 ? rows[2] : rows[1];
    const std::string base3 = "[" + rows[0] + ", " + rows[1] + ", " + third + "]";
    const std::string extra = "[" + rows[0] + ", " + rows[1] + ", " + third + ", " + rows[0] + "]";
    const std::string reord = "[" + rows[1] + ", " + rows[0] + ", " + third + "]";
    const fs::path probe = parent / (stem + "call-log.json");
    mgh::writeBytes(probe, "{\"base\": " + base3 + ", \"extra\": " + extra + ", \"reordered\": " + reord + "}");
    const std::string code =
        "import json,sys,importlib.util as u\n"
        "s=u.spec_from_file_location('rx',sys.argv[1]);m=u.module_from_spec(s);sys.path.insert(0,sys.argv[2]);"
        "s.loader.exec_module(m)\n"
        "d=json.load(open(sys.argv[3],encoding='utf-8'))\n"
        "print(json.dumps({k:(m.call_log_difference(d['base'],d[k]) or {}).get('kind') for k in ('extra','reordered')}))\n";
    mgh::RunSpec spec;
    spec.program = args.python.string();
    spec.args = {"-I", "-c", code, (args.src / "scripts/experiments/run_experiment.py").string(),
                 (args.src / "scripts/experiments").string(), probe.string()};
    spec.timeoutSeconds = 120.0;
    const auto r = hb::runJson(spec);
    c.expect(r.hasDoc && str(r.doc.find("extra")) == "extra" && str(r.doc.find("reordered")) == "reordered",
             prefix + "-call-log", "O10: planted extra and reordered calls give their call-log records: " + r.brief());
}

// ------------------------------------------------------------------------------------------------- EntryRoot
EntryRoot::EntryRoot(const Args& args, const fs::path& tmp, const std::string& entry,
                     const std::map<std::string, std::string>& files)
    : args_(args), tmp_(tmp), root_(tmp / "root"), entry_(entry) {
    std::error_code ec;
    fs::remove_all(tmp_, ec);
    const char* const kExperiments = "docs/lab/round6/experiments-r6.md";
    const std::string text = lf(readOr(args_.src / kExperiments));
    const std::vector<std::string> lines = splitLines(text);
    std::string body, row;
    const std::string rowHead = "| [" + entry + "](#";
    const std::string head = "## " + entry;
    for (std::size_t i = 0; i < lines.size(); ++i) {
        if (row.empty() && lines[i].rfind(rowHead, 0) == 0) row = lines[i];
        const std::string& l = lines[i];
        if (body.empty() && l.rfind(head, 0) == 0 &&
            l.find_first_not_of(" \t\r\f\v", head.size()) == std::string::npos) {
            std::size_t j = i + 1;
            while (j < lines.size() && lines[j].rfind("## ", 0) != 0) ++j;
            for (std::size_t k = i; k < j; ++k) body += lines[k] + (k + 1 < j ? "\n" : "");
            while (!body.empty() && body.back() == '\n') body.pop_back();
        }
    }
    if (body.empty() || row.empty()) {
        freezeMsg_ = "the " + entry + " entry or its Index row is not in " + kExperiments;
        return;
    }
    const std::string top =
        "# Planted experiments file\n\n## Index\n\n| Entry | Title | Weight | Family | Moves | Features | Cost | sha256 |\n"
        "|---|---|---|---|---|---|---|---|\n";
    mgh::writeBytes(root_ / kExperiments, top + row + "\n\n" + body + "\n");
    auto copy = [&](const std::string& rel) { mgh::writeBytes(root_ / rel, readOr(args_.src / rel)); };
    copy("docs/lab/engineering/rounds/round6/claim-table-rules.md");
    copy("tests/fixtures/r6/manifest.json");
    std::string nn = entry.substr(1);
    if (nn.size() < 2) nn = "0" + nn;
    const fs::path folder = args_.src / "scripts" / "experiments" / ("e" + nn);
    for (const auto& de : fs::directory_iterator(folder, ec))
        if (de.is_regular_file() && de.path().extension() == ".py")
            copy("scripts/experiments/e" + nn + "/" + de.path().filename().string());
    for (const auto& [rel, data] : files) mgh::writeBytes(root_ / rel, data);
    mgh::RunSpec spec;
    spec.program = args_.python.string();
    spec.args = {"-I", (args_.src / "scripts/experiments/freeze.py").string(), "--write", "--root", root_.string()};
    spec.workingDir = tmp_.string();
    spec.timeoutSeconds = 300.0;
    const auto r = mgh::run(spec);
    frozen_ = r.exitCode == 0;
    freezeMsg_ = r.out + r.err;
}

fs::path EntryRoot::out() const {
    std::string nn = entry_.substr(1);
    if (nn.size() < 2) nn = "0" + nn;
    return root_ / "out" / "r6-dry" / ("E-" + nn);
}

mgh::RunResult EntryRoot::run(std::optional<JsonValue>& result, const std::vector<std::string>& extra,
                              double timeoutSeconds) const {
    mgh::RunSpec spec;
    spec.program = args_.python.string();
    spec.args = {"-I", (args_.src / "scripts/experiments/run_experiment.py").string(), entry_, "--root", root_.string()};
    if (args_.hasDevBin()) {
        spec.args.push_back("--dev-bin");
        spec.args.push_back(args_.devBin.string());
    }
    spec.args.insert(spec.args.end(), extra.begin(), extra.end());
    spec.workingDir = tmp_.string();
    spec.timeoutSeconds = timeoutSeconds;
    auto r = mgh::run(spec);
    const std::string res = readOr(out() / "result.json");
    result = parse(res);
    return r;
}

// --------------------------------------------------------------------------------------------------- Scratch
Scratch::Scratch(const Args& args, const std::string& name) {
    std::error_code ec;
    fs::path base = args.work.empty() ? fs::temp_directory_path(ec) : args.work;
    std::random_device rd;
    path_ = base / (name + "-" + std::to_string(rd() % 1000000000u));
    fs::remove_all(path_, ec);
    fs::create_directories(path_, ec);
}

Scratch::~Scratch() {
    if (std::getenv("MG_HE_KEEP")) return;
    std::error_code ec;
    fs::remove_all(path_, ec);
}

// --------------------------------------------------------------------------------------------- source checks
std::set<std::string> pythonImports(const std::string& source) {
    std::set<std::string> out;
    for (auto ln : splitLines(source)) {
        const auto first = ln.find_first_not_of(" \t");
        if (first == std::string::npos) continue;
        ln = ln.substr(first);
        auto firstName = [](const std::string& s) {
            std::size_t e = 0;
            while (e < s.size() && (std::isalnum(static_cast<unsigned char>(s[e])) || s[e] == '_')) ++e;
            return s.substr(0, e);
        };
        if (ln.rfind("import ", 0) == 0) {
            std::stringstream ss(ln.substr(7));
            std::string part;
            while (std::getline(ss, part, ',')) {
                const auto f = part.find_first_not_of(" \t");
                if (f != std::string::npos) out.insert(firstName(part.substr(f)));
            }
        } else if (ln.rfind("from ", 0) == 0) {
            const std::string rest = ln.substr(5);
            const auto f = rest.find_first_not_of(" \t");
            if (f != std::string::npos && rest[f] != '.') out.insert(firstName(rest.substr(f)));
        }
    }
    out.erase(std::string());
    return out;
}

void residualStep(Checks& c, const Args& args, const std::string& entryFolder, const std::string& id,
                  const std::vector<std::pair<std::string, std::string>>& env) {
    mgh::RunSpec spec;
    spec.program = args.python.string();
    spec.args = {"-I", (args.src / "tests/r6" / entryFolder / ("residual_" + entryFolder + ".py")).string(),
                 "--evidence", args.evidence.string()};
    spec.env = env;
    spec.workingDir = args.src.string();
    spec.timeoutSeconds = 300.0;
    const auto r = mgh::run(spec);
    std::fwrite(r.out.data(), 1, r.out.size(), stdout);
    std::fflush(stdout);
    const std::string ok = "r6_" + entryFolder + "_residual: OK";
    c.expect(r.exitCode == 0 && contains(r.out, ok), id,
             "residual step " + entryFolder + ": exit " + std::to_string(r.exitCode) + " " + r.err.substr(0, 400));
}

}  // namespace he

namespace he {

// The sha256 of a fixture file with each CR LF read as LF, so a checkout that converts line ends (core.autocrlf on
// Windows) and an LF checkout (Linux, macOS, a worktree without conversion) give the same manifest value.
static std::string lfSha256(const fs::path& p) {
    const std::string raw = readOr(p);
    std::string lf;
    lf.reserve(raw.size());
    for (std::size_t i = 0; i < raw.size(); ++i)
        if (!(raw[i] == 13 && i + 1 < raw.size() && raw[i + 1] == 10)) lf += raw[i];
    return mgh::sha256Hex(lf);
}

void manifestCheck(Checks& c, const Args& args, const std::string& entryFolder, const std::string& id) {
    const fs::path folder = args.src / "tests/r6" / entryFolder / "fixtures";
    const auto doc = parse(readOr(folder / "MANIFEST.json"));
    std::vector<std::string> problems;
    if (!doc || str(doc->find("schema")) != "mg.r7.entry_fixtures/1") problems.push_back("MANIFEST.json missing or not mg.r7.entry_fixtures/1");
    const JsonValue* files = doc ? doc->find("files") : nullptr;
    std::set<std::string> listed;
    for (std::size_t i = 0; files && i < files->items.size(); ++i) {
        const JsonValue& f = files->items[i];
        const std::string path = str(f.find("path")), cls = str(f.find("class"));
        if (!listed.insert(path).second) problems.push_back("listed twice: " + path);
        if (cls != "D" && cls != "S" && cls != "P" && cls != "I") problems.push_back("class not D/S/P/I: " + path);
        if (path.empty() || path.find("..") != std::string::npos || path[0] == '/') {
            problems.push_back("path not repository-relative: " + path);
            continue;
        }
        std::error_code ec;
        if (!fs::is_regular_file(args.src / path, ec)) problems.push_back("listed file missing: " + path);
        else if (lfSha256(args.src / path) != str(f.find("sha256"))) problems.push_back("sha256 differs: " + path);
    }
    std::error_code ec;
    for (auto it = fs::recursive_directory_iterator(folder, ec); !ec && it != fs::recursive_directory_iterator(); it.increment(ec)) {
        if (!it->is_regular_file() || it->path().filename() == "MANIFEST.json") continue;
        const std::string rel = fs::relative(it->path(), args.src, ec).generic_string();
        if (!listed.count(rel)) problems.push_back("file without a manifest row: " + rel);
    }
    std::string text;
    for (std::size_t i = 0; i < problems.size() && i < 5; ++i) text += (i ? "; " : "") + problems[i];
    c.expect(problems.empty(), id, "fixture manifest " + entryFolder + ": " + text);
}

}  // namespace he
