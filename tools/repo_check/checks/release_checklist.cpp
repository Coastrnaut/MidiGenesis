// release-checklist (CTest governance.r8_release_checklist_selftest, governance.r8_release_checklist_data and
// governance.r8_release_candidate, MG-1051, Round 8 R8F42-AC01, R8F45-AC03/AC05): typed release checklist evaluated
// against evidence bound to one exact candidate commit.
//   mg_repo_check release-checklist --validate [--checklist FILE]
//   mg_repo_check release-checklist evaluate --checklist FILE --evidence DIR --candidate SHA40 --tree-clean yes|no
//                                   [--git-dir DIR] [--action merge|release|tag] [--tag NAME]
// The checklist (tools/release/checklist.json) names the fifteen master-plan §8 areas, each blocking, with the
// evidence kinds it requires; every kind lists the recorders allowed to supply it. Evidence records
// (`midigenesis.release_evidence`) and owner authorizations (`midigenesis.release_authorization`) are the *.json
// files directly in the evidence folder. A record counts only for the candidate being evaluated, from a clean tree,
// with every named file present under the evidence folder and its SHA-256 unchanged; otherwise it is `stale`. A
// pass that needed a rerun is `passed_on_rerun`. Area status is the worst over its required kinds (a kind without a
// record is `not_run`); the verdict is blocked, complete or incomplete. The decision is HOLD unless an owner
// authorization names the action for this candidate (merge and release also need a complete verdict). RR4: every
// tag read from --git-dir must be authorized by the owner for this candidate, else the authority area is a blocker.
// Recorders are declared, not authenticated. Reads files only; starts no process and writes nothing. The MG-571
// release-readiness check is separate and unchanged.
#include <algorithm>
#include <iostream>
#include <map>
#include <set>

#include "midigenesis/core/hash.h"  // mg::sha256Hex (MG-1026: the checker no longer compiles the oracle SHA-256)
#include "repo_check.h"

