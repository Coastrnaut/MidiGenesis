// MG-3608: studio audibility plan|receipt|check (owner decisions 108 and 110). A velocity below a key's old minimum is
// allowed only with a passing REAPER receipt for that exact cell. `plan` checks the operator permit and the pinned
// setup and writes the job list for tools/daw/audibility_probe.lua (run by the Music session inside REAPER; builds and
// tests never need REAPER); `receipt` turns each raw measurement into one immutable, content-addressed receipt;
// `check` lists a candidate's new low velocities and refuses any without a passing receipt on the same template.
// Offline: starts nothing, contacts nothing. Contract: specs/3608-mg-3608-audibility-receipts/contracts/audibility.md.
// MCP: none on purpose. These commands read and write host files by path, and the MCP server exposes no file-system
// tools (projects are addressed by id only), so the commands are CLI-only (parity map: cli_only).
#include <algorithm>
#include <cmath>
#include <cstdlib>
#include <limits>
#include <fstream>
#include <map>
#include <set>
#include <sstream>
#include <string>
#include <utility>

#include "studio_core.h"

#include "midigenesis/analysis/audibility.h"
#include "midigenesis/core/fs.h"
#include "midigenesis/core/platform.h"
#include "midigenesis/core/project.h"
#include "midigenesis/midi/smf.h"
#include "midigenesis/workspace/utc_time.h"

