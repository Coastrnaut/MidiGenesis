// MG-3657: `midigenesis factory post|state|deliver|binding-check` (and MG-3680 `factory reprove`) (specs/3657-mg-3657-factory-post/contracts/factory-cli.md). The song
// factory post-step over one model reply, the song's append-only change events and the record checker. Offline: no
// provider, network or child process. Exit codes: 0 ready (or clean), 5 held (or a record mismatch), 2 usage, 3 input or
// output problem. The brief and pool commands of the factory (MG-3653) live in their own file.
#include <cstdint>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <sstream>
#include <map>
#include <set>
#include <limits>
#include <string>
#include <vector>

#include "midigenesis/ai/arm_envelope.h"
#include "midigenesis/core/fs.h"
#include "midigenesis/core/json.h"
#include "midigenesis/core/option_number.h"
#include "midigenesis/core/output_files.h"
#include "midigenesis/core/project.h"
#include "midigenesis/mgl/chart_check.h"
#include "midigenesis/orchestration/factory_parity.h"
#include "midigenesis/orchestration/factory_post.h"
#include "midigenesis/orchestration/factory_reprove.h"
#include "midigenesis/orchestration/factory_provenance.h"
#include "midigenesis/orchestration/factory_takes.h"
#include "midigenesis/core/platform.h"
#include "command_usage.h"

#ifdef _WIN32
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#elif defined(__APPLE__)
#include <mach-o/dyld.h>
#endif

using namespace mg;
namespace fp = mg::orch::factory;

void writeFactoryPostUsage(std::ostream& os) {
    os << "usage:\n"
                 "  midigenesis factory post REPLY.txt --dialect funk|industrial --song DIR [--number NNN]\n"
                 "      [--kind first|join|repair|hand|rebuild] [--parent-attempt N] [--author AUTHOR] [--reason TEXT]\n"
                 "      [--owner-order REF] [--catalogue FILE_OR_DIR]... [--parent PARENT.mgchart --binding BINDING.json\n"
                 "      [--coverage RECEIPT.json]] [--pin NAME=FILE]... [--credit TEXT] [--rules judge-400|judge-strict]\n"
                 "      [--keymap KIT.json | --genre-keymap] [--require-sound] [--trace TRACE.json] [--json]\n"
                 "      (check, MIDI with every lane, judge guards, likeness, accept/coverage binding; a new attempt folder;\n"
                 "       exit 0 ready, 5 held)\n"
                 "      (DIR is an MG-3659 song record: midigenesis factory record init; overrides and hand edits are record\n"
                 "       events: midigenesis factory record event DIR --kind override|hand_edit ... --data {\"rule\",\"attempt\"})\n"
                 "  midigenesis factory deliver SONGDIR --album DIR --run RUNDIR [--idea TEXT] [--author AUTHOR] [--index FILE [--index-root DIR]\n"
                 "      [--label TEXT] [--workflow TEXT] [--model TEXT] [--arm TEXT]] [--prints FILE] [--prompt FILE] [--json]\n"
                 "      (a ready song to its album folder, write-once, inside the arm's run folder only; exit 5 held, outside the run folder, mismatched, foreign folder or print duplicate)\n"
                 "  midigenesis factory binding-check BINDING --chart FILE --midi FILE [--rules-stamp STAMP] [--constants-sha256 HEX]\n"
                 "      [--coverage RECEIPT] [--require-coverage] [--verdict FILE] [--json]   (mg.binding/1; exit 0 bound, 5 refused)\n"
                 "  midigenesis factory parity --catalogue DIR --status FILE --profile funk|industrial [--overrides FILE]\n"
                 "      [--reason-map FILE] [--prints FILE] [--catalogue ...]... [--rules judge-400|judge-strict]\n"
                 "      [--fake-run DIR --expected FILE] --out REPORT.json [--json]\n"
                 "      (MG-3666 parity proof: re-judge a delivered catalogue against its status table, and count a batch run\n"
                 "       against an expected record; no model call; exit 0 clean, 5 a difference or missing song)\n"
                 "  midigenesis factory state DIR [--json]   (ready, held or delivered; exit 0 ready or delivered, 5 held or a record problem)\n"
                 "  midigenesis factory takes DIR [--json]   (MG-3031: each attempt's take or its no-output reason, attempt folders\n"
                 "      only; exit 0 clean, 5 a take missing, changed or unreadable)\n"
                 "  midigenesis factory reprove --plan PLAN.json --out DIR [--json]   (MG-3680: re-run the post-step on archived replies and\n"
                 "      re-build title steps, no model call; DIR/reprove.json; exit 0 all reproved, 5 any quarantined)\n"
                 "  midigenesis factory provenance check RECORD --chart F [--midi F] [--parent-record F] [--json]\n"
                 "  midigenesis factory provenance step --parent-record F --operation NAME --before-chart F --after-chart F\n"
                 "      [--before-midi F --after-midi F] --out F [--json]\n"
                 "  midigenesis factory provenance historical --inventory TSV --out F [--json]   (MG-3686: per-parent provenance\n"
                 "      records; check exit 0 ok, 5 provenance_changed|provenance_mismatch|provenance_chain)\n";
}

