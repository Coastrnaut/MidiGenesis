// MG-3715: `midigenesis target check V1 V4` and `midigenesis target score FILE` (the graded CHART of decision 271 and the
// v4 per-title pass check). See specs/3715-mg-3715-v4-fault-target/contracts/target.md.
#include <filesystem>
#include <iostream>
#include <map>
#include <iomanip>
#include <sstream>
#include <string>
#include <vector>

#include "midigenesis/analysis/v4_target.h"
#include "midigenesis/core/project.h"
#include "command_usage.h"

namespace tg = mg::analysis::target;

void writeTargetUsage(std::ostream& os) {
    os << "usage:\n"
                 "  midigenesis target check V1 V4 --rules RULES.json [--genre G] [--dialect funk|industrial] [--plan PLAN.json]\n"
                 "      [--hook-check LOCKCHECK.json | --hook-lock LOCK.json] [--note-count-floor N] [--json] [--out FILE.json]\n"
                 "  midigenesis target score FILE --rules RULES.json [--genre G] [--dialect D] [--plan PLAN.json] [--json] [--out FILE.json]\n"
                 "  midigenesis target lanes FILE --rules RULES.json [--dialect D] [--json]   (range family of each lane; writes nothing)\n"
                 "V1, V4, FILE: .mgchart (needs --dialect) or MIDI. Exit 0 PASS, 5 FAIL, 2 usage, 3 input or rules error.\n"
                 "The hook gate of a check is measured: a --hook-check record, else v1's hook notes (--hook-lock, or the plan's\n"
                 "\"hook\": {\"lead\", \"ids\"}) matched against V4 by lane, onset and duration; else it fails (hook_not_measured).\n"
                 "  A V4 gate the rules configure but the check cannot measure refuses with <gate>_not_measured; one the rules leave\n"
                 "  out reports not_configured. A gate term V1 cannot measure is not applied: it is listed under the gate_term row's\n"
                 "  not_measured on both sides (gate_terms_all_unmeasured when none is measured); one V1 measures and V4 cannot\n"
                 "  refuses with gate_term_not_measured (also in the edit gates).\n"
                 "--note-count-floor N: notes a lane-section may always change by (default: the rules file's, else 1; 0 = literal 15%).\n";
}

namespace {

int targetUsage() {
    writeTargetUsage(std::cerr);
    return 2;
}

int refuse(const std::string& code, const std::string& message) {
    std::cerr << code << ": " << message << "\n";
    return 3;
}

bool isChart(const std::string& path) {
    const auto ext = std::filesystem::path(path).extension().string();
    return ext == ".mgchart";
}

struct Loaded {
    bool ok = false;
    int rc = 0;
    tg::SongInput song;
};

Loaded load(const std::string& path, const std::optional<mg::chart::Dialect>& dialect) {
    Loaded l;
    auto bytes = mg::readText(path);
    if (!bytes) {
        l.rc = refuse("target.input.unreadable", path + ": " + bytes.error().message);
        return l;
    }
    if (isChart(path) && !dialect) {
        l.rc = refuse("target.input.unreadable", path + ": a chart needs --dialect funk|industrial");
        return l;
    }
    auto song = isChart(path) ? tg::loadChartInput(bytes.value(), *dialect) : tg::loadMidiInput(bytes.value());
    if (!song) {
        l.rc = refuse(song.error().code, path + ": " + song.error().message);
        return l;
    }
    l.ok = true;
    l.song = std::move(song).take();
    for (const auto& row : l.song.warnings) std::cerr << "warning " << path << ": " << row << "\n";  // MG-4253
    return l;
}

void printText(const mg::Json& report, bool check) {
    const mg::Json& song = check ? report["v4"] : report["song"];
    std::cout << "target " << (check ? "check" : "score") << ": " << report["verdict"].asString() << " CHART " << song["chart"].asDouble()
              << " (threshold " << report["threshold"].asDouble();
    if (check) std::cout << "; v1 " << report["v1"]["chart"].asDouble();
    std::cout << "; genre " << report["rules"]["genre"].asString() << ")\n";
    for (const auto& g : song["gate"].asArray())
        if (g["status"].asString() == "fail") std::cout << "  " << g["code"].asString() << ": " << g["detail"].dump() << "\n";
    // MG-3725 (research §25): name every gate term that could not be measured (check only; score rows carry no list).
    for (const char* side : {"v1", "v4"}) {
        if (!check) break;
        for (const auto& g : report[side]["gate"].asArray()) {
            if (g["not_measured"].isNull() && g["gate_terms_all_unmeasured"].isNull()) continue;
            std::cout << "  " << side << " " << g["code"].asString() << " not measured:";
            if (!g["not_measured"].isNull())
                for (const auto& m : g["not_measured"].asArray())
                    std::cout << " " << m["metric"].asString() << (m["v1"].isNull() ? " (parent: not measured)" : " (parent: measured)");
            if (!g["gate_terms_all_unmeasured"].isNull()) std::cout << " [gate_terms_all_unmeasured]";
            std::cout << "\n";
        }
    }
    // MG-3717: where each low family is lowest.
    auto three = [](const mg::Json& v) {
        if (v.isNull()) return std::string("n/a");
        std::ostringstream o;
        o << std::fixed << std::setprecision(3) << v.asDouble();
        return o.str();
    };
    for (const auto& low : song["low_sections"].asArray()) {
        const auto first = low["first_bar"].asInt(), last = first + low["bars"].asInt() - 1;
        std::cout << "  family " << low["family"].asString() << " low in section " << low["section"].asInt() << " \""
                  << low["name"].asString() << "\" (bars " << first << "-" << last << "): " << three(low["score"]);
        if (check) std::cout << " (v1 " << three(low["v1_score"]) << ")";
        std::cout << "; terms: ";
        if (low["terms"].size() == 0) std::cout << "none";
        for (std::size_t i = 0; i < low["terms"].size(); ++i)
            std::cout << (i ? ", " : "") << low["terms"].asArray()[i]["metric"].asString() << " "
                      << low["terms"].asArray()[i]["direction"].asString();
        std::cout << "\n";
    }
}

}  // namespace