namespace mg::studio {

namespace {

namespace fs = std::filesystem;
namespace au = analysis::audibility;
using R = Result<Json>;

constexpr const char* kPlanSchema = "mg.audibility.plan/1";
constexpr const char* kPermitSchema = "mg.audibility.permit/1";
constexpr std::int64_t kPermitMaxMs = 2LL * 3600 * 1000;
// sha256 of tools/daw/audibility_probe.lua at configure time (src/CMakeLists.txt): the only probe script whose receipts
// count. A receipt pins the hash of the script that actually rendered (lead, 2026-12-16).
#ifndef MG_AUDIBILITY_PROBE_LUA_SHA256
#error "MG_AUDIBILITY_PROBE_LUA_SHA256 must be defined by the build"
#endif
constexpr const char* kProbeLuaSha = MG_AUDIBILITY_PROBE_LUA_SHA256;

// sha256 of a file, or "" when it cannot be read.
std::string fileSha(const fs::path& p) {
    auto b = midi::readFileBytes(pathToUtf8(p));
    return b ? sha256Hex(b.value()) : std::string();
}

Json schemaOf(const char* text) {
    auto j = Json::parse(text);
    return j.ok() ? j.value() : Json();
}

std::string argOf(const Invocation& inv, std::size_t i) {
    const Json& a = inv.params["args"];
    if (!a.isArray() || a.size() <= i || !a.asArray()[i].isString()) return {};
    return a.asArray()[i].asString();
}

Result<std::vector<std::uint8_t>> bytesOf(const std::string& path, const char* what) {
    auto b = midi::readFileBytes(pathToUtf8(pathFromUtf8(path)));
    if (!b) return Error{"studio.io.audibility", std::string("cannot read ") + what + ": " + path};
    return b.value();
}

Result<Json> jsonOf(const std::string& path, const char* what) {
    auto b = bytesOf(path, what);
    if (!b) return b.error();
    auto j = Json::parse(std::string(b.value().begin(), b.value().end()));
    if (!j) return Error{"studio.parse.audibility", std::string(what) + " is not JSON: " + j.error().message};
    return j.value();
}

std::string shaOfBytes(const std::vector<std::uint8_t>& b) { return sha256Hex(b); }

// The folder identity used for the kit (fx_state_sha256) and for a title's mix (mix_sha256): sha256 of the lines
// "<file name>\t<sha256 of the file>\n" for the listed files that exist, in name order. Absent files are left out.
// `contents`, when given, gets the bytes of each of these files.
Result<std::string> folderSha(const fs::path& dir, std::initializer_list<const char*> names, std::map<std::string, std::string>* contents = nullptr) {
    std::string lines;
    std::vector<std::string> sorted(names.begin(), names.end());
    std::sort(sorted.begin(), sorted.end());
    std::error_code ec;
    if (!fs::is_directory(dir, ec)) return Error{"studio.io.audibility", "missing folder " + pathToUtf8(dir)};
    for (const auto& n : sorted) {
        const fs::path f = dir / n;
        if (!fs::exists(f, ec)) continue;
        auto b = midi::readFileBytes(pathToUtf8(f));
        if (!b) return Error{"studio.io.audibility", "cannot read " + pathToUtf8(f)};
        lines += n + "\t" + sha256Hex(b.value()) + "\n";
        if (contents) (*contents)[n].assign(b.value().begin(), b.value().end());
    }
    return sha256Hex(lines);
}
constexpr std::initializer_list<const char*> kKitFiles = {"fx-funk2.tsv", "kset.tsv", "levels.tsv"};
constexpr std::initializer_list<const char*> kMixFiles = {"gain.tsv", "lowcut.tsv", "fxset.tsv", "delay.txt"};

// The working root holds the lease, the journal, the jobs and the receipts; never inside build/funk-coordination.
Result<fs::path> rootOf(const Invocation& inv) {
    const std::string r = inv.params["root"].asString();
    if (r.empty()) return Error{"studio.usage.audibility", "--root DIR is required (the working root, for example MG_ROOT)"};
    const fs::path p = fs::absolute(pathFromUtf8(r));
    for (const auto& part : p)
        if (pathToUtf8(part) == "funk-coordination")
            return Error{"studio.refused.audibility.root", "the working root must not be inside build/funk-coordination"};
    return p;
}

Status writeNew(Invocation& inv, const fs::path& file, const std::string& text) {
    std::error_code ec;
    fs::create_directories(file.parent_path(), ec);
    auto st = midi::writeFileAtomic(pathToUtf8(file), std::vector<std::uint8_t>(text.begin(), text.end()));
    if (st.ok() || st.error().code != "io.folder_flush") return st;
    inv.warnFolderNotFlushed(st.error().message);  // the file is in place
    return okStatus();
}

// As writeNew, but never over a file: io.exists when there is one, also when another program made it in that instant.
Status writeOnlyNew(Invocation& inv, const fs::path& file, const std::string& text) {
    std::error_code ec;
    fs::create_directories(file.parent_path(), ec);
    platform::SaveOptions options;
    options.keepUnconfirmed = true;
    auto st = platform::saveNew(file, text, options);
    if (st.ok() || st.error().code != "io.folder_flush") return st;
    inv.warnFolderNotFlushed(st.error().message);
    return okStatus();
}

// MG-4917: the text of a plan.json or jobs.tsv with the sha256 of this permit in place of its own. Unchanged when the text
// holds no whole sha256 at that place, so that whatever else a person wrote there counts as an edit.
std::string withPermit(std::string text, const std::string& permitSha) {
    for (const std::string before : {"permit\t", "\"permit_sha256\": \""}) {
        const auto at = text.find(before);
        if (at == std::string::npos) continue;
        const auto from = at + before.size();
        const auto end = text.find_first_not_of("0123456789abcdef", from);
        if (end != std::string::npos && end - from == permitSha.size()) return text.replace(from, permitSha.size(), permitSha);
    }
    return text;
}

std::string fmt(double x) {
    std::ostringstream s;
    s.precision(6);
    s << std::fixed << x;
    return s.str();
}

// ---------------- plan ----------------
R cmdPlan(Invocation& inv) {
    const std::string cellsPath = argOf(inv, 0);
    if (cellsPath.empty() || inv.params["template"].asString().empty() || inv.params["permit"].asString().empty())
        return R::fail("studio.usage.audibility",
                       "usage: studio audibility plan CELLS --template RPP --kit DIR --mix DIR --permit FILE --root DIR");
    auto root = rootOf(inv);
    if (!root) return R(root.error());
    auto cellsBytes = bytesOf(cellsPath, "the cell list");
    if (!cellsBytes) return R(cellsBytes.error());
    auto cellsJson = Json::parse(std::string(cellsBytes.value().begin(), cellsBytes.value().end()));
    if (!cellsJson) return R::fail("studio.parse.audibility", "the cell list is not JSON");
    auto cells = au::cellsFromJson(cellsJson.value());
    if (!cells) return R::fail("studio.validation.audibility", cells.error().message);
    if (cells.value().empty()) return R::fail("studio.validation.audibility", "the cell list holds no cells");

    // Operator permit: its sha256 must be in MG_AUDIBILITY_PERMIT; offline, at most 2 h ahead, naming these cells.
    auto permitBytes = bytesOf(inv.params["permit"].asString(), "the operator permit");
    if (!permitBytes) return R(permitBytes.error());
    const std::string permitSha = shaOfBytes(permitBytes.value());
    const char* env = std::getenv("MG_AUDIBILITY_PERMIT");
    if (!env || permitSha != env)
        return R::fail("studio.refused.audibility.permit", "MG_AUDIBILITY_PERMIT does not hold the sha256 of the operator permit");
    auto permit = Json::parse(std::string(permitBytes.value().begin(), permitBytes.value().end()));
    if (!permit || permit.value()["schema"].asString() != kPermitSchema || !permit.value()["offline"].asBool())
        return R::fail("studio.refused.audibility.permit", "the permit must be a mg.audibility.permit/1 object with offline true");
    std::string expiresText = permit.value()["expires_utc"].asString();
    if (expiresText.size() == 20 && expiresText[19] == 'Z' && expiresText[10] == 'T') expiresText.insert(19, ".000");
    auto expires = ws::parseUtc(expiresText);
    const ws::UtcTime now = inv.now ? inv.now() : ws::utcNow();
    if (!expires || expires.value().ms <= now.ms || expires.value().ms - now.ms > kPermitMaxMs)
        return R::fail("studio.refused.audibility.permit", "the permit is expired or runs more than 2 h ahead");
    if (permit.value()["cells_sha256"].asString() != shaOfBytes(cellsBytes.value()) ||
        permit.value()["cell_count"].asInt(-1) != static_cast<std::int64_t>(cells.value().size()))
        return R::fail("studio.refused.audibility.permit", "the permit does not name this cell list (cells_sha256, cell_count)");

    // Pinned setup: the template project, the kit state and each title's mix.
    const fs::path tpl = fs::absolute(pathFromUtf8(inv.params["template"].asString()));
    auto tplBytes = bytesOf(pathToUtf8(tpl), "the template project");
    if (!tplBytes) return R(tplBytes.error());
    const std::string tplSha = shaOfBytes(tplBytes.value());
    if (inv.params["kit"].asString().empty() || inv.params["mix"].asString().empty())
        return R::fail("studio.usage.audibility", "--kit DIR (fx-funk2.tsv, kset.tsv, levels.tsv) and --mix DIR (one folder per title) are required");
    const fs::path kit = fs::absolute(pathFromUtf8(inv.params["kit"].asString()));
    const fs::path mix = fs::absolute(pathFromUtf8(inv.params["mix"].asString()));
    auto kitSha = folderSha(kit, kKitFiles);
    if (!kitSha) return R(kitSha.error());
    if (permit.value()["template_sha256"].asString() != tplSha)
        return R::fail("studio.refused.audibility.permit", "the permit names another template");
    std::map<std::string, std::string> mixSha;
    for (const auto& c : cells.value()) {
        if (c.templateSha != tplSha) return R::fail("studio.validation.audibility", "cell " + c.id + " names another template sha256");
        if (c.json["template"]["fx_state_sha256"].asString() != kitSha.value())
            return R::fail("studio.validation.audibility", "cell " + c.id + " names another kit state (fx_state_sha256)");
        const std::string title = c.json["title"].asString();
        if (title.find_first_of("/\\:") != std::string::npos || title == "." || title == "..")
            return R::fail("studio.validation.audibility", "title must be one folder name");
        if (!mixSha.count(title)) {
            auto s = folderSha(mix / pathFromUtf8(title), kMixFiles);
            if (!s) return R(s.error());
            mixSha[title] = s.value();
        }
        if (c.json["mix_sha256"].asString() != mixSha[title])
            return R::fail("studio.validation.audibility", "cell " + c.id + " names another mix for title " + title);
    }
    std::error_code ec;
    if (fs::exists(root.value() / "lease.lock", ec))
        return R::fail("studio.refused.audibility.lease", "the working root is leased (lease.lock): a render may be running");

    // MG-4917: a cell id pins the content of its cell.json and of its mix, so a file with other content in a job folder is
    // not a job file of this command. plan.json and jobs.tsv change with every permit: an earlier one is kept under a new name.
    const auto otherContent = [&](const fs::path& file, const std::string* wanted) {
        if (!fs::exists(file, ec)) return false;
        const auto now = midi::readFileBytes(pathToUtf8(file));
        return !wanted || !now || std::string(now.value().begin(), now.value().end()) != *wanted;
    };
    std::string inTheWay;
    for (const auto& c : cells.value()) {
        const fs::path dir = root.value() / "jobs" / c.id;
        const std::string cellText = c.json.dump(2) + "\n";
        if (inTheWay.empty() && otherContent(dir / "cell.json", &cellText)) inTheWay = pathToUtf8(dir / "cell.json");
        for (const char* n : kMixFiles) {
            const fs::path src = mix / pathFromUtf8(c.json["title"].asString()) / n;
            std::string mixText;
            const bool given = fs::exists(src, ec);
            if (given) {
                const auto b = midi::readFileBytes(pathToUtf8(src));
                if (!b) return R::fail("studio.io.audibility", "cannot read " + pathToUtf8(src));
                mixText.assign(b.value().begin(), b.value().end());
            }
            if (inTheWay.empty() && otherContent(dir / n, given ? &mixText : nullptr)) inTheWay = pathToUtf8(dir / n);
        }
    }
    if (const fs::path file = root.value() / "plan.json"; inTheWay.empty() && fs::exists(file, ec)) {
        const auto old = jsonOf(pathToUtf8(file), "plan.json");
        if (!old || old.value()["schema"].asString() != kPlanSchema) inTheWay = pathToUtf8(file);
    }
    if (const fs::path file = root.value() / "jobs.tsv"; inTheWay.empty() && fs::exists(file, ec)) {
        const auto old = midi::readFileBytes(pathToUtf8(file));
        if (!old || std::string(old.value().begin(), old.value().end()).rfind("permit\t", 0) != 0) inTheWay = pathToUtf8(file);
    }
    const auto foreign = [](const std::string& file, const std::string& state) {
        return R::fail("studio.output.exists", "a file that this command did not write has the name of a job file: " + file + "; " + state +
                                                   "; move it away or choose another --root");
    };
    if (!inTheWay.empty()) return foreign(inTheWay, "nothing was written");

    // Jobs: <root>/jobs/<cell id>/ with cell.json and the title's mix files; jobs.tsv for the REAPER script.
    std::ostringstream tsv;
    tsv << "permit\t" << permitSha << "\ttemplate\t" << pathToGenericUtf8(tpl) << "\tkit\t" << pathToGenericUtf8(kit) << "\n";
    JsonArray ids;
    for (const auto& c : cells.value()) {
        const fs::path dir = root.value() / "jobs" / c.id;
        if (!inv.dryRun) {
            if (auto s = writeNew(inv, dir / "cell.json", c.json.dump(2) + "\n"); !s) return R::fail("studio.io.audibility", s.error().message);
            // MG-4760: a job is planned only with the exact mix that the cell names. It is read and compared first, so that no copy of a
            // mix that changed meanwhile is ever made: after a stop the next plan would take it for another program's file.
            const std::string title = c.json["title"].asString();
            std::map<std::string, std::string> files;
            auto current = folderSha(mix / pathFromUtf8(title), kMixFiles, &files);
            if (!current) return R(current.error());
            if (current.value() != mixSha[title])
                return R::fail("studio.io.audibility", "the mix of title " + title + " changed while the plan was made; run the plan again");
            for (const auto& [name, content] : files) {
                if (fs::exists(dir / name, ec)) continue;  // MG-4917: one that is there has the same content
                const auto st = writeOnlyNew(inv, dir / name, content);
                if (st.ok()) continue;
                if (st.error().code == "io.exists") return foreign(pathToUtf8(dir / name), "no plan was written");
                return R::fail("studio.io.audibility", "cannot copy the mix file " + name + " of title " + title + " into the job folder");
            }
            auto copied = folderSha(dir, kMixFiles);
            if (!copied) return R(copied.error());
            if (copied.value() != mixSha[title])
                return R::fail("studio.io.audibility", "the job folder of cell " + c.id + " changed while the plan was made; run the plan again");
        }
        const Json& cc = c.json["cc"];
        std::string curve;
        for (const auto& p : cc["cc11_curve"].asArray())
            curve += (curve.empty() ? "" : ",") + fmt(p.asArray()[0].asDouble()) + ":" + std::to_string(p.asArray()[1].asInt());
        auto opt = [](const Json& v) { return v.isNull() ? std::string("-") : std::to_string(v.asInt()); };
        tsv << c.id << "\t" << pathToGenericUtf8(dir) << "\t" << c.track << "\t" << c.trigger << "\t" << c.velocity << "\t"
            << fmt(c.gateS) << "\t" << opt(cc["cc7"]) << "\t" << opt(cc["cc11"]) << "\t" << opt(cc["bend"]) << "\t"
            << opt(c.json["keyswitch"]) << "\t" << (curve.empty() ? "-" : curve) << "\n";
        ids.push_back(c.id);
    }
    JsonObject plan;
    plan["schema"] = kPlanSchema;
    plan["permit_sha256"] = permitSha;
    plan["template_path"] = pathToGenericUtf8(tpl);
    plan["template_sha256"] = tplSha;
    plan["fx_state_sha256"] = kitSha.value();
    plan["cells_sha256"] = shaOfBytes(cellsBytes.value());
    plan["cells"] = Json(ids);
    if (!inv.dryRun) {
        // MG-4917: an earlier plan may hold a person's edits, so each file that changes is first kept under a new name.
        const std::pair<const char*, std::string> planFiles[] = {{"plan.json", Json(plan).dump(2) + "\n"}, {"jobs.tsv", tsv.str()}};
        for (const auto& [name, content] : planFiles) {
            const fs::path file = root.value() / name;
            if (!otherContent(file, &content)) continue;
            const auto bytes = midi::readFileBytes(pathToUtf8(file));
            if (!bytes) return R::fail("studio.io.audibility", "cannot read " + pathToUtf8(file));
            const std::string earlier(bytes.value().begin(), bytes.value().end());
            if (withPermit(earlier, permitSha) == content) continue;  // only the permit is new: there is no edit to keep
            fs::path kept;
            for (int i = 1; kept.empty(); ++i) {
                const fs::path next = root.value() / (file.stem().string() + "-earlier-" + std::to_string(i) + file.extension().string());
                if (!fs::exists(next, ec)) kept = next;
            }
            if (!writeOnlyNew(inv, kept, earlier).ok())  // on the disk before the earlier file is replaced
                return R::fail("studio.io.audibility", "the earlier plan file could not be kept, so it was not replaced: " + pathToUtf8(file));
            inv.warnings.push_back("studio.audibility.kept: the earlier " + std::string(name) + " was kept as " + pathToUtf8(kept.filename()));
        }
        for (const auto& [name, content] : planFiles)
            if (auto s = writeNew(inv, root.value() / name, content); !s) return R::fail("studio.io.audibility", s.error().message);
    }
    JsonObject out;
    out["outcome"] = "planned";
    out["cells"] = static_cast<std::int64_t>(ids.size());
    out["template_sha256"] = tplSha;
    out["fx_state_sha256"] = kitSha.value();
    out["permit_sha256"] = permitSha;
    out["dry_run"] = inv.dryRun;
    return Json(out);
}

// ---------------- receipt ----------------
struct Written {
    std::string file;
    bool created = false;
};

// One receipt file per distinct body: <receipts>/<first 16 hex digits of the cell id>/<content sha>.json (the short
// folder keeps paths under the Windows limit); an existing file is never replaced.
Result<Written> storeReceipt(Invocation& inv, const fs::path& receipts, const au::Receipt& r, const std::string& createdUtc, bool dryRun) {
    const std::string folder = r.body["cell_id"].asString().substr(0, 16);
    const fs::path file = receipts / folder / (r.contentSha + ".json");
    std::error_code ec;
    Written w{folder + "/" + r.contentSha + ".json", false};
    if (fs::exists(file, ec) || dryRun) return w;
    Json body = r.body;
    body["created_utc"] = createdUtc;
    if (auto s = writeNew(inv, file, body.dump(2) + "\n"); !s) return Error{"studio.io.audibility", s.error().message};
    w.created = true;
    return w;
}

R cmdReceipt(Invocation& inv) {
    auto root = rootOf(inv);
    if (!root) return R(root.error());
    au::Rule rule;
    if (const std::string rp = inv.params["rule"].asString(); !rp.empty()) {
        auto rj = jsonOf(rp, "the rule file");
        if (!rj) return R(rj.error());
        auto r = au::ruleFromJson(rj.value());
        if (!r) return R::fail("studio.validation.audibility", r.error().message);
        rule = r.value();
    }
    const fs::path receipts = inv.params["receipts"].asString().empty() ? root.value() / "receipts"
                                                                        : fs::absolute(pathFromUtf8(inv.params["receipts"].asString()));
    // The plan (absent for recorded evidence): permit and template the measurements must match.
    std::error_code ec;
    Json plan;
    if (fs::exists(root.value() / "plan.json", ec)) {
        auto p = jsonOf(pathToUtf8(root.value() / "plan.json"), "plan.json");
        if (!p) return R(p.error());
        plan = p.value();
    }
    std::string tplNow;
    if (plan.isObject()) {
        auto t = bytesOf(plan["template_path"].asString(), "the template project");
        tplNow = t ? shaOfBytes(t.value()) : std::string();
    }
    const std::string created = ws::formatUtc(inv.now ? inv.now() : ws::utcNow());
    // One input per cell: a job folder's cell.json and measurement.json, or (amendment 002, --legacy) one row of an
    // mg.calibration-evidence events.tsv export, read in memory and never written next to the export.
    struct Input {
        std::string name;
        Json cell, measurement;
    };
    std::vector<Input> inputs;
    std::vector<fs::path> jobs;
    if (const std::string legacy = inv.params["legacy"].asString(); !legacy.empty()) {
        if (!inv.params["rendered"].isNumber())
            return R::fail("studio.usage.audibility", "--legacy needs --rendered S (seconds the calibration rendered after each attack)");
        const fs::path src = fs::absolute(pathFromUtf8(legacy));
        for (const auto& part : receipts)
            if (pathToUtf8(part) == "funk-coordination")
                return R::fail("studio.refused.audibility.root", "the receipt folder must not be inside build/funk-coordination");
        const fs::path srcDir = src.parent_path().lexically_normal();
        for (const fs::path& p : {root.value().lexically_normal(), receipts.lexically_normal()}) {
            const auto rel = p.lexically_relative(srcDir);
            if (!rel.empty() && *rel.begin() != "..")
                return R::fail("studio.refused.audibility.root", "the working root and the receipt folder must not be inside the export's folder");
        }
        auto bytes = bytesOf(pathToUtf8(src), "the legacy export");
        if (!bytes) return R(bytes.error());
        auto rows = au::legacyRows(std::string(bytes.value().begin(), bytes.value().end()), shaOfBytes(bytes.value()),
                                   inv.params["rendered"].asDouble());
        if (!rows) return R::fail("studio.validation.audibility", rows.error().message);
        // --rows title:written[:velocity],... keeps only those rows (all rows when absent).
        std::vector<std::vector<std::string>> wanted;
        for (const std::string& item : [&] {
                 std::vector<std::string> v(1);
                 for (char ch : inv.params["rows"].asString()) {
                     if (ch == ',') v.emplace_back();
                     else v.back() += ch;
                 }
                 return v;
             }()) {
            if (item.empty()) continue;
            std::vector<std::string> f(1);
            for (char ch : item) {
                if (ch == ':') f.emplace_back();
                else f.back() += ch;
            }
            if (f.size() < 2 || f.size() > 3) return R::fail("studio.usage.audibility", "--rows takes title:written[:velocity],...");
            wanted.push_back(f);
        }
        for (const auto& r : rows.value()) {
            const Json& c = r.cell;
            bool keep = wanted.empty();
            for (const auto& w : wanted)
                keep = keep || (w[0] == c["title"].asString() && w[1] == std::to_string(c["key"].asInt()) &&
                                (w.size() == 2 || w[2] == std::to_string(c["velocity"].asInt())));
            if (keep) inputs.push_back({"row " + std::to_string(r.measurement["source"]["row"].asInt()), c, r.measurement});
        }
        if (inputs.empty()) return R::fail("studio.io.audibility", "no export row matches --rows");
    } else {
        for (const auto& e : fs::directory_iterator(root.value() / "jobs", ec))
            if (e.is_directory() && fs::exists(e.path() / "measurement.json")) jobs.push_back(e.path());
        std::sort(jobs.begin(), jobs.end());
        if (jobs.empty()) return R::fail("studio.io.audibility", "no jobs/<cell>/measurement.json under the working root");
        for (const auto& dir : jobs) {
            auto cj = jsonOf(pathToUtf8(dir / "cell.json"), "cell.json");
            if (!cj) return R(cj.error());
            auto mj = jsonOf(pathToUtf8(dir / "measurement.json"), "measurement.json");
            if (!mj) return R(mj.error());
            inputs.push_back({pathToUtf8(dir.filename()), cj.value(), mj.value()});
        }
    }
    JsonArray rows;
    std::map<std::string, int> counts{{"pass", 0}, {"fail", 0}, {"unavailable", 0}};
    int createdCount = 0;
    const std::string binarySha = executableSha256();  // pinned in every receipt (Codex review)
    // The probe script (lead, 2026-12-16): the tool hashes the script itself. The path the Lua reports in
    // render.script_path comes first; --script FILE serves measurements from an older probe that named no path.
    const std::string scriptOpt = inv.params["script"].asString();
    for (const auto& in : inputs) {
        const fs::path dir = root.value() / "jobs" / pathFromUtf8(in.name);  // used only for job folders (not --legacy)
        auto cell = au::cellFromJson(in.cell);
        if (!cell) return R::fail("studio.validation.audibility", in.name + ": " + cell.error().message);
        const Json& m = in.measurement;
        if (m["schema"].asString() != au::kMeasurementSchema || m["cell_id"].asString() != cell.value().id)
            return R::fail("studio.validation.audibility", in.name + ": measurement is not for this cell");
        std::vector<std::string> problems;
        au::Levels levels;
        Json render = m["render"].isObject() ? m["render"] : Json::object();
        std::string from = "wav", wavSha;
        Json repeat;
        if (m["recorded"].isObject()) {  // older evidence: recorded numbers only (never accepted by check)
            from = "recorded";
            const Json& r = m["recorded"];
            levels.peakDbfs = r["peak_dbfs"].asDouble(-180.0);
            levels.silent = levels.peakDbfs <= -180.0;
            if (r["preroll_peak_dbfs"].isNumber()) levels.prerollPeakDbfs = r["preroll_peak_dbfs"].asDouble();
            levels.renderedAfterAttackS = r["rendered_after_attack_s"].asDouble(0);
            levels.railSamples = r["rail_samples"].asInt(0);
            levels.loudnessKnown = r["momentary_lufs"].isArray();
            if (levels.loudnessKnown)
                for (const auto& x : r["momentary_lufs"].asArray())
                    levels.momentaryLufs.push_back(x.isNumber() ? x.asDouble() : -std::numeric_limits<double>::infinity());
            render = Json(JsonObject{{"source", m["source"]}});
        } else {
            const Json& rb = m["readback"];
            for (const auto& p : rb["problems"].asArray()) problems.push_back("readback: " + p.asString());
            if (rb["emitted_velocity"].asInt(-1) != cell.value().velocity) problems.push_back("readback: emitted velocity differs from the cell");
            if (rb["emitted_key"].asInt(-1) != cell.value().trigger) problems.push_back("readback: emitted key differs from the cell trigger");
            if (!(std::fabs(rb["time_error_s"].asDouble(1.0)) <= 0.0005)) problems.push_back("readback: attack time error above 0.5 ms");
            if (render["reaper_version"].asString() != cell.value().json["template"]["reaper_version"].asString())
                problems.push_back("REAPER version differs from the cell's setup");
            if (!plan.isObject() || render["permit_sha256"].asString() != plan["permit_sha256"].asString())
                problems.push_back("render is not bound to this plan's operator permit");
            if (tplNow != cell.value().templateSha) problems.push_back("template project changed or missing since planning");
            // The session FX state the script dumped right before rendering (every plug-in parameter of every track).
            if (auto fx = midi::readFileBytes(pathToUtf8(dir / "fx-state.tsv")); fx)
                render["session_fx_sha256"] = shaOfBytes(fx.value());
            else
                problems.push_back("session FX state not recorded (fx-state.tsv)");
            std::vector<std::string> wavs{m["wav"].asString()};
            for (const auto& x : m["repeats"].asArray()) wavs.push_back(x.asString());
            std::vector<au::Levels> all;
            for (std::size_t i = 0; i < wavs.size(); ++i) {
                const std::string& w = wavs[i];
                if (w.empty() || w.find_first_of("/\\:") != std::string::npos) { problems.push_back("wav must be a file name in the job folder"); break; }
                auto b = midi::readFileBytes(pathToUtf8(dir / pathFromUtf8(w)));
                if (!b) { problems.push_back("wav missing: " + w); break; }
                if (i == 0) wavSha = shaOfBytes(b.value());
                auto pcm = au::readWav(b.value());
                if (!pcm) { problems.push_back(pcm.error().message); break; }
                if (pcm.value().channels != 2) problems.push_back("render is not stereo");
                const double attack = render["attack_s"].asDouble() - render["origin_s"].asDouble();
                all.push_back(au::measure(pcm.value(), attack, au::windowFor(cell.value().gateS, rule), rule));
                render["sample_rate"] = pcm.value().sampleRate;
                render["bits"] = pcm.value().bits;
                render["float"] = pcm.value().isFloat;
            }
            if (!all.empty()) levels = all.front();
            else problems.push_back("nothing measured");
            if (!all.empty()) {
                double pLo = 1e9, pHi = -1e9, mLo = 1e9, mHi = -1e9;
                for (const auto& l : all) {
                    double mx = -std::numeric_limits<double>::infinity();
                    for (double v : l.momentaryLufs) mx = std::max(mx, v);
                    pLo = std::min(pLo, l.peakDbfs), pHi = std::max(pHi, l.peakDbfs), mLo = std::min(mLo, mx), mHi = std::max(mHi, mx);
                }
                JsonObject rep;
                rep["n"] = static_cast<std::int64_t>(all.size());
                rep["peak_spread_db"] = std::round((pHi - pLo) * 1e4) / 1e4;
                rep["momentary_max_spread_db"] = std::isfinite(mHi - mLo) ? Json(std::round((mHi - mLo) * 1e4) / 1e4) : Json();
                repeat = Json(rep);
            }
        }
        if (from == "wav") {
            std::string sp = render["script_path"].asString();
            if (sp.empty() || !fs::exists(pathFromUtf8(sp), ec)) sp = scriptOpt;
            const std::string ss = sp.empty() ? std::string() : fileSha(fs::absolute(pathFromUtf8(sp)));
            if (ss.empty()) problems.push_back("probe script not found to hash (render.script_path or --script)");
            else if (ss != kProbeLuaSha) problems.push_back("probe script differs from this build's audibility_probe.lua");
            render["script_sha256"] = ss.empty() ? Json() : Json(ss);
        }
        const au::Verdict v = au::judge(cell.value(), levels, rule, problems);
        au::Receipt r = au::makeReceipt(cell.value(), levels, v, rule, render, from, wavSha, binarySha);
        if (!repeat.isNull()) {
            r.body["repeat"] = repeat;
            r.contentSha = sha256Hex(r.body.dump());
        }
        auto w = storeReceipt(inv, receipts, r, created, inv.dryRun);
        if (!w) return R(w.error());
        createdCount += w.value().created ? 1 : 0;
        ++counts[v.verdict];
        JsonObject row;
        row["cell_id"] = cell.value().id;
        row["track"] = cell.value().track;
        row["trigger"] = cell.value().trigger;
        row["velocity"] = cell.value().velocity;
        row["verdict"] = v.verdict;
        JsonArray rs;
        for (const auto& x : v.reasons) rs.push_back(x);
        row["reasons"] = Json(rs);
        row["receipt"] = w.value().file;
        row["created"] = w.value().created;
        rows.push_back(Json(row));
    }
    JsonObject out;
    out["outcome"] = "receipted";
    out["pass"] = counts["pass"];
    out["fail"] = counts["fail"];
    out["unavailable"] = counts["unavailable"];
    out["created"] = createdCount;
    out["rule"] = au::ruleJson(rule);
    out["receipts"] = Json(rows);
    return Json(out);
}

// ---------------- check ----------------
struct Indexed {
    std::string verdict;
    std::string measuredFrom;
    std::string scriptSha;  // pins.probe_script_sha256, "" when null
};

// Every receipt whose file name is the sha256 of its body without created_utc; others are counted as invalid.
void indexReceipts(const fs::path& dir, std::map<std::string, std::vector<Indexed>>& byCell, std::map<std::string, Json>& byLoose,
                   int& invalid) {
    std::error_code ec;
    for (const auto& cdir : fs::directory_iterator(dir, ec)) {
        if (!cdir.is_directory()) continue;
        for (const auto& f : fs::directory_iterator(cdir.path(), ec)) {
            if (f.path().extension() != ".json") continue;
            auto b = midi::readFileBytes(pathToUtf8(f.path()));
            if (!b) { ++invalid; continue; }
            auto j = Json::parse(std::string(b.value().begin(), b.value().end()));
            if (!j || !j.value().isObject()) { ++invalid; continue; }
            Json body = j.value();
            body.mutObject().erase("created_utc");
            if (sha256Hex(body.dump()) != pathToUtf8(f.path().stem()) || body["schema"].asString() != au::kReceiptSchema ||
                body["cell_id"].asString().substr(0, 16) != pathToUtf8(cdir.path().filename()) || sha256Hex(body["cell"].dump()) != body["cell_id"].asString()) {
                ++invalid;
                continue;
            }
            const Json& ps = body["pins"]["probe_script_sha256"];
            byCell[body["cell_id"].asString()].push_back({body["verdict"].asString(), body["measured_from"].asString(),
                                                          ps.isString() ? ps.asString() : std::string()});
            Json loose = body["cell"];
            loose.mutObject().erase("template");
            byLoose[sha256Hex(loose.dump())] = body["cell"]["template"];
        }
    }
}

// Owner decision 140: `check --keys KEYS.json --receipts DIR [--setup SETUP.json]` answers, per key cell (title, track,
// written key, velocity), whether a passing receipt exists for exactly that key cell (on the setup's template when given).
// Codex review: each key cell also states its context (mix_sha256, shift, cc7, cc11, keyswitch; the last three may be
// null), and a receipt counts only when it matches all of it. Owner decision 141: an optional gate_ticks asks for a
// receipt measured at that gate within +-1 tick (a longer-gate receipt does not prove a shorter note).
R cmdCheckKeys(Invocation& inv) {
    if (inv.params["receipts"].asString().empty())
        return R::fail("studio.usage.audibility", "usage: studio audibility check --keys KEYS.json --receipts DIR [--setup SETUP.json]");
    auto keys = jsonOf(inv.params["keys"].asString(), "the key cell list");
    if (!keys) return R(keys.error());
    if (keys.value()["schema"].asString() != "mg.audibility.keys/1" || !keys.value()["cells"].isArray())
        return R::fail("studio.validation.audibility", "the key cell list must be {\"schema\": \"mg.audibility.keys/1\", \"cells\": [{title, track, key, velocity, mix_sha256, shift, gate_ticks, cc7, cc11, keyswitch}]}");
    Json templ;
    if (const std::string sp = inv.params["setup"].asString(); !sp.empty()) {
        auto setup = jsonOf(sp, "the setup");
        if (!setup) return R(setup.error());
        templ = setup.value()["template"];
    }
    int invalid = 0;
    const auto index = au::loadKeyReceipts(pathToUtf8(fs::absolute(pathFromUtf8(inv.params["receipts"].asString()))), &invalid, kProbeLuaSha);
    JsonArray rows;
    int proven = 0, refused = 0;
    for (const auto& k : keys.value()["cells"].asArray()) {
        if (!k["title"].isString() || !k["track"].isString() || !k["key"].isInt() || !k["velocity"].isInt())
            return R::fail("studio.validation.audibility", "a key cell needs title, track, key and velocity");
        au::KeyCell cell{k["title"].asString(), k["track"].asString(), static_cast<int>(k["key"].asInt()), static_cast<int>(k["velocity"].asInt())};
        cell.mixSha = k["mix_sha256"].asString();
        if (k["shift"].isInt()) cell.shift = static_cast<int>(k["shift"].asInt());
        if (!k["gate_ticks"].isNull() && !k["gate_ticks"].isInt())
            return R::fail("studio.validation.audibility", "a key cell's gate_ticks must be an integer or absent");
        if (k["gate_ticks"].isInt()) cell.gateTicks = k["gate_ticks"].asInt();
        // A missing cc7/cc11/keyswitch is not the same as null: it leaves the context unstated (refused).
        cell.cc7 = k.contains("cc7") ? k["cc7"] : Json("unstated");
        cell.cc11 = k.contains("cc11") ? k["cc11"] : Json("unstated");
        cell.keyswitch = k.contains("keyswitch") ? k["keyswitch"] : Json("unstated");
        const auto pr = index.proof(cell, templ);
        (pr.status == "proven" ? proven : refused)++;
        JsonObject row;
        row["title"] = cell.title;
        row["track"] = cell.track;
        row["key"] = cell.key;
        row["velocity"] = cell.velocity;
        row["gate_ticks"] = cell.gateTicks ? Json(*cell.gateTicks) : Json();
        row["status"] = pr.status;
        row["receipts"] = pr.receipts;
        if (!pr.reason.empty()) row["reason"] = pr.reason;
        rows.push_back(Json(row));
    }
    JsonObject out;
    out["outcome"] = refused == 0 ? "ok" : "refused";
    out["new_low_notes"] = 0;
    out["proven"] = proven;
    out["refused"] = refused;
    out["cells"] = static_cast<std::int64_t>(rows.size());
    out["invalid_receipts"] = invalid;
    out["notes"] = Json(JsonArray{});
    out["keys"] = Json(rows);
    return Json(out);
}

R cmdCheck(Invocation& inv) {
    if (!inv.params["keys"].asString().empty()) return cmdCheckKeys(inv);
    const std::string candidate = argOf(inv, 0);
    if (candidate.empty() || inv.params["parent"].asString().empty() || inv.params["setup"].asString().empty() ||
        inv.params["receipts"].asString().empty())
        return R::fail("studio.usage.audibility", "usage: studio audibility check CANDIDATE.mid --parent PARENT.mid --setup SETUP.json --receipts DIR [--cells OUT]");
    auto cand = bytesOf(candidate, "the candidate MIDI");
    if (!cand) return R(cand.error());
    auto par = bytesOf(inv.params["parent"].asString(), "the parent MIDI");
    if (!par) return R(par.error());
    auto setup = jsonOf(inv.params["setup"].asString(), "the setup");
    if (!setup) return R(setup.error());
    auto lows = au::newLows(cand.value(), par.value(), setup.value());
    if (!lows) return R::fail("studio.validation.audibility", lows.error().message);
    std::map<std::string, std::vector<Indexed>> byCell;
    std::map<std::string, Json> byLoose;
    int invalid = 0;
    indexReceipts(fs::absolute(pathFromUtf8(inv.params["receipts"].asString())), byCell, byLoose, invalid);

    JsonArray rows, cellList;
    std::set<std::string> listed;
    int refused = 0, proven = 0;
    for (const auto& n : lows.value()) {
        std::string status = "proven", reason;
        auto it = byCell.find(n.cell.id);
        if (it == byCell.end()) {
            Json loose = n.cell.json;
            loose.mutObject().erase("template");
            auto other = byLoose.find(sha256Hex(loose.dump()));
            status = "refused";
            const Json& want = n.cell.json["template"];
            if (other == byLoose.end()) reason = "no receipt for this cell";
            else if (other->second["rpp_sha256"].asString() != want["rpp_sha256"].asString())
                reason = "receipt only on a different template (" + other->second["rpp_sha256"].asString().substr(0, 12) + ")";
            else if (other->second["fx_state_sha256"].asString() != want["fx_state_sha256"].asString())
                reason = "receipt only on a different kit/FX state (" + other->second["fx_state_sha256"].asString().substr(0, 12) + ")";
            else reason = "receipt only on a different REAPER version (" + other->second["reaper_version"].asString() + ")";
        } else {
            bool pass = false, contrary = false;
            int counted = 0;
            std::string scriptProblem;
            for (const auto& r : it->second) {
                // Only receipts of this build's probe script count (lead, 2026-12-16).
                if (r.scriptSha != kProbeLuaSha) {
                    if (scriptProblem.empty())
                        scriptProblem = r.scriptSha.empty() ? "receipt does not pin the probe script (probe_script_sha256 null)"
                                                            : "receipt pins another probe script (" + r.scriptSha.substr(0, 12) + ")";
                    continue;
                }
                ++counted;
                if (r.verdict == "pass" && r.measuredFrom == "wav") pass = true;
                else contrary = true;
            }
            if (counted == 0) status = "refused", reason = scriptProblem;
            else if (!pass) status = "refused", reason = "no passing receipt (" + it->second.front().verdict + ")";
            else if (contrary) status = "refused", reason = "receipts disagree for this cell";
        }
        (status == "proven" ? proven : refused)++;
        JsonObject row;
        row["track"] = n.track;
        row["tick"] = n.tick;
        row["key"] = n.key;
        row["velocity"] = n.velocity;
        row["parent_min"] = n.parentMin ? Json(*n.parentMin) : Json();
        row["cell_id"] = n.cell.id;
        row["status"] = status;
        if (!reason.empty()) row["reason"] = reason;
        rows.push_back(Json(row));
        if (listed.insert(n.cell.id).second) cellList.push_back(n.cell.json);
    }
    JsonObject out;
    out["outcome"] = refused == 0 ? "ok" : "refused";
    out["new_low_notes"] = static_cast<std::int64_t>(rows.size());
    out["proven"] = proven;
    out["refused"] = refused;
    out["cells"] = static_cast<std::int64_t>(cellList.size());
    out["invalid_receipts"] = invalid;
    out["notes"] = Json(rows);
    if (const std::string c = inv.params["cells"].asString(); !c.empty()) {
        JsonObject list;
        list["schema"] = au::kCellsSchema;
        list["cells"] = Json(cellList);
        auto w = inv.writeOutput(c, Json(list).dump(2) + "\n", "json");
        if (!w) return R(w.error());
        out["written"] = w.value();
    }
    return Json(out);
}

// ---------------- probe-cells ----------------
// Probe cells of existing notes at any velocity 1..127 (Music's low-velocity pilot): one cell per target velocity and
// one for the control velocity, each keeping the note's gate and controller context on the frozen setup.
R cmdProbeCells(Invocation& inv) {
    const std::string probesPath = argOf(inv, 0);
    if (probesPath.empty() || inv.params["cells"].asString().empty())
        return R::fail("studio.usage.audibility", "usage: studio audibility probe-cells PROBES.json --cells OUT");
    auto pj = jsonOf(probesPath, "the probe list");
    if (!pj) return R(pj.error());
    const Json& probes = pj.value();
    if (probes["schema"].asString() != "mg.audibility.probes/1" || !probes["probes"].isArray() || probes["probes"].size() == 0)
        return R::fail("studio.validation.audibility", "the probe list must be {\"schema\": \"mg.audibility.probes/1\", \"probes\": [...]}");
    const fs::path base = fs::absolute(pathFromUtf8(probesPath)).parent_path();
    auto rel = [&](const std::string& f) { const fs::path p = pathFromUtf8(f); return pathToUtf8(p.is_absolute() ? p : base / p); };
    JsonArray rows, cellList;
    std::set<std::string> listed;
    for (const auto& p : probes["probes"].asArray()) {
        const std::string where = "probe " + p["title"].asString() + " " + p["track"].asString() + " key " + std::to_string(p["key"].asInt()) +
                                  (p["tick"].isInt() ? " tick " + std::to_string(p["tick"].asInt()) : std::string(" (key cell)"));
        // Owner decision 140: without "tick" the probe is a key cell (the first note on that track and written key).
        if (!p["track"].isString() || !p["key"].isInt() || (!p["tick"].isNull() && !p["tick"].isInt()) || !p["velocities"].isArray() ||
            !p["midi"].isString() || !p["setup"].isString())
            return R::fail("studio.validation.audibility", where + ": needs title, midi, setup, track, key and velocities (tick optional)");
        inv.alsoReads.insert(inv.alsoReads.end(), {rel(p["midi"].asString()), rel(p["setup"].asString())});  // MG-4917
        auto midiBytes = bytesOf(rel(p["midi"].asString()), "the probe MIDI");
        if (!midiBytes) return R(midiBytes.error());
        auto setup = jsonOf(rel(p["setup"].asString()), "the setup");
        if (!setup) return R(setup.error());
        if (setup.value()["title"].asString() != p["title"].asString())
            return R::fail("studio.validation.audibility", where + ": the setup is for title " + setup.value()["title"].asString());
        std::vector<int> vels;
        std::vector<std::string> roles;
        for (const auto& v : p["velocities"].asArray()) vels.push_back(static_cast<int>(v.asInt(0))), roles.push_back("target");
        if (p["control"].isInt()) vels.push_back(static_cast<int>(p["control"].asInt())), roles.push_back("control");
        std::optional<std::int64_t> length;
        if (p["length"].isInt()) length = p["length"].asInt();
        std::optional<std::int64_t> tick;
        if (p["tick"].isInt()) tick = p["tick"].asInt();
        std::optional<std::int64_t> gateTicks;  // owner decision 141: probe at this gate instead of the note's length
        if (!p["gate_ticks"].isNull()) {
            if (!p["gate_ticks"].isInt()) return R::fail("studio.validation.audibility", where + ": gate_ticks must be an integer");
            gateTicks = p["gate_ticks"].asInt();
        }
        auto cells = au::probeCells(midiBytes.value(), setup.value(), p["track"].asString(), static_cast<int>(p["key"].asInt()), tick,
                                    length, vels, gateTicks);
        if (!cells) return R::fail("studio.validation.audibility", where + ": " + cells.error().message);
        for (std::size_t i = 0; i < cells.value().size(); ++i) {
            const auto& c = cells.value()[i];
            JsonObject row;
            row["title"] = p["title"];
            row["track"] = c.track;
            row["key"] = c.key;
            row["trigger"] = c.trigger;
            row["tick"] = p["tick"].isInt() ? p["tick"] : Json();
            row["velocity"] = c.velocity;
            row["role"] = roles[i];
            row["gate_s"] = c.gateS;
            row["gate_ticks"] = c.json["gate_ticks"];
            row["cell_id"] = c.id;
            rows.push_back(Json(row));
            if (listed.insert(c.id).second) cellList.push_back(c.json);
        }
    }
    JsonObject list;
    list["schema"] = au::kCellsSchema;
    list["cells"] = Json(cellList);
    auto w = inv.writeOutput(inv.params["cells"].asString(), Json(list).dump(2) + "\n", "json");
    if (!w) return R(w.error());
    JsonObject out;
    out["outcome"] = "listed";
    out["cells"] = static_cast<std::int64_t>(cellList.size());
    out["probes"] = Json(rows);
    out["written"] = w.value();
    return Json(out);
}

CatalogInfo probeCellsCatalog() {
    CatalogInfo c;
    c.params = schemaOf(R"json({"type": "object", "additionalProperties": false, "properties": {
        "args": {"type": "array", "minItems": 1, "maxItems": 1, "items": {"type": "string", "minLength": 1, "maxLength": 4096}, "description": "the probe list (mg.audibility.probes/1)"},
        "cells": {"type": "string", "minLength": 1, "maxLength": 4096, "description": "required: where the cell list is written"},
        "overwrite": {"type": "boolean", "description": "replace an existing --cells file"}}})json");
    c.output = schemaOf(R"json({"type": "object", "required": ["outcome", "cells", "probes"], "properties": {
        "outcome": {"type": "string", "enum": ["listed"]}, "cells": {"type": "integer", "minimum": 1}, "probes": {"type": "array", "items": {"type": "object"}}, "written": {"type": "object"}}})json");
    c.outcomes = {"listed"};
    c.sideEffect = "read";
    c.baseRevision = "none";
    c.examples = {{{"studio", "audibility", "probe-cells", "{outdir}/probes.json", "--json"}, 2, "without --cells is studio.usage.audibility"}};
    return c;
}