namespace {

struct Parsed {
    std::vector<std::string> positional;
    std::map<std::string, std::vector<std::string>> values;
    std::set<std::string> flags;
    std::string error;
    std::string one(const std::string& k) const {
        auto it = values.find(k);
        return it == values.end() || it->second.empty() ? std::string() : it->second.back();
    }
    bool has(const std::string& k) const { return values.count(k) > 0; }
};

Parsed parse(int argc, char** argv, int from, const std::set<std::string>& valueOpts, const std::set<std::string>& multi,
             const std::set<std::string>& flagOpts) {
    Parsed p;
    for (int i = from; i < argc; ++i) {
        const std::string a = argv[i];
        if (a.rfind("--", 0) == 0) {
            const std::string k = a.substr(2);
            if (flagOpts.count(k)) { p.flags.insert(k); continue; }
            if (!valueOpts.count(k) && !multi.count(k)) { p.error = "unknown option " + a; return p; }
            if (i + 1 >= argc) { p.error = a + " needs a value"; return p; }
            if (!multi.count(k) && p.values.count(k)) { p.error = a + " given twice"; return p; }
            p.values[k].push_back(argv[++i]);
        } else {
            p.positional.push_back(a);
        }
    }
    return p;
}

int usageFactory() {
    writeFactoryPostUsage(std::cout);
    return 2;
}

int fail(const Error& e) {
    std::cerr << "error: [" << e.code << "] " << e.message << "\n";
    if (e.code == "factory.usage") return 2;
    if (e.code.rfind("factory.record_", 0) == 0) return 5;
    return 3;
}
int usageError(const std::string& m) {
    std::cerr << "error: [factory.usage] " << m << " (run midigenesis factory for the usage)\n";
    return 2;
}

std::string codes(const Json& reasons) {
    std::string out;
    for (const auto& r : reasons.asArray()) out += (out.empty() ? "" : " ") + r["code"].asString();
    return out;
}

int cmdPost(int argc, char** argv) {
    const auto p = parse(argc, argv, 3,
                         {"dialect", "song", "number", "kind", "parent-attempt", "author", "reason", "owner-order", "parent", "binding",
                          "coverage", "credit", "rules", "keymap", "trace"},
                         {"catalogue", "pin"}, {"json", "require-sound", "genre-keymap"});
    if (!p.error.empty()) return usageError(p.error);
    if (p.positional.size() != 1) return usageError("factory post takes one reply file");
    const auto dialect = chart::dialectFromName(p.one("dialect"));
    if (!dialect) return usageError("--dialect funk|industrial is required");
    if (p.one("song").empty()) return usageError("--song DIR is required");
    fp::PostOptions o;
    o.reply = p.positional[0];
    o.songDir = p.one("song");
    o.number = p.one("number");
    o.dialect = *dialect;
    if (p.has("kind")) o.kind = p.one("kind");
    if (p.has("parent-attempt")) {
        const auto n = readWhole("--parent-attempt", p.one("parent-attempt"), 0, static_cast<std::uint64_t>(std::numeric_limits<int>::max()));  // MG-4870
        if (!n.ok()) return usageError(n.error().message);
        o.parentAttempt = static_cast<int>(n.value());
    }
    o.author = p.one("author");
    o.reason = p.one("reason");
    o.ownerOrder = p.one("owner-order");
    if (p.has("credit")) o.credit = p.one("credit");
    if (p.has("rules")) o.rules = p.one("rules");
    if (auto it = p.values.find("catalogue"); it != p.values.end()) o.catalogues = it->second;
    o.parentChart = p.one("parent");
    o.binding = p.one("binding");
    o.coverage = p.one("coverage");
    o.keymap = p.one("keymap");  // MG-3678
    o.trace = p.one("trace");    // MG-3689
    o.requireSound = p.flags.count("require-sound") > 0;
    o.genreKeymap = p.flags.count("genre-keymap") > 0;  // MG-3688
    if (auto it = p.values.find("pin"); it != p.values.end())
        for (const auto& pin : it->second) {
            const auto eq = pin.find('=');
            if (eq == std::string::npos || eq == 0 || eq + 1 == pin.size()) return usageError("--pin takes NAME=FILE");
            o.pins.emplace_back(pin.substr(0, eq), pin.substr(eq + 1));
        }
    auto r = fp::postReply(o);
    if (!r.ok()) return fail(r.error());
    const auto& rec = r.value().record;
    for (const auto& w : r.value().warnings) std::cerr << "warning: " << w << "\n";  // MG-3912
    if (p.flags.count("json")) std::cout << rec.dump(1) << "\n";
    else {
        std::cout << "factory post " << rec["number"].asString() << " attempt " << r.value().attempt << " " << rec["state"].asString()
                  << (r.value().ready ? "" : " " + codes(rec["reasons"])) << "\n";
        if (rec["remarks"].isArray())  // MG-4204, MG-4253: a remark holds nothing; MG-4188: a mark with no effect is a note
            for (const auto& m : rec["remarks"].asArray())
                std::cout << (chart::isUnplayedControlCode(m["code"].asString()) ? "note " : "remark ") << m["code"].asString() << ": "
                          << m["message"].asString() << "\n";
    }
    return r.value().ready ? 0 : 5;
}

int cmdDeliver(int argc, char** argv) {
    const auto p = parse(argc, argv, 3, {"album", "run", "idea", "author", "index", "index-root", "label", "workflow", "model", "arm", "prints", "prompt"}, {}, {"json"});
    if (!p.error.empty()) return usageError(p.error);
    if (p.positional.size() != 1) return usageError("factory deliver takes one song folder");
    if (p.one("album").empty() || p.one("run").empty()) return usageError("--album DIR and --run DIR are required");
    fp::DeliverOptions o;
    o.songDir = p.positional[0];
    o.album = p.one("album");
    o.run = p.one("run");
    o.idea = p.one("idea");
    o.author = p.one("author");
    o.index = p.one("index");
    o.indexRoot = p.one("index-root");
    o.label = p.one("label");
    o.workflow = p.one("workflow");
    o.model = p.one("model");
    o.arm = p.one("arm");
    o.prints = p.one("prints");
    o.prompt = p.one("prompt");
    auto r = fp::deliverSong(o);
    if (!r.ok()) {
        const auto& c = r.error().code;
        if (c == "factory.deliver.held" || c == "factory.folder_foreign" || c == "factory.prints.duplicate" ||
            c == "factory.deliver.outside_run" || c == "factory.deliver.out_repo") {
            std::cerr << "error: [" << c << "] " << r.error().message << "\n";
            return 5;
        }
        return fail(r.error());
    }
    if (p.flags.count("json")) {
        Json out = r.value().record;
        out["state"] = r.value().state;
        out["path"] = r.value().folder;
        if (!r.value().putBack.empty()) {  // MG-4777
            Json back = Json::array();
            for (const auto& x : r.value().putBack) back.push(Json(x));
            out["put_back"] = back;
        }
        std::cout << out.dump(1) << "\n";
    } else {
        std::cout << "factory deliver " << r.value().state << " " << r.value().folder << "\n";
        std::string back;
        for (const auto& x : r.value().putBack) back += (back.empty() ? "" : ", ") + x;
        if (!back.empty()) std::cout << "put back what was missing: " << back << "\n";
    }
    return 0;
}

int cmdBindingCheck(int argc, char** argv) {
    const auto p = parse(argc, argv, 3, {"chart", "midi", "rules-stamp", "constants-sha256", "coverage", "verdict"}, {}, {"json", "require-coverage"});
    if (!p.error.empty()) return usageError(p.error);
    if (p.positional.size() != 1) return usageError("factory binding-check takes one binding file");
    if (p.one("chart").empty() || p.one("midi").empty()) return usageError("--chart FILE and --midi FILE are required");
    auto hash = [](const std::string& path, std::string& out) -> int {
        if (path.empty()) return 0;
        auto h = fp::fileSha256(path);
        if (!h.ok()) {
            std::cerr << "error: [factory.io] cannot read " << path << "\n";
            return 3;
        }
        out = h.value();
        return 0;
    };
    fp::BindingCheckOptions o;
    o.rulesStamp = p.one("rules-stamp");
    o.constantsSha256 = p.one("constants-sha256");
    o.requireCoverage = p.flags.count("require-coverage") > 0;
    if (int rc = hash(p.one("chart"), o.chartSha256) | hash(p.one("midi"), o.midiSha256) | hash(p.one("verdict"), o.verdictSha256); rc) return 3;
    // A named receipt that is missing on disk is binding.receipt_missing, not a file error.
    if (!p.one("coverage").empty()) {
        auto h = fp::fileSha256(p.one("coverage"));
        if (!h.ok() || h.value().empty()) {
            std::cerr << "error: [binding.receipt_missing] the coverage receipt " << p.one("coverage") << " is missing\n";
            return 5;
        }
        o.coverageSha256 = h.value();
    }
    auto text = readText(p.positional[0]);
    if (!text.ok()) {
        std::cerr << "error: [factory.io] cannot read " << p.positional[0] << "\n";
        return 3;
    }
    auto j = Json::parse(text.value());
    const fp::BindingCheck r = fp::checkBinding(j.ok() ? j.value() : Json(), o);
    if (p.flags.count("json")) {
        Json out = Json::object();
        out["bound"] = r.bound;
        out["code"] = r.code.empty() ? Json() : Json(r.code);
        out["message"] = r.message;
        out["credit_label"] = r.label;
        out["outcome"] = r.outcome;
        std::cout << out.dump(1) << "\n";
    }
    if (!r.bound) {
        std::cerr << "error: [" << r.code << "] " << r.message << "\n";
        return 5;
    }
    if (!p.flags.count("json")) std::cout << "bound " << r.label << "\n";
    return 0;
}

int cmdState(int argc, char** argv) {
    const auto p = parse(argc, argv, 3, {}, {}, {"json"});
    if (!p.error.empty()) return usageError(p.error);
    if (p.positional.size() != 1) return usageError("factory state takes one song folder");
    auto r = fp::checkSong(p.positional[0]);
    if (!r.ok()) return fail(r.error());
    const Json& c = r.value();
    if (p.flags.count("json")) std::cout << c.dump(1) << "\n";
    else {
        std::cout << "factory state " << c["state"].asString() << (c["ok"].asBool() ? "" : " (record problems)") << " " << codes(c["reasons"]) << "\n";
        for (const auto& x : c["problems"].asArray()) std::cout << x["code"].asString() << ": " << x["detail"].asString() << "\n";
    }
    if (!c["ok"].asBool()) {
        std::cerr << "error: [" << c["problems"].asArray().front()["code"].asString() << "] " << c["problems"].asArray().front()["detail"].asString()
                  << "\n";
        return 5;
    }
    return c["state"].asString() == "held" ? 5 : 0;
}

// MG-3031: factory takes DIR [--json].
int cmdTakes(int argc, char** argv) {
    const auto p = parse(argc, argv, 3, {}, {}, {"json"});
    if (!p.error.empty()) return usageError(p.error);
    if (p.positional.size() != 1) return usageError("factory takes takes one song folder");
    auto r = fp::takeHistory(p.positional[0]);
    if (!r.ok()) return fail(r.error());
    const fp::TakeHistory& h = r.value();
    if (p.flags.count("json")) {
        std::cout << h.toJson(pathToUtf8(pathFromUtf8(p.positional[0]).filename())).dump(1) << "\n";
    } else {
        for (const auto& t : h.attempts) {
            std::string details;
            for (const auto& d : t.details) details += " " + d;
            if (t.path) std::cout << "attempt " << t.attempt << " take " << *t.path << " " << *t.sha256 << details << "\n";
            else std::cout << "attempt " << t.attempt << " no take " << *t.reason << details << "\n";
        }
        std::cout << "factory takes " << h.attempts.size() << " attempts, " << (h.clean ? "clean" : "not clean")
                  << " (attempt folders only; the event log is checked by factory state)\n";
    }
    if (!h.clean) {
        for (const auto& t : h.attempts)
            if (t.reason && *t.reason != fp::kTakeNotPosted && *t.reason != fp::kTakeNotBuilt) {
                std::cerr << "error: [" << *t.reason << "] attempt " << t.attempt << " has no usable take\n";
                break;
            }
        return 5;
    }
    return 0;
}

// MG-3680: factory reprove --plan FILE --out DIR [--json].
int cmdReprove(int argc, char** argv) {
    const auto p = parse(argc, argv, 3, {"plan", "out"}, {}, {"json"});
    if (!p.error.empty()) return usageError(p.error);
    if (!p.positional.empty()) return usageError("factory reprove takes no positional arguments");
    fp::ReproveOptions o;
    o.plan = p.one("plan");
    o.out = p.one("out");
    if (o.plan.empty() || o.out.empty()) return usageError("factory reprove needs --plan FILE and --out DIR");
    o.reprovedBy = mg::envelope::thisBuild(mg::envelope::programSha256(pathFromUtf8(argv[0])));
    auto r = fp::reprove(o);
    if (!r.ok()) return fail(r.error());
    const Json& rep = r.value().report;
    if (p.flags.count("json")) {
        std::cout << rep.dump(1) << "\n";
    } else {
        for (const auto& x : rep["results"].asArray()) {
            std::string cs;
            for (const auto& c : x["codes"].asArray()) cs += (cs.empty() ? "" : ",") + c["code"].asString();
            std::cout << "reprove " << x["item"].asString() << (x["attempt"].isInt() ? " attempt " + std::to_string(x["attempt"].asInt()) : "")
                      << " " << x["state"].asString() << (cs.empty() ? "" : " " + cs) << "\n";
        }
        std::cout << "reprove: " << r.value().reproved << " reproved, " << r.value().quarantined << " quarantined, " << r.value().splits
                  << " build splits -> " << o.out << "/reprove.json\n";
    }
    return r.value().quarantined > 0 ? 5 : 0;
}

}  // namespace

