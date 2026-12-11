// studio-cli (MG-866, port of the former tests/cli/studio/core/studio_cli_check.py; MG-662 R6-061): executable-level
// checks of the studio command family through midigenesis_ws (temporary persistent project) and
// midigenesis_studio_core (same input).
//
//   mg_repo_check studio-cli core          --ws EXE --core EXE --song FILE --schema FILE --scratch DIR
//   mg_repo_check studio-cli deterministic --ws EXE --core EXE --song FILE --schema FILE --scratch DIR --transcript FILE
//   mg_repo_check studio-cli parity        --ws EXE --core EXE --song FILE --schema FILE --scratch DIR
//
// Prints "studio_cli_check: OK <mode>" on success; a failed expectation prints "studio_cli_check: FAIL <mode>: <reason>"
// and exits 1. mg_repo_check starts no process: every program run is a job of the R6-277 driver
// (tests/repo_check/drivers/r6-277-jobs.cmake), which empties its own work folder, so the project folders live under
// --scratch/<mode> (emptied when a mode starts). The steps depend on each other, so the check asks for one run per
// driver round and replays the recorded results; project-tree hashes taken between two runs are remembered in the work
// folder so a replay sees the state of the moment they were taken. Offline: runs only the two product executables.
#include <algorithm>
#include <iostream>
#include <map>
#include <optional>
#include <string>
#include <utility>
#include <vector>

#include "midigenesis/core/project.h"  // MG-1026: product SHA-256 (was the oracle copy)
#include "checks/doc_jobs.h"
#include "helpers/py_json.h"
#include "repo_check.h"