CatalogInfo planCatalog() {
    CatalogInfo c;
    c.params = schemaOf(R"json({"type": "object", "additionalProperties": false, "properties": {
        "args": {"type": "array", "minItems": 1, "maxItems": 1, "items": {"type": "string", "minLength": 1, "maxLength": 4096}, "description": "the cell list (mg.audibility.cells/1)"},
        "template": {"type": "string", "minLength": 1, "maxLength": 4096, "description": "required: the pinned REAPER template project (.RPP)"},
        "kit": {"type": "string", "minLength": 1, "maxLength": 4096, "description": "required: the kit folder (fx-funk2.tsv, kset.tsv, levels.tsv)"},
        "mix": {"type": "string", "minLength": 1, "maxLength": 4096, "description": "required: one folder per title with gain.tsv, lowcut.tsv, fxset.tsv, delay.txt"},
        "permit": {"type": "string", "minLength": 1, "maxLength": 4096, "description": "required: the operator permit; its sha256 must be in MG_AUDIBILITY_PERMIT"},
        "root": {"type": "string", "minLength": 1, "maxLength": 4096, "description": "required: the working root (MG_ROOT), never inside build/funk-coordination"}}})json");
    c.output = schemaOf(R"json({"type": "object", "required": ["outcome", "cells", "template_sha256", "fx_state_sha256", "permit_sha256"], "properties": {
        "outcome": {"type": "string", "enum": ["planned"]}, "cells": {"type": "integer", "minimum": 1},
        "template_sha256": {"type": "string"}, "fx_state_sha256": {"type": "string"}, "permit_sha256": {"type": "string"}, "dry_run": {"type": "boolean"}}})json");
    c.outcomes = {"planned"};
    c.sideEffect = "read";
    c.baseRevision = "none";
    c.examples = {{{"studio", "audibility", "plan", "{outdir}/cells.json", "--json"}, 2, "without --template and --permit is studio.usage.audibility"}};
    return c;
}