// Dispatched from main.cpp for `factory post|state|deliver|binding-check`.
// MG-3666: factory parity. Each --catalogue starts a group; --status, --profile, --overrides, --reason-map and --prints
// that follow it belong to that group.
// The running program's sha256 for the parity report's build identity ("" when unreadable). MG-3674 amendment 002:
// also the nollm conformance records' build.binary_sha256 (declared in nollm_cli.cpp).
std::string runningProgramSha256() {
    std::filesystem::path image;
#ifdef _WIN32
    std::wstring buf(32768, L'\0');
    const auto n = GetModuleFileNameW(nullptr, buf.data(), static_cast<DWORD>(buf.size()));
    if (n == 0 || n >= buf.size()) return std::string();
    buf.resize(n);
    image = buf;
#elif defined(__APPLE__)
    std::uint32_t size = 0;
    _NSGetExecutablePath(nullptr, &size);
    std::string path(size, '\0');
    if (size == 0 || _NSGetExecutablePath(path.data(), &size) != 0) return std::string();
    image = path.c_str();
#else
    image = "/proc/self/exe";
#endif
    std::ifstream f(image, std::ios::binary);
    if (!f) return std::string();
    std::ostringstream ss;
    ss << f.rdbuf();
    return sha256Hex(ss.str());
}