namespace mg::repo_check {
namespace {

using py::Value;
using std::string;
using std::vector;

const string kClock = "2026-01-01T00:00:00Z";

struct Fail {
    string msg;
};
struct Pending {};

void expect(bool cond, const string& msg) {
    if (!cond) throw Fail{msg};
}

// Python repr() of bytes.
string bytesRepr(const string& b) {
    const bool single = b.find('\'') != string::npos, dbl = b.find('"') != string::npos;
    const char q = single && !dbl ? '"' : '\'';
    string out = "b";
    out += q;
    static const char* hex = "0123456789abcdef";
    for (char ch : b) {
        const auto c = static_cast<unsigned char>(ch);
        if (ch == '\\') out += "\\\\";
        else if (ch == q) {
            out += '\\';
            out += q;
        } else if (ch == '\t') out += "\\t";
        else if (ch == '\n') out += "\\n";
        else if (ch == '\r') out += "\\r";
        else if (c < 0x20 || c >= 0x7F) {
            out += "\\x";
            out += hex[c >> 4];
            out += hex[c & 15];
        } else out += ch;
    }
    return out + q;
}

string native(fs::path p) {
    p.make_preferred();
    const auto u = p.u8string();
    return string(u.begin(), u.end());
}

struct Res {
    int code = -1;
    string out, err;
};

class Runner {
public:
    Runner(docjobs::Jobs& jobs, string prefix) : jobs_(jobs), prefix_(std::move(prefix)) {}
    string nextId() const { return id(n_ + 1); }
    bool started() const { return jobs_.has(id(1)); }
    bool nextDone() const { return jobs_.has(nextId()); }
    Res run(const vector<string>& argv) {
        const string i = id(++n_);
        const auto r = jobs_.get(i, jobs_.work(), argv, 300);
        if (!r) throw Pending{};
        if (r->timeout) throw Fail{"Command " + py::reprList(argv) + " timed out after 300 seconds"};
        if (r->startFailed) throw Fail{"cannot run " + argv.front() + ": " + r->rcText};
        return {r->exit, r->out, r->err};
    }
    // tree_hashes(root) at this point of the sequence, remembered across driver rounds.
    std::map<string, string> treeHashes(const string& key, const fs::path& root) const {
        const fs::path memo = jobs_.work() / "memo" / (prefix_ + "-" + key + ".txt");
        std::map<string, string> out;
        std::error_code ec;
        if (fs::exists(memo, ec)) {
            for (const auto& line : docjobs::splitNl(docjobs::readBytes(memo))) {
                const auto tab = line.find('\t');
                if (tab != string::npos) out[line.substr(0, tab)] = line.substr(tab + 1);
            }
            return out;
        }
        if (fs::is_directory(root, ec))
            for (const auto& e : fs::recursive_directory_iterator(root, ec))
                if (e.is_regular_file(ec)) out[relPosix(root, e.path())] = mg::sha256Hex(std::string(docjobs::readBytes(e.path())));
        string text;
        for (const auto& [k, v] : out) text += k + "\t" + v + "\n";
        docjobs::writeBytes(memo, text);
        return out;
    }

private:
    string id(int n) const { return prefix_ + "-" + (n < 10 ? "0" : "") + std::to_string(n); }
    docjobs::Jobs& jobs_;
    string prefix_;
    int n_ = 0;
};

// ---------------------------------------------------------------------------------------------- envelope validation
bool typeOk(const Value& v, const string& t) {
    if (t == "object") return v.isObj();
    if (t == "array") return v.isArr();
    if (t == "string") return v.isStr();
    if (t == "boolean") return v.isBool();
    if (t == "null") return v.isNull();
    if (t == "integer") return v.isInt();
    return false;
}

void validate(const Value& v, const Value& schema, const string& at = "$") {
    if (schema.contains("const")) expect(py::eq(v, schema["const"]), at + ": const mismatch");
    if (schema.contains("type")) {
        const Value& t = schema["type"];
        bool ok = false;
        if (t.isArr()) {
            for (const auto& x : t.items()) ok = ok || typeOk(v, x.str());
        } else {
            ok = typeOk(v, t.str());
        }
        expect(ok, at + ": wrong type");
    }
    if (schema.contains("enum")) {
        bool in = false;
        for (const auto& x : schema["enum"].items()) in = in || py::eq(v, x);
        expect(in, at + ": not in enum");
    }
    if (v.isObj()) {
        const Value required = schema.get("required", Value::array());
        for (const auto& k : required.items()) expect(v.contains(k.str()), at + ": missing " + k.str());
        const Value props = schema.get("properties", Value::object());
        for (std::size_t i = 0; i < v.keys().size(); ++i) {
            const string& k = v.keys()[i];
            if (props.contains(k)) {
                validate(v.values()[i], props[k], at + "." + k);
            } else {
                const Value ap = schema.get("additionalProperties", Value::boolean(true));
                expect(!(ap.isBool() && !ap.boolean()), at + ": unexpected key " + k);
            }
        }
    }
    if (v.isArr() && schema.contains("items")) {
        const auto& items = v.items();
        for (std::size_t i = 0; i < items.size(); ++i) validate(items[i], schema["items"], at + "[" + std::to_string(i) + "]");
    }
}

Value envelope(const string& out, const Value& schema) {
    expect(out.size() >= 3 && out.compare(out.size() - 3, 3, "\n}\n") == 0, "stdout must be one JSON document with one trailing newline");
    string err;
    auto doc = py::loads(out, &err);
    if (!doc) throw Fail{err};
    validate(*doc, schema);
    const Value& ok = (*doc)["ok"];
    expect(py::eq(ok, Value::boolean(doc->contains("result"))) && !py::eq(ok, Value::boolean(doc->contains("error"))),
           "ok/result/error exclusivity");
    return *doc;
}

const string& errorCode(const Value& env) { return env["error"]["code"].str(); }

struct Args {
    string mode, ws, core, song, schemaPath, scratch, transcript;
};

fs::path fresh(const Runner& r, const fs::path& scratch, const string& name) {
    const fs::path d = scratch / name;
    if (!r.started()) {
        std::error_code ec;
        fs::remove_all(d, ec);
        fs::create_directories(d, ec);
    }
    return d;
}

void modeCore(const Args& a, const Value& schema, Runner& r) {
    const fs::path work = fresh(r, pathFromUtf8(a.scratch), "core");
    const string proj = native(work / "Song");
    auto res = r.run({a.ws, "create", proj, "--title", "Studio check"});
    expect(res.code == 0, "create failed: " + bytesRepr(res.err));
    // info / snapshot / do on the persistent project
    res = r.run({a.ws, "studio", "info", "--project", proj, "--json"});
    expect(res.code == 0, "info exit " + std::to_string(res.code) + ": " + bytesRepr(res.err));
    const Value info = envelope(res.out, schema);
    const Value head = info["revision"];
    expect(py::eq(info["result"]["head"]["branch"], Value::string("main")) && head.isStr(), "info head");
    res = r.run({a.ws, "studio", "snapshot", "--project", proj, "--json"});
    expect(res.code == 0, "snapshot exit " + std::to_string(res.code) + ": " + bytesRepr(res.err));
    envelope(res.out, schema);
    // dry run of a write command: every project file keeps its sha256
    const string params = R"({"name":"try","kind":"draft","from":"main"})";
    const auto before = r.treeHashes("before-dry-run", work / "Song");
    res = r.run({a.ws, "studio", "do", "branch.create", "--project", proj, "--params", params, "--dry-run", "--json"});
    expect(res.code == 0, "dry run exit " + std::to_string(res.code) + ": " + bytesRepr(res.err));
    const Value dry = envelope(res.out, schema);
    expect(dry["dry_run"].isBool() && dry["dry_run"].boolean() && py::eq(dry["result"]["name"], Value::string("try")), "dry run result");
    const auto after = r.treeHashes("after-dry-run", work / "Song");
    if (before != after) {
        vector<string> diff;
        for (const auto* m : {&before, &after})
            for (const auto& [k, v] : *m) {
                const auto* other = m == &before ? &after : &before;
                const auto it = other->find(k);
                if (it == other->end() || it->second != v) diff.push_back("(" + py::reprString(k) + ", " + py::reprString(v) + ")");
            }
        std::sort(diff.begin(), diff.end());
        throw Fail{"dry run changed project files: [" + docjobs::join(diff, ", ") + "]"};
    }
    // the branch does not exist after the dry run; the real run creates it with the same exit code
    res = r.run({a.ws, "studio", "do", "branch.list", "--project", proj, "--json"});
    bool noTry = res.code == 0;
    if (noTry) {
        const Value listed = envelope(res.out, schema);  // a named value: the loop must not range over a temporary
        for (const auto& b : listed["result"]["branches"].items()) noTry = noTry && !py::eq(b["name"], Value::string("try"));
    }
    expect(noTry, "dry run persisted a branch");
    res = r.run({a.ws, "studio", "do", "branch.create", "--project", proj, "--params", params, "--json"});
    expect(res.code == 0, "real run exit " + std::to_string(res.code) + ": " + bytesRepr(res.err));
    const Value real = envelope(res.out, schema);
    expect(real["dry_run"].isBool() && !real["dry_run"].boolean() && py::eq(real["result"]["name"], Value::string("try")),
           "real run result");
    res = r.run({a.ws, "studio", "do", "branch.list", "--project", proj, "--json"});
    bool hasTry = false;
    const Value listedAfter = envelope(res.out, schema);
    for (const auto& b : listedAfter["result"]["branches"].items()) hasTry = hasTry || py::eq(b["name"], Value::string("try"));
    expect(hasTry, "real run did not create the branch");
    // dry run of the same (now duplicate) command gives the real run's refusal code
    const auto dryDup = r.run({a.ws, "studio", "do", "branch.create", "--project", proj, "--params", params, "--dry-run", "--json"});
    const auto realDup = r.run({a.ws, "studio", "do", "branch.create", "--project", proj, "--params", params, "--json"});
    expect(dryDup.code == realDup.code && realDup.code != 0,
           "dry/real refusal codes differ: " + std::to_string(dryDup.code) + " vs " + std::to_string(realDup.code));
    expect(errorCode(envelope(dryDup.out, schema)) == errorCode(envelope(realDup.out, schema)), "dry/real error codes differ");
    // stale base revision: 7, nothing written
    const auto before2 = r.treeHashes("before-stale", work / "Song");
    res = r.run({a.ws, "studio", "info", "--project", proj, "--base-revision", "rev_00000000000000000000000000", "--json"});
    expect(res.code == 7 && errorCode(envelope(res.out, schema)) == "ws.service.stale", "stale base revision exit " + std::to_string(res.code));
    res = r.run({a.ws, "studio", "info", "--project", proj, "--base-revision", head.str(), "--json"});
    expect(res.code == 0, "matching base revision refused");
    // Read commands open SQLite read-only: the database and lock files keep their bytes (the -wal/-shm companion files
    // are SQLite's own and may change, docs/cli/README.md "Safety rules").
    const auto after2 = r.treeHashes("after-stale", work / "Song");
    for (const string k : {"workspace.sqlite", "workspace.lock"}) {
        const auto x = before2.find(k), y = after2.find(k);
        const bool same = (x == before2.end() && y == after2.end()) ||
                          (x != before2.end() && y != after2.end() && x->second == y->second);
        expect(same, "read commands changed " + k);
    }
    // existing output: 7, file unchanged; output inside the project: 7
    const fs::path existing = work / "exists.mid";
    if (!r.nextDone()) docjobs::writeBytes(existing, "keep");  // written once, before the run that must refuse to overwrite it
    res = r.run({a.ws, "studio", "snapshot", "--project", proj, "--out", native(existing), "--json"});
    expect(res.code == 7 && errorCode(envelope(res.out, schema)) == "studio.output.exists" && docjobs::readBytes(existing) == "keep",
           "existing output not refused");
    res = r.run({a.ws, "studio", "snapshot", "--project", proj, "--out", native(work / "Song" / "inside.mid"), "--json"});
    expect(res.code == 7 && errorCode(envelope(res.out, schema)) == "studio.output.inside_project", "output inside project not refused");
    // unknown command 2, not a workspace 3, Qt-free host refuses --project with 7
    res = r.run({a.ws, "studio", "nope", "--project", proj, "--json"});
    expect(res.code == 2 && errorCode(envelope(res.out, schema)) == "studio.usage.unknown_command", "unknown command");
    res = r.run({a.ws, "studio", "info", "--project", native(work / "missing"), "--json"});
    expect(res.code == 3, "missing project exit " + std::to_string(res.code));
    res = r.run({a.core, "studio", "info", "--project", proj, "--json"});
    expect(res.code == 7 && errorCode(envelope(res.out, schema)) == "studio.host.no_persistent_store", "core host --project");
    std::cout << "studio_cli_check: OK core\n";
}

void modeDeterministic(const Args& a, const Value& schema, Runner& r) {
    const fs::path work = fresh(r, pathFromUtf8(a.scratch), "deterministic");
    vector<string> lines = {"# cli.r6_studio_deterministic transcript (MG-662); clock " + kClock + ", seed 7, song " +
                            utf8(pathFromUtf8(a.song).filename())};
    for (const auto& [host, exe] : {std::pair<string, string>{"midigenesis_ws", a.ws}, {"midigenesis_studio_core", a.core}}) {
        struct RunOut {
            vector<string> outs;
            string score, mid;
        };
        vector<RunOut> runs;
        for (int i = 1; i <= 2; ++i) {
            const fs::path d = work / host / ("run" + std::to_string(i));
            std::error_code ec;
            fs::create_directories(d, ec);
            RunOut ro;
            const vector<vector<string>> steps = {
                {"info"},
                {"snapshot", "--out", native(d / "score.json")},
                {"snapshot", "--out", native(d / "song.mid")},
                {"do", "branch.create", "--params", R"({"name":"alt","kind":"alternative","from":"main"})"},
                {"do", "history.list", "--params", R"({"branch":"main","limit":5})"}};
            for (const auto& args : steps) {
                vector<string> argv = {exe, "studio"};
                argv.insert(argv.end(), args.begin(), args.end());
                for (const string& x : {string("--input"), a.song, string("--json"), string("--clock"), kClock, string("--seed"), string("7")})
                    argv.push_back(x);
                const auto res = r.run(argv);
                expect(res.code == 0, host + " " + args[0] + " exit " + std::to_string(res.code) + ": " + bytesRepr(res.err));
                envelope(res.out, schema);
                ro.outs.push_back(res.out);
            }
            ro.score = docjobs::readBytes(d / "score.json");
            ro.mid = docjobs::readBytes(d / "song.mid");
            runs.push_back(ro);
        }
        const auto& o1 = runs[0].outs;
        const auto& o2 = runs[1].outs;
        for (std::size_t k = 0; k < o1.size() && k < o2.size(); ++k)
            expect(o1[k] == o2[k], host + ": stdout of step " + std::to_string(k) + " differs between two identical runs");
        expect(runs[0].score == runs[1].score, host + ": score JSON differs between two identical runs");
        expect(runs[0].mid == runs[1].mid, host + ": SMF differs between two identical runs");
        expect(o1[0].find("createdAt") != string::npos && o1[0].find(kClock.substr(0, 19)) != string::npos,
               host + ": timestamps are not taken from --clock");
        string joined;
        for (const auto& o : o1) joined += o;
        lines.push_back(host + ": 2 runs x 5 commands, stdout sha256 " + mg::sha256Hex(std::string(joined)) + ", score.json sha256 " +
                        mg::sha256Hex(std::string(runs[0].score)) + ", song.mid sha256 " + mg::sha256Hex(std::string(runs[0].mid)) + ": identical");
    }
    // Two read runs on one persistent project are identical too.
    const string proj = native(work / "Song");
    expect(r.run({a.ws, "create", proj, "--title", "Det"}).code == 0, "create failed");
    const auto r1 = r.run({a.ws, "studio", "info", "--project", proj, "--json"});
    const auto r2 = r.run({a.ws, "studio", "info", "--project", proj, "--json"});
    expect(r1.code == 0 && r1.out == r2.out, "two read runs on one project differ");
    lines.push_back("midigenesis_ws --project: 2 info runs identical");
    // Invalid --clock and --seed: usage 2, nothing written.
    const vector<std::pair<string, string>> bads = {
        {"--clock", "yesterday"}, {"--clock", "2026-01-01T00:00:00+01:00"}, {"--seed", "-1"}, {"--seed", "x7"}};
    for (const auto& [opt, val] : bads) {
        const fs::path outFile = work / "bad.json";
        const string shown = "(" + py::reprString(opt) + ", " + py::reprString(val) + ")";
        const auto res = r.run({a.core, "studio", "snapshot", "--input", a.song, "--out", native(outFile), "--json", opt, val});
        std::error_code ec;
        expect(res.code == 2 && !fs::exists(outFile, ec), "invalid " + shown + " not refused with 2");
        expect(py::startsWith(errorCode(envelope(res.out, schema)), "studio.usage."), "invalid " + shown + " code");
    }
    lines.push_back("invalid --clock/--seed: exit 2, nothing written (4 cases)");
    docjobs::writeBytes(pathFromUtf8(a.transcript), docjobs::join(lines, "\n") + "\n");
    std::cout << "studio_cli_check: OK deterministic\n";
}

void modeParity(const Args& a, const Value& schema, Runner& r) {
    const fs::path work = fresh(r, pathFromUtf8(a.scratch), "parity");
    std::map<string, std::pair<string, string>> outs;
    for (const auto& [host, exe] : {std::pair<string, string>{"ws", a.ws}, {"core", a.core}}) {
        const fs::path target = work / (host + ".mid");
        const auto res = r.run({exe, "studio", "snapshot", "--input", a.song, "--out", native(target), "--json", "--clock", kClock,
                                "--seed", "11"});
        expect(res.code == 0, host + " realise exit " + std::to_string(res.code) + ": " + bytesRepr(res.err));
        envelope(res.out, schema);
        outs[host] = {res.out, docjobs::readBytes(target)};
    }
    expect(outs["ws"].first == outs["core"].first, "stdout of the realise command differs between the two hosts");
    expect(outs["ws"].second == outs["core"].second, "SMF of the realise command differs between the two hosts");
    expect(outs["ws"].second.compare(0, 4, "MThd") == 0, "the realised file is not an SMF");
    // Text mode output is identical too.
    const auto t1 = r.run({a.ws, "studio", "info", "--input", a.song, "--clock", kClock, "--seed", "11"});
    const auto t2 = r.run({a.core, "studio", "info", "--input", a.song, "--clock", kClock, "--seed", "11"});
    expect(t1.code == 0 && t1.out == t2.out, "text output differs between the two hosts");
    // --version --json: the R6-003 fields through the same helper.
    const auto v1 = r.run({a.core, "--version", "--json"});
    const auto v2 = r.run({a.ws, "--version", "--json"});
    expect(v1.code == 0 && v2.code == 0, "--version --json failed");
    string err;
    const auto obj = py::loads(v1.out, &err);
    if (!obj) throw Fail{err};
    for (const char* k : {"compiler", "fpMode", "buildType", "engineVersion", "sourceCommit", "qt"})
        expect(obj->contains(k), string("--version --json lacks ") + k);
    expect(v1.out == v2.out, "midigenesis_studio_core and midigenesis_ws print different build provenance");
    std::cout << "studio_cli_check: OK parity\n";
}

void usage() {
    std::cout << "usage: mg_repo_check studio-cli {core,deterministic,parity} --ws WS --core CORE --song SONG --schema SCHEMA "
                 "--scratch SCRATCH [--transcript TRANSCRIPT]\n";
}

int run(const Context& ctx) {
    vector<string> args = ctx.args;
    docjobs::Jobs jobs = docjobs::Jobs::fromArgs(args);
    Args a;
    std::map<string, string*> opts = {{"--ws", &a.ws},         {"--core", &a.core},       {"--song", &a.song},
                                      {"--schema", &a.schemaPath}, {"--scratch", &a.scratch}, {"--transcript", &a.transcript}};
    for (std::size_t i = 0; i < args.size(); ++i) {
        const auto it = opts.find(args[i]);
        if (it != opts.end() && i + 1 < args.size()) {
            *it->second = args[++i];
        } else if (a.mode.empty() && (args[i] == "core" || args[i] == "deterministic" || args[i] == "parity")) {
            a.mode = args[i];
        } else {
            usage();
            return kExitError;
        }
    }
    if (a.mode.empty() || a.ws.empty() || a.core.empty() || a.song.empty() || a.schemaPath.empty() || a.scratch.empty() ||
        (a.mode == "deterministic" && a.transcript.empty())) {
        usage();
        return kExitError;
    }
    if (!jobs.enabled()) {
        std::cout << "studio-cli: program runs need the CMake driver (--work)\n";
        return kExitError;
    }
    const auto schemaText = py::readText(pathFromUtf8(a.schemaPath));
    std::optional<Value> schema = schemaText ? py::loads(*schemaText) : std::nullopt;
    if (!schema) {
        std::cout << "studio_cli_check: FAIL " << a.mode << ": cannot read the schema " << a.schemaPath << "\n";
        return kExitDefects;
    }
    Runner r(jobs, a.mode);
    try {
        if (a.mode == "core") modeCore(a, *schema, r);
        else if (a.mode == "deterministic") modeDeterministic(a, *schema, r);
        else modeParity(a, *schema, r);
    } catch (const Pending&) {
        return jobs.flush();
    } catch (const Fail& f) {
        std::cout << "studio_cli_check: FAIL " << a.mode << ": " << f.msg << "\n";
        return kExitDefects;
    } catch (const std::exception& e) {
        std::cout << "studio_cli_check: FAIL " << a.mode << ": " << e.what() << "\n";
        return kExitDefects;
    }
    return kExitOk;
}

// Self-test (no program runs): the envelope validator and bytes repr on planted documents.
void selfTest(Cases& c, const Context& ctx) {
    const auto text = py::readText(ctx.root / "docs" / "cli" / "schema" / "studio-envelope.schema.json");
    const auto schema = text ? py::loads(*text) : std::nullopt;
    if (!schema) {
        c.expect("schema", false, "docs/cli/schema/studio-envelope.schema.json not readable");
        return;
    }
    const auto verdict = [&](const string& doc) -> string {
        try {
            envelope(doc, *schema);
            return "ok";
        } catch (const Fail& f) {
            return f.msg;
        } catch (const std::exception& e) {
            return e.what();
        }
    };
    const string good =
        "{\n  \"schema\": \"mg.studio.cli/1\",\n  \"command\": \"info\",\n  \"ok\": true,\n  \"result\": {},\n  \"revision\": null,\n"
        "  \"content_hash\": null,\n  \"warnings\": [],\n  \"dry_run\": false\n}\n";
    c.expect("valid envelope", verdict(good) == "ok", verdict(good));
    c.expect("trailing newline", verdict(good.substr(0, good.size() - 1)) == "stdout must be one JSON document with one trailing newline");
    c.expect("const", verdict(docjobs::replaceAll(good, "mg.studio.cli/1", "mg.studio.cli/2")) == "$.schema: const mismatch");
    c.expect("unexpected key", verdict(docjobs::replaceAll(good, "\"ok\": true,", "\"ok\": true,\n  \"extra\": 1,")) == "$: unexpected key extra");
    c.expect("wrong type", verdict(docjobs::replaceAll(good, "\"warnings\": []", "\"warnings\": [1]")) == "$.warnings[0]: wrong type");
    c.expect("missing", verdict(docjobs::replaceAll(good, "  \"dry_run\": false\n", "  \"dry_run\": false,\n  \"x\": 0\n")) != "ok");
    c.expect("exclusivity", verdict(docjobs::replaceAll(good, "\"ok\": true", "\"ok\": false")) == "ok/result/error exclusivity");
    c.expect("bytes repr", bytesRepr("a'\n\x01") == "b\"a'\\n\\x01\"", bytesRepr("a'\n\x01"));
}

}  // namespace

MG_REPO_CHECK(studio_cli, "studio-cli",
              "MG-662: studio command family through midigenesis_ws and midigenesis_studio_core (core|deterministic|parity)",
              run, selfTest);

}  // namespace mg::repo_check