CatalogInfo receiptCatalog() {
    CatalogInfo c;
    c.params = schemaOf(R"json({"type": "object", "additionalProperties": false, "properties": {
        "root": {"type": "string", "minLength": 1, "maxLength": 4096, "description": "required: the working root holding jobs/<cell>/cell.json and measurement.json"},
        "receipts": {"type": "string", "minLength": 1, "maxLength": 4096, "description": "receipt folder (default <root>/receipts)"},
        "rule": {"type": "string", "minLength": 1, "maxLength": 4096, "description": "a mg.audibility.rule/2 file replacing the default pass rule (owner decision 110)"},
        "script": {"type": "string", "minLength": 1, "maxLength": 4096, "description": "the probe Lua that rendered, for measurements naming no render.script_path; the tool hashes it into pins.probe_script_sha256 and a script other than this build's audibility_probe.lua makes the cell unavailable"},
        "legacy": {"type": "string", "minLength": 1, "maxLength": 4096, "description": "MG-3608 amendment 002: read an mg.calibration-evidence events.tsv export instead of jobs/ and judge each row as recorded evidence (never accepted by check); the export is only read"},
        "rendered": {"type": "number", "minimum": 0, "maximum": 3600, "description": "with --legacy: seconds the calibration rendered after each attack (the export does not record it)"},
        "rows": {"type": "string", "minLength": 1, "maxLength": 4096, "description": "with --legacy: keep only these rows, title:written[:velocity] separated by commas"}}})json");
    c.output = schemaOf(R"json({"type": "object", "required": ["outcome", "pass", "fail", "unavailable", "created", "rule", "receipts"], "properties": {
        "outcome": {"type": "string", "enum": ["receipted"]}, "pass": {"type": "integer", "minimum": 0}, "fail": {"type": "integer", "minimum": 0},
        "unavailable": {"type": "integer", "minimum": 0}, "created": {"type": "integer", "minimum": 0}, "rule": {"type": "object"}, "receipts": {"type": "array", "items": {"type": "object"}}}})json");
    c.outcomes = {"receipted"};
    c.sideEffect = "read";
    c.baseRevision = "none";
    c.examples = {{{"studio", "audibility", "receipt", "--json"}, 2, "without --root is studio.usage.audibility"}};
    return c;
}