int cmdParity(int argc, char** argv) {
    fp::ParityOptions o;
    bool json = false;
    for (int i = 3; i < argc; ++i) {
        const std::string a = argv[i];
        if (a == "--json") { json = true; continue; }
        if (i + 1 >= argc) { std::cerr << "error: [factory.usage] " << a << " needs a value\n"; return usageFactory(); }
        const std::string v = argv[++i];
        if (a == "--catalogue") { o.catalogues.push_back({}); o.catalogues.back().catalogue = v; continue; }
        if (a == "--out") { o.out = v; continue; }
        if (a == "--rules") { o.rules = v; continue; }
        if (a == "--fake-run") { o.fakeRun = v; continue; }
        if (a == "--expected") { o.expected = v; continue; }
        if (o.catalogues.empty()) { std::cerr << "error: [factory.usage] " << a << " must follow a --catalogue\n"; return usageFactory(); }
        auto& c = o.catalogues.back();
        if (a == "--status") c.status = v;
        else if (a == "--profile") c.profile = v;
        else if (a == "--overrides") c.overrides = v;
        else if (a == "--reason-map") c.reasonMap = v;
        else if (a == "--prints") c.prints = v;
        else { std::cerr << "error: [factory.usage] unknown option " << a << "\n"; return usageFactory(); }
    }
    std::vector<NamedFile> inputs{{"the --expected file", o.expected}};  // MG-4755
    for (const auto& c : o.catalogues) {
        inputs.push_back({"the --status file", c.status});
        inputs.push_back({"the --overrides file", c.overrides});
        inputs.push_back({"the --reason-map file", c.reasonMap});
        inputs.push_back({"the --prints file", c.prints});
    }
    if (const auto clash = outputClash({{"--out", o.out}}, inputs); !clash.empty()) return usageError(clash);
    o.binarySha256 = runningProgramSha256();
    auto r = fp::parity(o);
    if (!r.ok()) {
        std::cerr << "error: [" << r.error().code << "] " << r.error().message << "\n";
        return r.error().code == "factory.usage" ? 2 : r.error().code == "factory.io" ? 3 : 5;
    }
    const Json& rep = r.value().report;
    if (json) std::cout << rep.dump() << "\n";
    else {
        for (const auto& [profile, t] : rep["totals"].asObject())
            std::cout << profile << ": " << t["songs"].asInt() << " songs, " << t["agree"].asInt() << " agree, " << t["differ"].asInt()
                      << " differ, " << t["override"].asInt() << " override, " << t["import"].asInt() << " import, " << t["missing"].asInt()
                      << " missing, MIDI equal " << t["midi_equal"].asInt() << ", MIDI differ " << t["midi_differ"].asInt()
                      << ", MIDI not built " << t["midi_not_built"].asInt() << "\n";
        if (rep["fake_run"].isObject())
            std::cout << "fake run: " << rep["fake_run"]["counts"]["cells"].asInt() << " cells, "
                      << rep["fake_run"]["differences"].size() << " differences, real calls " << rep["real_calls"].asInt() << "\n";
        std::cout << "report " << o.out << " sha256 " << rep["sha256"].asString() << (r.value().clean ? " (clean)" : " (differences)") << "\n";
    }
    return r.value().clean ? 0 : 5;
}

