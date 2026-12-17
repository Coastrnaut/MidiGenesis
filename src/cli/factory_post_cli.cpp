// MG-3657: `midigenesis factory post|event|check` (specs/3657-mg-3657-factory-post/contracts/factory-cli.md). The song
// factory post-step over one model reply, the song's append-only change events and the record checker. Offline: no
// provider, network or child process. Exit codes: 0 ready (or clean), 5 held (or a record mismatch), 2 usage, 3 input or
// output problem. The brief and pool commands of the factory (MG-3653) live in their own file.
#include <filesystem>
#include <iostream>
#include <map>
#include <set>
#include <string>
#include <vector>

#include "midigenesis/core/json.h"
#include "midigenesis/core/platform.h"
#include "midigenesis/core/fs.h"
#include "midigenesis/core/project.h"
#include "midigenesis/orchestration/factory_post.h"

using namespace mg;
namespace fp = mg::orch::factory;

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
    std::cout << "usage:\n"
                 "  midigenesis factory post REPLY.txt --dialect funk|industrial --song DIR [--number NNN]\n"
                 "      [--kind first|join|repair|hand|rebuild] [--parent-attempt N] [--author AUTHOR] [--reason TEXT]\n"
                 "      [--owner-order REF] [--catalogue FILE_OR_DIR]... [--parent PARENT.mgchart --binding BINDING.json\n"
                 "      [--coverage RECEIPT.json]] [--pin NAME=FILE]... [--credit TEXT] [--rules judge-400|judge-strict] [--json]\n"
                 "      (check, MIDI with every lane, judge guards, likeness, accept/coverage binding; a new attempt folder;\n"
                 "       exit 0 ready, 5 held)\n"
                 "  midigenesis factory event DIR --kind join|repair|hand|rebuild|override|render|deliver --attempt N\n"
                 "      --author person:NAME|tool:NAME@VERSION|agent:SESSION --reason TEXT [--rule CODE] [--owner-order REF]\n"
                 "      [--from-version V --to-version V] [--file PATH]... [--json]\n"
                 "  midigenesis factory deliver SONGDIR --album DIR [--idea TEXT] [--author AUTHOR] [--index FILE [--index-root DIR]\n"
                 "      [--label TEXT] [--workflow TEXT] [--model TEXT] [--arm TEXT]] [--prints FILE] [--prompt FILE] [--json]\n"
                 "      (a ready song to its album folder, write-once; exit 5 held, mismatched, foreign folder or print duplicate)\n"
                 "  midigenesis factory binding-check BINDING --chart FILE --midi FILE [--rules-stamp STAMP] [--constants-sha256 HEX]\n"
                 "      [--coverage RECEIPT] [--require-coverage] [--verdict FILE] [--json]   (mg.binding/1; exit 0 bound, 5 refused)\n"
                 "  midigenesis factory notes SONGDIR [--out FILE]   (listening notes from the record; FILE outside the song folder)\n"
                 "  midigenesis factory pick ALBUM [--count N] [--m3u] [--milestones] [--json]   (\"0 Play first\": songs that differ most;\n"
                 "      picked by tempo, family, metre and tuning, never by quality; earlier picks are moved, never deleted)\n"
                 "  midigenesis factory check DIR [--json]   (exit 0 clean, 5 factory.record_mismatch or factory.event_chain_broken)\n";
    return 2;
}

int fail(const Error& e) {
    std::cerr << "error: [" << e.code << "] " << e.message << "\n";
    if (e.code == "factory.usage") return 2;
    if (e.code == "factory.record_mismatch" || e.code == "factory.event_chain_broken") return 5;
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
                          "coverage", "credit", "rules"},
                         {"catalogue", "pin"}, {"json"});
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
        try {
            o.parentAttempt = std::stoi(p.one("parent-attempt"));
        } catch (...) {
            return usageError("--parent-attempt takes a number");
        }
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
    if (auto it = p.values.find("pin"); it != p.values.end())
        for (const auto& pin : it->second) {
            const auto eq = pin.find('=');
            if (eq == std::string::npos || eq == 0 || eq + 1 == pin.size()) return usageError("--pin takes NAME=FILE");
            o.pins.emplace_back(pin.substr(0, eq), pin.substr(eq + 1));
        }
    auto r = fp::postReply(o);
    if (!r.ok()) return fail(r.error());
    const auto& rec = r.value().record;
    if (p.flags.count("json")) std::cout << rec.dump(1) << "\n";
    else
        std::cout << "factory post " << rec["number"].asString() << " attempt " << r.value().attempt << " " << rec["state"].asString()
                  << (r.value().ready ? "" : " " + codes(rec["reasons"])) << "\n";
    return r.value().ready ? 0 : 5;
}

int cmdEvent(int argc, char** argv) {
    const auto p = parse(argc, argv, 3, {"kind", "attempt", "author", "reason", "rule", "owner-order", "from-version", "to-version"}, {"file"},
                         {"json"});
    if (!p.error.empty()) return usageError(p.error);
    if (p.positional.size() != 1) return usageError("factory event takes one song folder");
    fp::EventOptions o;
    o.songDir = p.positional[0];
    o.kind = p.one("kind");
    try {
        o.attempt = std::stoi(p.one("attempt"));
    } catch (...) {
        return usageError("--attempt N is required");
    }
    o.author = p.one("author");
    o.reason = p.one("reason");
    o.rule = p.one("rule");
    o.ownerOrder = p.one("owner-order");
    o.fromVersion = p.one("from-version");
    o.toVersion = p.one("to-version");
    if (auto it = p.values.find("file"); it != p.values.end()) o.files = it->second;
    auto r = fp::appendEvent(o);
    if (!r.ok()) return fail(r.error());
    std::cout << (p.flags.count("json") ? r.value().dump(1) : "factory event " + std::to_string(r.value()["seq"].asInt()) + " " + o.kind) << "\n";
    return 0;
}