CatalogInfo checkCatalog() {
    CatalogInfo c;
    c.params = schemaOf(R"json({"type": "object", "additionalProperties": false, "properties": {
        "args": {"type": "array", "minItems": 0, "maxItems": 1, "items": {"type": "string", "minLength": 1, "maxLength": 4096}, "description": "the candidate MIDI file (not with --keys)"},
        "parent": {"type": "string", "minLength": 1, "maxLength": 4096, "description": "required: the parent MIDI whose per-key minimum velocities are the old floor"},
        "keys": {"type": "string", "minLength": 1, "maxLength": 4096, "description": "mg.audibility.keys/1 key cells (title, track, key, velocity and their context: mix_sha256, shift, cc7, cc11, keyswitch, optional gate_ticks within +-1 tick): is there a passing receipt for exactly each key cell in that context (owner decisions 140 and 141)"},
        "setup": {"type": "string", "minLength": 1, "maxLength": 4096, "description": "required: mg.audibility.setup/1 (template, title, mix_sha256, lanes)"},
        "receipts": {"type": "string", "minLength": 1, "maxLength": 4096, "description": "required: the receipt folder"},
        "cells": {"type": "string", "minLength": 1, "maxLength": 4096, "description": "write the cell list of every new low velocity here"},
        "overwrite": {"type": "boolean", "description": "replace an existing --cells file"}}})json");
    c.output = schemaOf(R"json({"type": "object", "required": ["outcome", "new_low_notes", "proven", "refused", "cells", "invalid_receipts", "notes"], "properties": {
        "outcome": {"type": "string", "enum": ["ok", "refused"]}, "new_low_notes": {"type": "integer", "minimum": 0}, "proven": {"type": "integer", "minimum": 0},
        "refused": {"type": "integer", "minimum": 0}, "cells": {"type": "integer", "minimum": 0}, "invalid_receipts": {"type": "integer", "minimum": 0},
        "notes": {"type": "array", "items": {"type": "object"}}, "keys": {"type": "array", "items": {"type": "object"}}, "written": {"type": "object"}}})json");
    c.outcomes = {"ok", "refused"};
    c.sideEffect = "read";
    c.baseRevision = "none";
    c.examples = {{{"studio", "audibility", "check", "{song}", "--json"}, 2, "without --parent, --setup and --receipts is studio.usage.audibility"}};
    return c;
}

}  // namespace