// MG-3686: factory provenance check RECORD --chart F [--midi F] [--parent-record F] [--json]
//          factory provenance step --parent-record F --operation NAME --before-chart F --after-chart F [--before-midi F --after-midi F] --out F [--json]
//          factory provenance historical --inventory TSV --out F [--json]
// Exit codes: 0 ok, 5 refused (check), 2 usage, 3 input or output problem.
int cmdProvenance(int argc, char** argv) {
    namespace pv = mg::orch::provenance;
    if (argc < 4) return usageError("factory provenance needs check, step or historical");
    const std::string verb = argv[3];
    auto readText = [](const std::string& path, std::string& out) -> int {
        auto r = platform::readLimited(pathFromUtf8(path), 64u * 1024u * 1024u);
        if (!r.ok()) {
            std::cerr << "error: [provenance.io] cannot read " << path << ": " << r.error().message << "\n";
            return 3;
        }
        out = r.value();
        return 0;
    };
    auto readRecord = [&](const std::string& path, Json& out) -> int {
        std::string t;
        if (int rc = readText(path, t)) return rc;
        auto j = Json::parse(t);
        if (!j.ok() || !j.value().isObject()) {
            std::cerr << "error: [provenance.io] " << path << " is not a JSON object\n";
            return 3;
        }
        out = j.value();
        return 0;
    };
    auto shaOf = [&](const std::string& path, std::string& out) -> int {
        if (path.empty()) return 0;
        std::string t;
        if (int rc = readText(path, t)) return rc;
        out = sha256Hex(t);
        return 0;
    };
    auto writeOut = [](const std::string& path, const Json& j) -> int {
        const Status st = platform::saveNew(pathFromUtf8(path), j.dump(1) + "\n");  // MG-4760: complete, and never over a file
        if (st) return 0;
        if (st.error().code == "io.exists") {
            std::cerr << "error: [factory.usage] --out " << path << " exists; records are never replaced\n";
            return 2;
        }
        std::cerr << "error: [provenance.io] cannot write " << path << "\n";
        return 3;
    };
    if (verb == "check") {
        const auto p = parse(argc, argv, 4, {"chart", "midi", "parent-record"}, {}, {"json"});
        if (!p.error.empty()) return usageError(p.error);
        if (p.positional.size() != 1 || p.one("chart").empty()) return usageError("factory provenance check takes RECORD and --chart FILE");
        Json rec, parent;
        std::string chart, midi;
        if (int rc = readRecord(p.positional[0], rec)) return rc;
        if (int rc = shaOf(p.one("chart"), chart)) return rc;
        if (int rc = shaOf(p.one("midi"), midi)) return rc;
        if (p.has("parent-record"))
            if (int rc = readRecord(p.one("parent-record"), parent)) return rc;
        const auto c = pv::checkRecord(rec, chart, midi, p.has("parent-record") ? &parent : nullptr);
        if (p.flags.count("json")) {
            Json out(JsonObject{{"code", Json(c.code)}, {"message", Json(c.message)}, {"record_sha256", rec["sha256"]},
                                {"cohort", rec["cohort"]}, {"chart_sha256", Json(chart)}});
            std::cout << out.dump() << "\n";
        } else {
            std::cout << "provenance " << c.code << (c.message.empty() ? "" : ": " + c.message) << "\n";
        }
        return c.ok() ? 0 : 5;
    }
    if (verb == "step") {
        const auto p = parse(argc, argv, 4, {"parent-record", "operation", "before-chart", "after-chart", "before-midi", "after-midi", "out"}, {}, {"json"});
        if (!p.error.empty()) return usageError(p.error);
        if (!p.positional.empty() || p.one("parent-record").empty() || p.one("operation").empty() || p.one("before-chart").empty() ||
            p.one("after-chart").empty() || p.one("out").empty())
            return usageError("factory provenance step needs --parent-record, --operation, --before-chart, --after-chart and --out");
        Json parent;
        std::string bc, ac, bm, am;
        if (int rc = readRecord(p.one("parent-record"), parent)) return rc;
        for (auto [k, dst] : {std::pair<const char*, std::string*>{"before-chart", &bc}, {"after-chart", &ac}, {"before-midi", &bm}, {"after-midi", &am}})
            if (int rc = shaOf(p.one(k), *dst)) return rc;
        auto r = pv::buildStep(parent, p.one("operation"), bc, ac, bm, am);
        if (!r.ok()) {
            std::cerr << "error: [" << r.error().code << "] " << r.error().message << "\n";
            return r.error().code == "provenance.usage" ? 2 : 5;
        }
        if (int rc = writeOut(p.one("out"), r.value())) return rc;
        std::cout << (p.flags.count("json") ? r.value().dump() : "provenance step " + r.value()["sha256"].asString() + " -> " + p.one("out")) << "\n";
        return 0;
    }
    if (verb == "historical") {
        const auto p = parse(argc, argv, 4, {"inventory", "out"}, {}, {"json"});
        if (!p.error.empty()) return usageError(p.error);
        if (!p.positional.empty() || p.one("inventory").empty() || p.one("out").empty())
            return usageError("factory provenance historical needs --inventory TSV and --out FILE");
        auto r = pv::buildHistorical(p.one("inventory"));
        if (!r.ok()) {
            std::cerr << "error: [" << r.error().code << "] " << r.error().message << "\n";
            return r.error().code == "provenance.usage" ? 2 : 3;
        }
        if (int rc = writeOut(p.one("out"), r.value())) return rc;
        const Json& c = r.value()["counts"];
        if (p.flags.count("json")) std::cout << r.value().dump() << "\n";
        else
            std::cout << "provenance historical " << c["titles"].asInt() << " titles, " << c["known"].asInt() << " known, "
                      << c["unknown"].asInt() << " unknown -> " << p.one("out") << "\n";
        return 0;
    }
    return usageError("factory provenance needs check, step or historical");
}

int runFactoryPostCommand(int argc, char** argv) {
    if (argc < 3) return usageFactory();
    const std::string sub = argv[2];
    if (sub == "post") return cmdPost(argc, argv);
    if (sub == "state") return cmdState(argc, argv);
    if (sub == "takes") return cmdTakes(argc, argv);
    if (sub == "deliver") return cmdDeliver(argc, argv);
    if (sub == "binding-check") return cmdBindingCheck(argc, argv);
    if (sub == "parity") return cmdParity(argc, argv);
    if (sub == "reprove") return cmdReprove(argc, argv);
    if (sub == "provenance") return cmdProvenance(argc, argv);
    return usageFactory();
}