int cmdDeliver(int argc, char** argv) {
    const auto p = parse(argc, argv, 3, {"album", "idea", "author", "index", "index-root", "label", "workflow", "model", "arm", "prints", "prompt"}, {}, {"json"});
    if (!p.error.empty()) return usageError(p.error);
    if (p.positional.size() != 1) return usageError("factory deliver takes one song folder");
    if (p.one("album").empty()) return usageError("--album DIR is required");
    fp::DeliverOptions o;
    o.songDir = p.positional[0];
    o.album = p.one("album");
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
        if (c == "factory.deliver.held" || c == "factory.folder_foreign" || c == "factory.prints.duplicate") {
            std::cerr << "error: [" << c << "] " << r.error().message << "\n";
            return 5;
        }
        return fail(r.error());
    }
    if (p.flags.count("json")) {
        Json out = r.value().record;
        out["state"] = r.value().state;
        out["path"] = r.value().folder;
        std::cout << out.dump(1) << "\n";
    } else {
        std::cout << "factory deliver " << r.value().state << " " << r.value().folder << "\n";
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
    if (!p.one("coverage").empty() && fp::fileSha256(p.one("coverage")).ok()) hash(p.one("coverage"), o.coverageSha256);
    else if (!p.one("coverage").empty()) o.requireCoverage = true;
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

int cmdNotes(int argc, char** argv) {
    const auto p = parse(argc, argv, 3, {"out"}, {}, {});
    if (!p.error.empty()) return usageError(p.error);
    if (p.positional.size() != 1) return usageError("factory notes takes one song folder");
    const std::string out = p.one("out");
    if (!out.empty()) {
        std::error_code ec;
        const auto song = std::filesystem::weakly_canonical(pathFromUtf8(p.positional[0]), ec);
        const auto target = std::filesystem::weakly_canonical(pathFromUtf8(out), ec);
        const auto rel = target.lexically_relative(song);
        if (!rel.empty() && rel.native()[0] != '.')
            return usageError("--out must be outside the song folder (notes are generated, never kept beside the record)");
        if (std::filesystem::exists(target, ec)) {
            std::cerr << "error: [factory.io] " << out << " exists; nothing is replaced\n";
            return 3;
        }
    }
    auto r = fp::notesText(p.positional[0]);
    if (!r.ok()) return fail(r.error());
    if (out.empty()) {
        std::cout << r.value();
        return 0;
    }
    if (auto st = fp::writeNewFile(out, r.value()); !st.ok()) {
        std::cerr << "error: [factory.io] " << st.error().message << "\n";
        return 3;
    }
    std::cout << "factory notes " << out << "\n";
    return 0;
}

int cmdPick(int argc, char** argv) {
    const auto p = parse(argc, argv, 3, {"count"}, {}, {"m3u", "milestones", "json"});
    if (!p.error.empty()) return usageError(p.error);
    if (p.positional.size() != 1) return usageError("factory pick takes one album folder");
    fp::PickOptions o;
    o.album = p.positional[0];
    if (!p.one("count").empty()) {
        try {
            o.count = std::stoi(p.one("count"));
        } catch (...) {
            return usageError("--count must be a whole number");
        }
    }
    o.m3u = p.flags.count("m3u") > 0;
    o.milestones = p.flags.count("milestones") > 0;
    auto r = fp::pickFirst(o);
    if (!r.ok()) return fail(r.error());
    if (!r.value().due) {
        std::cout << "not due\n";
        return 0;
    }
    if (p.flags.count("json")) std::cout << r.value().record.dump(1) << "\n";
    else
        for (const auto& s : r.value().record["songs"].asArray()) std::cout << s["copy"].asString() << "\n";
    return 0;
}

int cmdCheck(int argc, char** argv) {
    const auto p = parse(argc, argv, 3, {}, {}, {"json"});
    if (!p.error.empty()) return usageError(p.error);
    if (p.positional.size() != 1) return usageError("factory check takes one song folder");
    auto r = fp::checkSong(p.positional[0]);
    if (!r.ok()) return fail(r.error());
    const Json& c = r.value();
    if (p.flags.count("json")) std::cout << c.dump(1) << "\n";
    else {
        std::cout << "factory check " << (c["ok"].asBool() ? "clean" : "MISMATCH") << " state " << c["state"].asString() << "\n";
        for (const auto& x : c["problems"].asArray())
            std::cout << x["code"].asString() << " " << x["path"].asString() << " recorded " << x["recorded"].asString() << " actual "
                      << x["actual"].asString() << "\n";
    }
    if (!c["ok"].asBool()) {
        std::cerr << "error: [" << c["problems"].asArray().front()["code"].asString() << "] " << c["problems"].asArray().front()["path"].asString()
                  << "\n";
        return 5;
    }
    return 0;
}

}  // namespace

// Dispatched from main.cpp for `factory post|event|check`.
int runFactoryPostCommand(int argc, char** argv) {
    if (argc < 3) return usageFactory();
    const std::string sub = argv[2];
    if (sub == "post") return cmdPost(argc, argv);
    if (sub == "event") return cmdEvent(argc, argv);
    if (sub == "check") return cmdCheck(argc, argv);
    if (sub == "deliver") return cmdDeliver(argc, argv);
    if (sub == "binding-check") return cmdBindingCheck(argc, argv);
    if (sub == "notes") return cmdNotes(argc, argv);
    if (sub == "pick") return cmdPick(argc, argv);
    return usageFactory();
}