void addAudibilityCommands(Registry& r) {
    CommandRow plan{"audibility plan", "check the operator permit and pinned setup, then write the REAPER probe jobs of a cell list (MG-3608)",
                    nullptr, false, {0, 1, 2, 3, 4, 5, 7}, cmdPlan};
    plan.catalog = planCatalog();
    plan.songOptional = true;
    r.add(std::move(plan));
    CommandRow probe{"audibility probe-cells", "list probe cells of existing notes at any velocity 1..127, with a control velocity (MG-3608)",
                     nullptr, false, {0, 1, 2, 3, 4, 5, 7}, cmdProbeCells};
    probe.catalog = probeCellsCatalog();
    probe.songOptional = true;
    r.add(std::move(probe));
    CommandRow receipt{"audibility receipt", "turn each rendered probe measurement into one immutable receipt: pass, fail or unavailable (MG-3608)",
                       nullptr, false, {0, 1, 2, 3, 4, 5, 7}, cmdReceipt};
    receipt.catalog = receiptCatalog();
    receipt.songOptional = true;
    r.add(std::move(receipt));
    CommandRow check{"audibility check", "refuse a candidate whose new low velocities lack a passing receipt on the same template (MG-3608)",
                     nullptr, false, {0, 1, 2, 3, 4, 5, 7}, cmdCheck};
    check.catalog = checkCatalog();
    check.songOptional = true;
    r.add(std::move(check));
}

}  // namespace mg::studio