namespace mg::repo_check {
namespace {

const std::vector<std::string>& r8Areas() {
    static const std::vector<std::string> a = {
        "authority",       "offline_first_song", "scoped_safety",     "arrangement",          "inspector_presets",
        "midi_daw",        "musician_tasks",     "starter_midi",      "native_kit",           "independent_science",
        "tests_build",     "speed_readability",  "security_reliability", "documentation",     "integration"};
    return a;
}
const std::set<std::string> kRecorders = {"engineering", "research", "owner", "pm", "qa"};
const std::set<std::string> kStatuses = {"technical_pass", "human_observed", "not_run", "unavailable", "blocker"};

// Worst first: a worse fact about the candidate is never hidden by a pass.
int rank(const std::string& s) {
    if (s == "blocker") return 6;
    if (s == "stale") return 5;
    if (s == "passed_on_rerun") return 4;
    if (s == "unavailable") return 3;
    if (s == "not_run") return 2;
    if (s == "human_observed") return 1;
    return 0;  // technical_pass
}
bool passing(const std::string& s) { return rank(s) <= 1; }

bool hasFlag(const Context& ctx, std::string_view f) {
    return std::find(ctx.args.begin(), ctx.args.end(), f) != ctx.args.end();
}

bool isHex40(const std::string& s) {
    return s.size() == 40 && std::all_of(s.begin(), s.end(), [](char ch) {
               return (ch >= '0' && ch <= '9') || (ch >= 'a' && ch <= 'f');
           });
}

bool onlyKeys(const Json& o, std::initializer_list<std::string_view> keys, std::string* bad) {
    for (const auto& [k, v] : o.asObject()) {
        if (std::find(keys.begin(), keys.end(), k) == keys.end()) {
            *bad = k;
            return false;
        }
    }
    return true;
}

struct Area {
    std::string id, title;
    std::vector<std::string> requires_;
};
struct Checklist {
    std::map<std::string, std::set<std::string>> kinds;  // kind -> allowed recorders
    std::vector<Area> areas;
};

// Structural and §8 validation; problems are appended, the checklist is returned when it parsed.
std::optional<Checklist> parseChecklist(const std::string& text, std::vector<std::string>* problems) {
    auto parsed = Json::parse(text);
    if (!parsed.ok() || !parsed.value().isObject()) {
        problems->push_back("not a JSON object");
        return std::nullopt;
    }
    const Json& j = parsed.value();
    Checklist cl;
    std::string bad;
    if (!onlyKeys(j, {"schema", "version", "kinds", "areas"}, &bad)) problems->push_back("unknown key " + bad);
    if (j["schema"].asString() != "midigenesis.release_checklist") problems->push_back("schema must be midigenesis.release_checklist");
    if (!j["version"].isInt() || j["version"].asInt() != 1) problems->push_back("version must be 1");
    if (!j["kinds"].isObject() || j["kinds"].size() == 0) {
        problems->push_back("kinds must be a non-empty object");
    } else {
        for (const auto& [name, k] : j["kinds"].asObject()) {
            if (!k.isObject()) {
                problems->push_back("kind " + name + " must be an object");
                continue;
            }
            if (!onlyKeys(k, {"recorders", "summary"}, &bad)) problems->push_back("kind " + name + ": unknown key " + bad);
            std::set<std::string> rec;
            if (k["recorders"].isArray()) {
                for (const auto& r : k["recorders"].asArray()) {
                    if (!kRecorders.count(r.asString())) problems->push_back("kind " + name + ": unknown recorder " + r.asString());
                    rec.insert(r.asString());
                }
            }
            if (rec.empty()) problems->push_back("kind " + name + ": recorders must be a non-empty array");
            cl.kinds[name] = rec;
        }
    }
    std::set<std::string> seen;
    if (!j["areas"].isArray()) {
        problems->push_back("areas must be an array");
    } else {
        for (const auto& a : j["areas"].asArray()) {
            Area area;
            area.id = a["id"].asString();
            area.title = a["title"].asString();
            if (!a.isObject()) {
                problems->push_back("area must be an object");
                continue;
            }
            if (!onlyKeys(a, {"id", "title", "blocking", "requires"}, &bad)) problems->push_back("area " + area.id + ": unknown key " + bad);
            if (area.id.empty() || area.title.empty()) problems->push_back("area needs an id and a title");
            if (!seen.insert(area.id).second) problems->push_back("duplicate area " + area.id);
            if (!a["blocking"].isBool() || !a["blocking"].asBool()) problems->push_back("area " + area.id + ": blocking must be true in version 1");
            if (a["requires"].isArray()) {
                for (const auto& k : a["requires"].asArray()) {
                    if (!cl.kinds.count(k.asString())) problems->push_back("area " + area.id + ": undefined kind " + k.asString());
                    area.requires_.push_back(k.asString());
                }
            }
            if (area.requires_.empty()) problems->push_back("area " + area.id + ": requires must be a non-empty array");
            cl.areas.push_back(area);
        }
    }
    for (const auto& id : r8Areas())
        if (!seen.count(id)) problems->push_back("missing section-8 area " + id);
    for (const auto& id : seen)
        if (std::find(r8Areas().begin(), r8Areas().end(), id) == r8Areas().end()) problems->push_back("unknown area " + id);
    return cl;
}

fs::path checklistPath(const Context& ctx) {
    const auto v = optionValue(ctx, "--checklist");
    return v.empty() ? ctx.root / "tools" / "release" / "checklist.json" : pathFromUtf8(v);
}

int validate(const Context& ctx) {
    const fs::path file = checklistPath(ctx);
    const auto text = readText(file);
    if (!text) {
        std::cout << "release-checklist: cannot read " << utf8(file) << "\n";
        return kExitError;
    }
    std::vector<std::string> problems;
    const auto cl = parseChecklist(*text, &problems);
    for (const auto& p : problems) std::cout << "checklist: " << p << "\n";
    if (!problems.empty()) {
        std::cout << "release-checklist: invalid (" << problems.size() << " problems)\n";
        return kExitDefects;
    }
    std::cout << "release-checklist: valid areas=" << cl->areas.size() << " kinds=" << cl->kinds.size() << "\n";
    return kExitOk;
}

struct Auth {
    std::string file, action, candidate, tag;
};

// Tags read from the git directory files: refs/tags/** and packed-refs.
std::set<std::string> readTags(const fs::path& gitDir) {
    std::set<std::string> tags;
    std::error_code ec;
    const fs::path dir = gitDir / "refs" / "tags";
    if (fs::is_directory(dir, ec)) {
        for (auto it = fs::recursive_directory_iterator(dir, ec); !ec && it != fs::recursive_directory_iterator();
             it.increment(ec)) {
            if (it->is_regular_file(ec)) {
                std::string rel = utf8(fs::relative(it->path(), dir, ec));
                std::replace(rel.begin(), rel.end(), '\\', '/');
                tags.insert(rel);
            }
        }
    }
    if (const auto packed = readText(gitDir / "packed-refs")) {
        for (const auto& line : splitLines(*packed)) {
            const auto sp = line.find(' ');
            if (line.empty() || line[0] == '#' || line[0] == '^' || sp == std::string::npos) continue;
            const std::string ref = trim(line.substr(sp + 1));
            if (ref.rfind("refs/tags/", 0) == 0) tags.insert(ref.substr(10));
        }
    }
    return tags;
}

int evaluate(const Context& ctx) {
    const std::string candidate = asciiLower(optionValue(ctx, "--candidate"));
    const std::string treeArg = optionValue(ctx, "--tree-clean");
    const std::string evArg = optionValue(ctx, "--evidence");
    std::string action = optionValue(ctx, "--action");
    const std::string tagName = optionValue(ctx, "--tag");
    const std::string gitDirArg = optionValue(ctx, "--git-dir");
    if (!isHex40(candidate)) {
        std::cout << "release-checklist: --candidate must be a full 40-hex commit id\n";
        return kExitError;
    }
    if (treeArg != "yes" && treeArg != "no") {
        std::cout << "release-checklist: --tree-clean must be yes or no\n";
        return kExitError;
    }
    if (!action.empty() && action != "merge" && action != "release" && action != "tag") {
        std::cout << "release-checklist: --action must be merge, release or tag\n";
        return kExitError;
    }
    if (action == "tag" && tagName.empty()) {
        std::cout << "release-checklist: --action tag needs --tag NAME\n";
        return kExitError;
    }
    const bool treeClean = treeArg == "yes";
    const fs::path evDir = pathFromUtf8(evArg);
    std::error_code ec;
    if (evArg.empty() || !fs::is_directory(evDir, ec)) {
        std::cout << "release-checklist: --evidence must name an existing folder\n";
        return kExitError;
    }
    const auto clText = readText(checklistPath(ctx));
    if (!clText) {
        std::cout << "release-checklist: cannot read " << utf8(checklistPath(ctx)) << "\n";
        return kExitError;
    }
    std::vector<std::string> problems;
    const auto cl = parseChecklist(*clText, &problems);
    if (!problems.empty()) {
        for (const auto& p : problems) std::cout << "checklist: " << p << "\n";
        std::cout << "release-checklist: the checklist is invalid\n";
        return kExitError;
    }

    std::vector<fs::path> files;
    for (const auto& e : fs::directory_iterator(evDir, ec))
        if (e.is_regular_file() && asciiLower(utf8(e.path().extension())) == ".json") files.push_back(e.path());
    std::sort(files.begin(), files.end());

    // area -> kind -> (status, files used); rejected lines in order.
    std::map<std::string, std::map<std::string, std::pair<std::string, std::vector<std::string>>>> st;
    std::map<std::string, std::vector<std::string>> areaReasons;
    std::vector<std::string> rejects;
    std::vector<Auth> auths;
    std::map<std::string, const Area*> areaById;
    for (const auto& a : cl->areas) areaById[a.id] = &a;
    auto inputError = [](const std::string& f, const std::string& why) {
        std::cout << "release-checklist: " << f << ": " << why << "\n";
        return kExitError;
    };

    for (const auto& file : files) {
        const std::string name = utf8(file.filename());
        const auto text = readText(file);
        if (!text) return inputError(name, "unreadable");
        auto parsed = Json::parse(*text);
        if (!parsed.ok() || !parsed.value().isObject()) return inputError(name, "not a JSON object");
        const Json& r = parsed.value();
        const std::string schema = r["schema"].asString();
        if (!r["version"].isInt() || r["version"].asInt() != 1) return inputError(name, "version must be 1");
        const std::string recCand = asciiLower(r["candidate"].asString());
        if (!isHex40(recCand)) return inputError(name, "candidate must be a full 40-hex commit id");
        if (schema == "midigenesis.release_authorization") {
            Auth a{name, r["action"].asString(), recCand, r["tag"].asString()};
            if (a.action != "merge" && a.action != "release" && a.action != "tag")
                return inputError(name, "action must be merge, release or tag");
            if (a.action == "tag" && a.tag.empty()) return inputError(name, "a tag authorization names the tag");
            if (r["recorded_by"].asString() != "owner") {
                rejects.push_back(name + ": authorization not recorded by the owner");
                continue;
            }
            if (r["owner_words"].asString().empty() || r["time"].asString().empty() || r["session"].asString().empty()) {
                rejects.push_back(name + ": authorization lacks the owner's words, time or session");
                continue;
            }
            if (recCand != candidate) {
                rejects.push_back(name + ": authorization for another candidate " + recCand.substr(0, 12));
                continue;
            }
            auths.push_back(a);
            continue;
        }
        if (schema != "midigenesis.release_evidence") return inputError(name, "unknown schema '" + schema + "'");
        const std::string area = r["area"].asString(), kind = r["kind"].asString();
        const std::string status = r["status"].asString(), by = r["recorded_by"].asString();
        if (!areaById.count(area)) return inputError(name, "unknown area '" + area + "'");
        if (!cl->kinds.count(kind)) return inputError(name, "unknown kind '" + kind + "'");
        if (!kStatuses.count(status)) return inputError(name, "unknown status '" + status + "'");
        if (!kRecorders.count(by)) return inputError(name, "unknown recorder '" + by + "'");
        if (!r["tree_clean"].isBool() || !r["passed_on_rerun"].isBool()) return inputError(name, "tree_clean and passed_on_rerun must be booleans");
        if (!r["attempts"].isInt() || r["attempts"].asInt() < 1) return inputError(name, "attempts must be an integer >= 1");
        const auto& req = areaById[area]->requires_;
        if (std::find(req.begin(), req.end(), kind) == req.end()) {
            rejects.push_back(name + ": kind " + kind + " is not required by " + area);
            continue;
        }
        if (!cl->kinds.at(kind).count(by)) {
            rejects.push_back(name + ": recorder " + by + " not allowed for " + kind);
            continue;
        }
        if (status == "human_observed" && by != "owner" && by != "research") {
            rejects.push_back(name + ": human_observed needs the owner or research as recorder");
            continue;
        }
        std::string eff = status;
        std::string why;
        if (recCand != candidate) why = "stale: candidate " + recCand.substr(0, 12);
        else if (!r["tree_clean"].asBool() && passing(status)) why = "stale: recorded from a dirty tree";
        else if (!treeClean && passing(status)) why = "stale: evaluation tree dirty";
        if (why.empty() && r["files"].isArray()) {
            for (const auto& f : r["files"].asArray()) {
                std::string p = f["path"].asString();
                std::replace(p.begin(), p.end(), '\\', '/');
                const fs::path fp = pathFromUtf8(p);
                if (p.empty() || fp.is_absolute() || p[0] == '/' || p.find(':') != std::string::npos ||
                    ("/" + p + "/").find("/../") != std::string::npos)
                    return inputError(name, "file path escapes the evidence folder: " + p);
                const auto data = readText(evDir / fp);
                if (!data) {
                    why = "stale: file missing " + p;
                    break;
                }
                if (mg::sha256Hex(std::string(*data)) != asciiLower(f["sha256"].asString())) {
                    why = "stale: file changed " + p;
                    break;
                }
            }
        } else if (why.empty() && !r["files"].isNull()) {
            return inputError(name, "files must be an array");
        }
        if (!why.empty()) eff = "stale";
        else if (status == "technical_pass" && (r["passed_on_rerun"].asBool() || r["attempts"].asInt() > 1)) {
            eff = "passed_on_rerun";
            why = "passed only on a rerun (attempts " + std::to_string(r["attempts"].asInt()) + ")";
        }
        auto& slot = st[area][kind];
        if (slot.first.empty() || rank(eff) > rank(slot.first)) slot.first = eff;
        slot.second.push_back(name + (why.empty() ? "" : " (" + why + ")"));
    }

    // RR4 tags.
    std::vector<std::string> tagLines;
    bool tagsChecked = !gitDirArg.empty();
    bool rr4Blocker = false;
    if (tagsChecked) {
        const auto tags = readTags(pathFromUtf8(gitDirArg));
        tagLines.push_back("tags: " + std::to_string(tags.size()) + " found");
        for (const auto& t : tags) {
            const bool ok = std::any_of(auths.begin(), auths.end(),
                                        [&](const Auth& a) { return a.action == "tag" && a.tag == t; });
            tagLines.push_back("tag " + t + (ok ? " authorized" : " UNAUTHORIZED"));
            if (!ok) {
                rr4Blocker = true;
                areaReasons["authority"].push_back("RR4: tag " + t + " has no owner authorization for this candidate");
            }
        }
    } else {
        tagLines.push_back("tags: not checked");
    }

    bool anyBlocker = false, allPass = true;
    for (const auto& a : cl->areas) {
        std::string worst = "technical_pass";
        std::vector<std::string> lines;
        for (const auto& k : a.requires_) {
            auto it = st[a.id].find(k);
            const std::string s = it == st[a.id].end() ? "not_run" : it->second.first;
            if (it == st[a.id].end()) lines.push_back("  reason " + k + ": no record");
            else
                for (const auto& u : it->second.second) lines.push_back("  uses " + u);
            if (rank(s) > rank(worst)) worst = s;
        }
        if (a.id == "authority") {
            if (rr4Blocker) worst = "blocker";
            else if (!tagsChecked && passing(worst)) {
                worst = "not_run";
                lines.push_back("  reason tags not checked");
            }
        }
        for (const auto& r : areaReasons[a.id]) lines.push_back("  reason " + r);
        std::cout << "area " << a.id << " " << worst << "\n";
        for (const auto& l : lines) std::cout << l << "\n";
        anyBlocker = anyBlocker || worst == "blocker";
        allPass = allPass && passing(worst);
    }
    for (const auto& r : rejects) std::cout << "reject " << r << "\n";
    for (const auto& t : tagLines) std::cout << t << "\n";
    std::cout << "note: recorders are declared, not authenticated\n";
    const std::string verdict = anyBlocker ? "blocked" : allPass ? "complete" : "incomplete";
    std::cout << "verdict " << verdict << "\n";

    const std::string act = action.empty() ? "merge" : action;
    std::string decision;
    if (act == "tag") {
        const bool ok = std::any_of(auths.begin(), auths.end(),
                                    [&](const Auth& a) { return a.action == "tag" && a.tag == tagName; });
        decision = ok ? "authorized: tag " + tagName : "HOLD (no owner authorization for tag " + tagName + ")";
    } else {
        const bool ok = std::any_of(auths.begin(), auths.end(), [&](const Auth& a) { return a.action == act; });
        if (verdict != "complete") decision = "HOLD (verdict " + verdict + ")";
        else if (!ok) decision = "HOLD (no owner authorization for " + act + ")";
        else decision = "authorized: " + act;
    }
    std::cout << "decision " << decision << "\n";
    std::cout << "release-checklist: verdict=" << verdict << " decision=" << decision << "\n";
    if (!action.empty() && decision.rfind("authorized", 0) != 0) return kExitDefects;
    return kExitOk;
}

int run(const Context& ctx) {
    if (hasFlag(ctx, "--validate")) return validate(ctx);
    if (hasFlag(ctx, "evaluate")) return evaluate(ctx);
    std::cout << "release-checklist: use --validate or evaluate (see the MG-1051 contract)\n";
    return kExitError;
}

// ---- self-test ----

std::string plantedChecklist(const std::string& tweak = "") {
    std::string areas;
    for (const auto& id : r8Areas()) {
        if (!areas.empty()) areas += ",";
        const std::string req = id == "musician_tasks" ? "\"t\",\"h\"" : "\"t\"";
        areas += "{\"id\":\"" + id + "\",\"title\":\"" + id + "\",\"blocking\":true,\"requires\":[" + req + "]}";
    }
    return "{\"schema\":\"midigenesis.release_checklist\",\"version\":1" + tweak +
           ",\"kinds\":{\"t\":{\"recorders\":[\"engineering\"]},\"h\":{\"recorders\":[\"owner\"]}},\"areas\":[" + areas +
           "]}";
}

void selfTest(Cases& c, const Context&) {
    TempTree t("release_checklist");
    const std::string cand(40, 'a'), other(40, 'b');
    auto valCtx = [&](const std::string& text) {
        t.write("cl.json", text);
        return Context{t.root(), std::nullopt, {"--validate", "--checklist", utf8(t.root() / "cl.json")}};
    };
    auto o = runCaptured(run, valCtx(plantedChecklist()));
    c.expect("valid", o.exit == kExitOk && o.contains("release-checklist: valid areas=15 kinds=2"));
    std::string missing = plantedChecklist();
    missing.replace(missing.find("{\"id\":\"arrangement\""), std::string("{\"id\":\"arrangement\",\"title\":\"arrangement\",\"blocking\":true,\"requires\":[\"t\"]},").size(), "");
    o = runCaptured(run, valCtx(missing));
    c.expect("missing-area", o.exit == kExitDefects && o.contains("missing section-8 area arrangement"));
    std::string unkKind = plantedChecklist();
    unkKind.replace(unkKind.find("\"requires\":[\"t\"]"), 16, "\"requires\":[\"zz\"]");
    o = runCaptured(run, valCtx(unkKind));
    c.expect("undefined-kind", o.exit == kExitDefects && o.contains("undefined kind zz"));
    o = runCaptured(run, valCtx(plantedChecklist(",\"extra\":1")));
    c.expect("unknown-key", o.exit == kExitDefects && o.contains("unknown key extra"));
    std::string notBlocking = plantedChecklist();
    notBlocking.replace(notBlocking.find("\"blocking\":true"), 15, "\"blocking\":false");
    o = runCaptured(run, valCtx(notBlocking));
    c.expect("blocking-required", o.exit == kExitDefects && o.contains("blocking must be true"));

    t.write("cl.json", plantedChecklist());
    t.write("ev/logs/gate.log", "gate pass\n");
    const std::string logSha = mg::sha256Hex(std::string("gate pass\n"));
    auto rec = [&](const std::string& file, const std::string& area, const std::string& kind, const std::string& status,
                   const std::string& extra = "", const std::string& candidate = "", const std::string& by = "engineering") {
        t.write("ev/" + file,
                "{\"schema\":\"midigenesis.release_evidence\",\"version\":1,\"area\":\"" + area + "\",\"kind\":\"" + kind +
                    "\",\"candidate\":\"" + (candidate.empty() ? cand : candidate) + "\",\"status\":\"" + status +
                    "\",\"recorded_by\":\"" + by + "\"" +
                    (extra.find("tree_clean") == std::string::npos ? ",\"tree_clean\":true" : "") +
                    (extra.find("attempts") == std::string::npos ? ",\"attempts\":1" : "") +
                    (extra.find("passed_on_rerun") == std::string::npos ? ",\"passed_on_rerun\":false" : "") +
                    (extra.find("files") == std::string::npos
                         ? ",\"files\":[{\"path\":\"logs/gate.log\",\"sha256\":\"" + logSha + "\"}]"
                         : "") +
                    extra + "}");
    };
    auto auth = [&](const std::string& file, const std::string& action, const std::string& candidate,
                    const std::string& tag = "", const std::string& by = "owner") {
        t.write("ev/" + file, "{\"schema\":\"midigenesis.release_authorization\",\"version\":1,\"action\":\"" + action +
                                  "\",\"candidate\":\"" + candidate + "\",\"tag\":\"" + tag + "\",\"recorded_by\":\"" + by +
                                  "\",\"owner_words\":\"planted\",\"time\":\"2026-12-09\",\"session\":\"self-test\"}");
    };
    auto ev = [&](std::vector<std::string> extra = {}, const std::string& tree = "yes") {
        Context k{t.root(), std::nullopt,
                  {"evaluate", "--checklist", utf8(t.root() / "cl.json"), "--evidence", utf8(t.root() / "ev"),
                   "--candidate", cand, "--tree-clean", tree, "--git-dir", utf8(t.root() / "git")}};
        k.args.insert(k.args.end(), extra.begin(), extra.end());
        return runCaptured(run, k);
    };
    t.write("git/HEAD", "ref: refs/heads/main\n");

    o = ev();
    c.expect("empty-not-run", o.exit == kExitOk && o.contains("area arrangement not_run") &&
                                  o.contains("verdict=incomplete decision=HOLD (verdict incomplete)") &&
                                  o.contains("note: recorders are declared, not authenticated") &&
                                  o.contains("tags: 0 found"));
    rec("a1.json", "arrangement", "t", "technical_pass");
    o = ev();
    c.expect("current-pass", o.contains("area arrangement technical_pass") && o.contains("  uses a1.json"));
    rec("a1.json", "arrangement", "t", "technical_pass", "", other);
    o = ev();
    c.expect("stale-candidate", o.contains("area arrangement stale") && o.contains("stale: candidate bbbbbbbbbbbb"));
    rec("a1.json", "arrangement", "t", "technical_pass", ",\"tree_clean\":false");
    o = ev();
    c.expect("stale-dirty-record", o.contains("area arrangement stale") && o.contains("recorded from a dirty tree"));
    rec("a1.json", "arrangement", "t", "technical_pass");
    o = ev({}, "no");
    c.expect("stale-dirty-eval", o.contains("area arrangement stale") && o.contains("evaluation tree dirty"));
    t.write("ev/logs/gate.log", "edited\n");
    o = ev();
    c.expect("stale-changed-file", o.contains("stale: file changed logs/gate.log"));
    t.remove("ev/logs/gate.log");
    o = ev();
    c.expect("stale-missing-file", o.contains("stale: file missing logs/gate.log"));
    t.write("ev/logs/gate.log", "gate pass\n");
    rec("a1.json", "arrangement", "t", "technical_pass", ",\"passed_on_rerun\":true,\"attempts\":2");
    o = ev();
    c.expect("rerun", o.contains("area arrangement passed_on_rerun") && o.contains("verdict=incomplete"));
    rec("a1.json", "arrangement", "t", "technical_pass", ",\"files\":[{\"path\":\"../x\",\"sha256\":\"0\"}]");
    c.expect("path-escape", ev().exit == kExitError);
    rec("a1.json", "nowhere", "t", "technical_pass");
    c.expect("unknown-area", ev().exit == kExitError);
    rec("a1.json", "arrangement", "zz", "technical_pass");
    c.expect("unknown-kind", ev().exit == kExitError);
    rec("a1.json", "arrangement", "t", "technical_pass", "", "123");
    c.expect("bad-candidate-record", ev().exit == kExitError);
    Context badCand{t.root(), std::nullopt, {"evaluate", "--evidence", utf8(t.root() / "ev"), "--candidate", "abc", "--tree-clean", "yes"}};
    c.expect("bad-candidate-arg", runCaptured(run, badCand).exit == kExitError);
    t.remove("ev/a1.json");

    rec("m1.json", "musician_tasks", "h", "human_observed", "", "", "engineering");
    o = ev();
    c.expect("recorder-not-allowed", o.contains("reject m1.json: recorder engineering not allowed for h") &&
                                         o.contains("area musician_tasks not_run"));
    rec("m1.json", "musician_tasks", "h", "unavailable", "", "", "owner");
    o = ev();
    c.expect("unavailable", o.contains("area musician_tasks unavailable"));

    // full set, duplicate worst wins, blocker
    for (const auto& id : r8Areas()) rec(id + ".json", id, "t", "technical_pass");
    rec("m1.json", "musician_tasks", "h", "human_observed", "", "", "owner");
    o = ev();
    c.expect("complete", o.contains("verdict=complete decision=HOLD (no owner authorization for merge)"));
    o = ev({"--action", "merge"});
    c.expect("hold-exit", o.exit == kExitDefects && o.contains("decision HOLD"));
    rec("dup.json", "arrangement", "t", "unavailable");
    o = ev();
    c.expect("duplicate-worst", o.contains("area arrangement unavailable") && o.contains("verdict=incomplete"));
    rec("dup.json", "arrangement", "t", "blocker", ",\"tree_clean\":false");
    o = ev();
    c.expect("blocker", o.contains("area arrangement blocker") && o.contains("verdict=blocked"));
    t.remove("ev/dup.json");

    auth("z1.json", "merge", other);
    o = ev({"--action", "merge"});
    c.expect("auth-other-candidate", o.exit == kExitDefects && o.contains("authorization for another candidate"));
    auth("z1.json", "merge", cand, "", "pm");
    o = ev({"--action", "merge"});
    c.expect("auth-not-owner", o.exit == kExitDefects && o.contains("not recorded by the owner"));
    auth("z1.json", "merge", cand);
    o = ev({"--action", "merge"});
    c.expect("auth-merge", o.exit == kExitOk && o.contains("decision=authorized: merge"));
    o = ev({"--action", "release"});
    c.expect("auth-names-action", o.exit == kExitDefects && o.contains("HOLD (no owner authorization for release)"));

    t.write("git/refs/tags/v1", cand + "\n");
    t.write("git/packed-refs", "# pack-refs\n" + other + " refs/tags/rc/v0\n^" + cand + "\n");
    o = ev();
    c.expect("rr4-unauthorized", o.contains("tags: 2 found") && o.contains("tag v1 UNAUTHORIZED") &&
                                     o.contains("tag rc/v0 UNAUTHORIZED") && o.contains("area authority blocker") &&
                                     o.contains("verdict=blocked"));
    auth("z2.json", "tag", cand, "v1");
    auth("z3.json", "tag", cand, "rc/v0");
    o = ev();
    c.expect("rr4-authorized", o.contains("tag v1 authorized") && o.contains("verdict=complete"));
    o = ev({"--action", "tag", "--tag", "v2"});
    c.expect("tag-action-hold", o.exit == kExitDefects && o.contains("HOLD (no owner authorization for tag v2)"));
    o = ev({"--action", "tag", "--tag", "v1"});
    c.expect("tag-action-authorized", o.exit == kExitOk && o.contains("authorized: tag v1"));
    Context noGit{t.root(), std::nullopt,
                  {"evaluate", "--checklist", utf8(t.root() / "cl.json"), "--evidence", utf8(t.root() / "ev"),
                   "--candidate", cand, "--tree-clean", "yes"}};
    o = runCaptured(run, noGit);
    c.expect("tags-not-checked", o.contains("tags: not checked") && o.contains("area authority not_run") &&
                                     o.contains("reason tags not checked") && o.contains("verdict=incomplete"));
    t.write("ev/bad.json", "{\"schema\":\"other\",\"version\":1,\"candidate\":\"" + cand + "\"}");
    o = ev();
    c.expect("unknown-schema", o.exit == kExitError && o.contains("bad.json"));
}

}  // namespace

MG_REPO_CHECK(release_checklist, "release-checklist",
              "MG-1051: typed release checklist evaluated against evidence bound to one exact candidate (RR4 tags)",
              run, selfTest);

}  // namespace mg::repo_check