int runTargetCommand(int argc, char** argv) {
    if (argc < 3) return targetUsage();
    const std::string sub = argv[2];
    const bool check = sub == "check", lanes = sub == "lanes";
    if (!check && !lanes && sub != "score") return targetUsage();
    std::vector<std::string> files;
    std::map<std::string, std::string> opts;
    bool json = false;
    for (int i = 3; i < argc; ++i) {
        const std::string a = argv[i];
        if (a == "--json") {
            json = true;
        } else if (a == "--rules" || a == "--genre" || a == "--dialect" || a == "--plan" || a == "--hook-check" || a == "--hook-lock" ||
                   a == "--out" || a == "--note-count-floor") {
            if (i + 1 >= argc || opts.count(a)) return targetUsage();
            opts[a] = argv[++i];
        } else if (a.rfind("--", 0) == 0) {
            return targetUsage();
        } else {
            files.push_back(a);
        }
    }
    if (files.size() != (check ? 2u : 1u) || !opts.count("--rules")) return targetUsage();
    if (!check && (opts.count("--hook-check") || opts.count("--hook-lock") || opts.count("--note-count-floor"))) return targetUsage();
    if (lanes && (opts.count("--genre") || opts.count("--plan") || opts.count("--out"))) return targetUsage();
    if (opts.count("--hook-check") && opts.count("--hook-lock")) return targetUsage();
    std::optional<mg::chart::Dialect> dialect;
    if (opts.count("--dialect")) {
        dialect = mg::chart::dialectFromName(opts["--dialect"]);
        if (!dialect) return targetUsage();
    }
    auto rulesText = mg::readText(opts["--rules"]);
    if (!rulesText) return refuse("target.rules.invalid", opts["--rules"] + ": " + rulesText.error().message);
    auto rules = tg::parseRules(rulesText.value());
    if (!rules) return refuse(rules.error().code, rules.error().message);
    if (opts.count("--note-count-floor")) {  // MG-3716 amendment 001
        const std::string& v = opts["--note-count-floor"];
        if (v.empty() || v.size() > 6 || v.find_first_not_of("0123456789") != std::string::npos) return targetUsage();
        rules.value().gate.noteCountFloor = std::stoi(v);
    }
    tg::CheckInputs in;
    // The genre: --genre, else the chart's dialect, else the rules file's own; resolved through the file's aliases.
    std::string genre;
    if (opts.count("--genre")) genre = opts["--genre"], in.genreSource = "option";
    else if (dialect && isChart(files[0])) genre = mg::chart::dialectName(*dialect), in.genreSource = "chart";
    if (!genre.empty()) {
        auto resolved = tg::resolveGenre(rules.value(), genre);
        if (!resolved) return refuse(resolved.error().code, resolved.error().message);
    }
    if (opts.count("--plan")) {
        auto t = mg::readText(opts["--plan"]);
        if (!t) return refuse("target.plan.invalid", opts["--plan"] + ": " + t.error().message);
        auto plan = tg::parsePlan(t.value());
        if (!plan) return refuse(plan.error().code, plan.error().message);
        in.plan = plan.value();
        in.planSha256 = mg::sha256Hex(t.value());
    }
    if (opts.count("--hook-check")) {
        auto t = mg::readText(opts["--hook-check"]);
        if (!t) return refuse("target.hook.invalid", opts["--hook-check"] + ": " + t.error().message);
        auto j = mg::Json::parse(t.value());
        if (!j) return refuse("target.hook.invalid", "not JSON");
        if (auto st = tg::checkLockRecord(j.value()); !st) return refuse(st.error().code, st.error().message);
        in.hook = j.value();
        in.hookSha256 = mg::sha256Hex(t.value());
    }
    if (lanes) {  // MG-3722: the range family of each non-drum lane, for the role census; reads only
        auto s = load(files[0], dialect);
        if (!s.ok) return s.rc;
        mg::Json rows = mg::Json::array();
        for (const auto& l : tg::laneReports(s.song, rules.value())) {
            mg::Json row = mg::Json(mg::JsonObject{{"name", mg::Json(l.name)}, {"program", mg::Json(l.program)}, {"role", mg::Json(l.role)},
                                                   {"family", mg::Json(l.range.family)}, {"open", mg::Json(l.range.open)}});
            row["low"] = l.range.open ? mg::Json() : mg::Json(l.range.low);
            row["high"] = l.range.open ? mg::Json() : mg::Json(l.range.high);
            row["notes"] = mg::Json(l.notes);
            row["out_of_range"] = mg::Json(l.outOfRange);
            row["margin"] = mg::Json(l.margin);
            row["role_agrees"] = mg::Json(l.roleAgrees);
            row["diagnostic"] = mg::Json(l.diagnostic);
            rows.push(row);
            if (!json)
                std::cout << l.name << " program " << l.program << " role " << l.role << " family " << l.range.family << " "
                          << (l.range.open ? std::string("open") : std::to_string(l.range.low) + ".." + std::to_string(l.range.high))
                          << " notes " << l.notes << " out " << l.outOfRange << " margin " << l.margin
                          << (l.roleAgrees ? " agrees" : " disagrees") << "\n";
        }
        if (json)
            std::cout << mg::Json(mg::JsonObject{{"schema", mg::Json("mg.target.lanes/1")},
                                                 {"input", mg::Json(mg::JsonObject{{"kind", mg::Json(s.song.kind)}, {"sha256", mg::Json(s.song.sha256)}})},
                                                 {"lanes", rows}})
                             .dump(2)
                      << "\n";
        return 0;
    }
    if (opts.count("--out") && std::filesystem::exists(opts["--out"])) return refuse("target.output.exists", opts["--out"] + " exists");
    mg::Json report;
    if (check) {
        auto v1 = load(files[0], dialect);
        if (!v1.ok) return v1.rc;
        auto v4 = load(files[1], dialect);
        if (!v4.ok) return v4.rc;
        // MG-3718 (research 16a): without a lock-check record, the hook notes come from a lock or the plan's hook ids.
        if (!in.hook && opts.count("--hook-lock")) {
            auto t = mg::readText(opts["--hook-lock"]);
            if (!t) return refuse("target.hook.invalid", opts["--hook-lock"] + ": " + t.error().message);
            auto j = mg::Json::parse(t.value());
            if (!j) return refuse("target.hook.invalid", opts["--hook-lock"] + ": not JSON");
            auto notes = tg::hookFromLock(v1.song, j.value());
            if (!notes) return refuse(notes.error().code, notes.error().message);
            in.hookNotes = notes.value();
            in.hookSource = "lock";
            in.hookLockSha256 = mg::sha256Hex(t.value());
        } else if (!in.hook && !in.plan.hookIds.empty()) {
            auto notes = tg::hookFromIds(v1.song, in.plan.hookLead, in.plan.hookIds);
            if (!notes) return refuse(notes.error().code, notes.error().message);
            in.hookNotes = notes.value();
            in.hookSource = "plan";
        }
        report = tg::checkTarget(v1.song, v4.song, rules.value(), in);
    } else {
        auto s = load(files[0], dialect);
        if (!s.ok) return s.rc;
        report = tg::scoreTarget(s.song, rules.value(), in);
    }
    const std::string text = report.dump(2) + "\n";
    if (opts.count("--out")) {
        if (auto st = mg::writeTextAtomic(opts["--out"], text, false); !st) return refuse("target.output.unwritable", st.error().message);
    }
    if (json) std::cout << text;
    else printText(report, check);
    return report["verdict"].asString() == "PASS" ? 0 : 5;
}
