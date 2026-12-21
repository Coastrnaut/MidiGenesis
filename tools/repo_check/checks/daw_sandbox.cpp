// daw-sandbox-receipt (MG-1156, CTest daw.sandbox_receipt / daw.sandbox_receipt_planted; programme item F27).
//
//   mg_repo_check daw-sandbox-receipt SANDBOX_ROOT|RUN_DIR
//
// Validates the receipt.json of the newest run folder below SANDBOX_ROOT (or of RUN_DIR) written by
// cmake/owner/reaper_sandbox.cmake (contract: specs/1156-mg-1156-daw-sandbox-and-writer-receipt/contracts/sandbox-receipt.md).
// Findings: "receipt incomplete <field>", "hash mismatch <name>", "writer output under host role <name>" (a host output must
// be a JSON report holding reaper_version equal to the receipt's host version and an input_sha256 equal to one input's).
// Every writer output is printed as export_not_host: it is never a host result. This check never starts REAPER.
// Exit 0 valid; 1 findings; 2 usage; 77 NOT RUN (MG-1142) when the root is missing or holds no receipt.
#include <algorithm>
#include <functional>
#include <iostream>
#include <map>
#include <set>
#include <tuple>
#include <vector>

#include "midigenesis/core/project.h"
#include "repo_check.h"

namespace mg::repo_check {
namespace {

constexpr int kNotRun = 77;

}  // namespace
// daw_reports.cpp (MG-1156): the report must hold the fixture's tracks, notes and tempo map (from the file, never the report).
std::vector<std::string> reaperLoadGuard(const std::string& midBytes, const fs::path& reportPath);
std::string reaperPlantedSmf();
std::vector<std::string> reaperExactGuard(const std::string& midBytes, const fs::path& reportPath);
std::string reaperPlantedReport(int secondNoteEnd);
namespace {

bool isHex64(const std::string& s) {
    return s.size() == 64 && s.find_first_not_of("0123456789abcdef") == std::string::npos;
}

bool insideRun(const std::string& name) {
    const fs::path p = pathFromUtf8(name);
    return !name.empty() && !p.is_absolute() && !p.has_root_path() &&
           std::none_of(p.begin(), p.end(), [](const fs::path& part) { return part == ".."; });
}

// Receipt schema 2: what must be the same after the run as before it, and which REAPER ran.
void checkSurroundings(const Json& j, const std::string& runName, std::vector<std::string>& findings) {
    const auto need = [&](bool ok, const char* field) {
        if (!ok) findings.push_back(std::string("receipt incomplete ") + field);
        return ok;
    };
    const Json &config = j["config"], &profile = j["user_profile"], &instance = j["instance"];
    if (need(config["template"].isArray() && config["template"].size() > 0, "config.template"))
        for (const auto& f : config["template"].asArray()) {
            const std::string name = f["name"].asString();
            if (need(isHex64(f["sha256"].asString()) && f["sha256_after"].isString(), "config.template[].sha256/sha256_after") &&
                f["sha256"].asString() != f["sha256_after"].asString())
                findings.push_back("the settings template changed during the run: " + name);
        }
    if (need(config["template_added"].isArray(), "config.template_added"))
        for (const auto& f : config["template_added"].asArray())
            findings.push_back("the settings template changed during the run: " + f.asString() + " (new)");
    if (need(profile["checked"].isBool() && profile["changed"].isArray(), "user_profile")) {
        need(profile["checked"].asBool(), "user_profile (it was not looked at)");
        for (const auto& f : profile["changed"].asArray())
            findings.push_back("the user's REAPER profile was touched during the run (or another REAPER ran): " + f.asString());
    }
    if (need(instance["run"].isString() && instance["settings"].isString(), "instance")) {
        if (instance["run"].asString() != runName)
            findings.push_back("another REAPER instance: the receipt is of run " + instance["run"].asString());
        if (instance["settings"].asString() != "sandbox")
            findings.push_back("another REAPER instance: its settings were " + instance["settings"].asString() + ", not the run's own");
    }
}

std::optional<fs::path> newestRun(const fs::path& root) {
    std::error_code ec;
    if (fs::exists(root / "receipt.json", ec)) return root;
    std::optional<fs::path> best;
    for (const auto& d : fs::directory_iterator(root, ec)) {
        if (!d.is_directory() || !fs::exists(d.path() / "receipt.json", ec)) continue;
        if (!best || d.path().filename() > best->filename()) best = d.path();  // names start with the run time
    }
    return best;
}

int sandboxMain(const Context& ctx) {
    if (ctx.args.size() != 1) {
        std::cout << "usage: mg_repo_check daw-sandbox-receipt SANDBOX_ROOT|RUN_DIR\n";
        return kExitError;
    }
    const fs::path root = pathFromUtf8(ctx.args[0]);
    std::error_code ec;
    const auto run = fs::is_directory(root, ec) ? newestRun(root) : std::nullopt;
    if (!run) {
        std::cout << "daw_sandbox_receipt: NOT RUN (no sandbox receipt: " << utf8(root.filename()) << "; private, not in git)\n";
        return kNotRun;
    }
    std::string err;
    const auto r = readJson(*run / "receipt.json", &err);
    if (!r || !r->isObject()) {
        std::cout << "daw_sandbox_receipt: receipt.json unreadable\n";
        return kExitError;
    }
    std::vector<std::string> findings;
    const Json& j = *r;
    auto need = [&](bool ok, const std::string& field) {
        if (!ok) findings.push_back("receipt incomplete " + field);
        return ok;
    };
    need(j["schema"].asString() == "mg.daw.sandbox-receipt/2", "schema");
    const std::string version = j["host"]["version"].asString();
    need(!version.empty(), "host.version");
    need(isHex64(j["host"]["exe_sha256"].asString()), "host.exe_sha256");
    need(isHex64(j["script_sha256"].asString()), "script_sha256");
    need(!j["time_est"].asString().empty(), "time_est");
    const std::string status = j["status"].asString();
    need(status == "ok" || status == "timeout" || status == "error", "status");
    std::map<std::string, std::string> inputShas;  // sha256 -> input name
    if (need(j["inputs"].isArray() && j["inputs"].size() > 0, "inputs"))
        for (const auto& in : j["inputs"].asArray()) {
            const std::string name = in["name"].asString(), sha = in["sha256"].asString();
            if (!need(!name.empty() && isHex64(sha), "inputs[].name/sha256")) continue;
            if (!insideRun(name)) {
                findings.push_back("path outside the run folder " + name);
                continue;
            }
            inputShas[sha] = name;
            const auto text = readText(*run / pathFromUtf8(name));
            if (!text || sha256Hex(*text) != sha) findings.push_back("hash mismatch " + name);
        }
    int hosts = 0, writers = 0;
    std::set<std::string> reported;
    if (need(j["outputs"].isArray(), "outputs"))
        for (const auto& out : j["outputs"].asArray()) {
            const std::string name = out["name"].asString(), sha = out["sha256"].asString(), role = out["role"].asString();
            if (!need(!name.empty() && isHex64(sha) && !role.empty(), "outputs[].name/sha256/role")) continue;
            if (role != "host" && role != "writer") {
                findings.push_back("unknown origin " + role + " " + name);
                continue;
            }
            if (!insideRun(name)) {
                findings.push_back("path outside the run folder " + name);
                continue;
            }
            const auto text = readText(*run / pathFromUtf8(name));
            if (!text || sha256Hex(*text) != sha) {
                findings.push_back("hash mismatch " + name);
                continue;
            }
            if (role == "writer") {
                ++writers;
                std::cout << "daw_sandbox_receipt: export_not_host " << name << "\n";
                continue;
            }
            auto rep = Json::parse(*text);
            if (!rep || rep.value()["reaper_version"].asString() != version || !inputShas.count(rep.value()["input_sha256"].asString())) {
                findings.push_back("writer output under host role " + name);
                continue;
            }
            const Json& wrote = rep.value()["instance"];
            if (wrote["run"].asString() != utf8(run->filename()) || wrote["settings"].asString() != "sandbox")
                findings.push_back("another REAPER instance wrote " + name);
            ++hosts;
            // The content guard: an empty or partial import never counts (lead, 2026-12-16).
            const std::string inName = inputShas[rep.value()["input_sha256"].asString()];
            reported.insert(inName);
            if (const auto mid = readText(*run / pathFromUtf8(inName))) {
                for (const auto& g : reaperLoadGuard(*mid, *run / pathFromUtf8(name))) findings.push_back("report " + name + ": " + g);
                for (const auto& g : reaperExactGuard(*mid, *run / pathFromUtf8(name))) findings.push_back("report " + name + ": " + g);
            }
        }
    checkSurroundings(j, utf8(run->filename()), findings);
    // One line for each song: a run where one of many songs did not load is not a run of all of them.
    std::set<std::string> named;
    if (need(j["songs"].isArray(), "songs"))
        for (const auto& song : j["songs"].asArray()) {
            const std::string input = song["input"].asString(), state = song["status"].asString();
            named.insert(input);
            std::cout << "daw_sandbox_receipt: song " << input << " " << state << "\n";
            if (state != "loaded")
                findings.push_back("song status " + (state.empty() ? "missing" : state) + " for " + input);
            else if (!reported.count(input))
                findings.push_back("song status loaded, but no host report for " + input);
        }
    for (const auto& [sha, inName] : inputShas)
        if (!named.count(inName)) findings.push_back("receipt incomplete songs: " + inName);
    if (status == "ok")
        for (const auto& [sha, inName] : inputShas)
            if (!reported.count(inName)) findings.push_back("no host report for " + inName);
    if (status == "ok" && hosts == 0) findings.push_back("receipt incomplete host outputs");
    // A run that timed out (for example REAPER waiting on a dialog) or failed is a valid record but never a pass.
    if (status != "ok") findings.push_back("run not ok (status " + status + ")");
    // Start heartbeat (lead, 2026-12-16): says where a failed run stopped.
    if (j["lua_started"].isBool() && !j["lua_started"].asBool())
        findings.push_back("the import script never started (REAPER stopped before running the Lua)");
    std::cout << "daw_sandbox_receipt: run " << utf8(run->filename()) << ", status " << status << ", host " << version << ", host outputs "
              << hosts << ", writer outputs " << writers << "\n";
    for (const auto& f : findings) std::cout << "FINDING " << f << "\n";
    if (!findings.empty()) return kExitDefects;
    std::cout << "daw_sandbox_receipt: OK\n";
    return kExitOk;
}

std::string replacedOnce(std::string s, const std::string& from, const std::string& to) {
    const auto at = s.find(from);
    return at == std::string::npos ? s : s.replace(at, from.size(), to);
}

void sandboxSelfTest(Cases& c, const Context& base) {
    const std::string mid = reaperPlantedSmf(), other = "other";
    const std::string sha = sha256Hex(mid), hex(64, 'a');
    using Change = std::function<void(Json&)>;
    // A complete run folder; `change` edits its receipt.
    auto plant = [&](const TempTree& t, const std::string& folder, const std::string& report, const std::string& role,
                     const Change& change = {}) {
        t.write(folder + "/inputs/f01.mid", mid);
        t.write(folder + "/out/reports/f01.json", report);
        t.write(folder + "/out/reaper-run.log", "log\n");
        Json j = Json::parse(R"({"schema": "mg.daw.sandbox-receipt/2", "host": {"version": "7.22/win64", "exe_sha256": ")" + hex +
                             R"("}, "script_sha256": ")" + hex + R"(", "inputs": [{"name": "inputs/f01.mid", "sha256": ")" + sha +
                             R"("}], "outputs": [{"name": "out/reports/f01.json", "sha256": ")" + sha256Hex(report) + R"(", "role": ")" + role +
                             R"("}, {"name": "out/reaper-run.log", "sha256": ")" + sha256Hex(std::string("log\n")) +
                             R"(", "role": "writer"}], "config": {"template": [{"name": "reaper.ini", "sha256": ")" + hex +
                             R"(", "sha256_after": ")" + hex +
                             R"("}], "template_added": []}, "user_profile": {"checked": true, "changed": []}, "instance": {"run": ")" +
                             utf8(pathFromUtf8(folder).filename()) +
                             R"(", "settings": "sandbox"}, "songs": [{"input": "inputs/f01.mid", "status": "loaded"}],
                             "lua_started": true, "time_est": "2026-12-16 21:00:00 EST", "status": "ok"})")
                     .value();
        if (change) change(j);
        t.write(folder + "/receipt.json", j.dump());
    };
    const auto hostSays = [&](const std::string& body, const std::string& runName) {
        return R"({"reaper_version": "7.22/win64", "instance": {"run": ")" + runName + R"(", "settings": "sandbox"}, "input_sha256": ")" + sha +
               R"(", )" + body.substr(1);
    };
    const std::string hostReport = hostSays(reaperPlantedReport(720), "run");  // agrees with reaperPlantedSmf(): 2 MIDI tracks, 3 notes, 100 BPM
    const std::string emptyReport = hostSays(R"({"schema_version": 2, "track_count": 0, "tracks": [], "tempo_timesig_markers": []})", "run");
    auto run = [&](const fs::path& p) {
        Context ctx = base;
        ctx.args = {utf8(p)};
        return runCaptured(sandboxMain, ctx);
    };
    {
        TempTree t("daw_sandbox_ok");
        plant(t, "root/20261216-200000-aaaaaaaa", R"({"reaper_version": "7.22/win64"})", "writer");  // older run: ignored
        plant(t, "root/20261216-210000-bbbbbbbb", hostSays(reaperPlantedReport(720), "20261216-210000-bbbbbbbb"), "host");
        const auto o = run(t.root() / "root");
        c.expect("complete", o.exit == 0 && o.contains("daw_sandbox_receipt: OK") && o.contains("run 20261216-210000-bbbbbbbb") &&
                                 o.contains("export_not_host out/reaper-run.log"),
                 "newest complete receipt passes; writer outputs labelled export_not_host");
    }
    {  // MG-1156 (run 4 false pass): status ok, host role, but nothing imported: must FAIL.
        TempTree t("daw_sandbox_empty");
        plant(t, "run", emptyReport, "host");
        const auto o = run(t.root() / "run");
        c.expect("empty-import", o.exit == kExitDefects && o.contains("the report holds no MIDI track (empty import)") &&
                                     o.contains("notes: report 0, fixture 3") && !o.contains("daw_sandbox_receipt: OK"),
                 "a host report with track_count 0 fails");
    }
    {
        TempTree t("daw_sandbox_missing");
        plant(t, "run", hostReport, "host", [](Json& j) { j["schema"] = Json(); });
        c.expect("missing-field", run(t.root() / "run").contains("FINDING receipt incomplete schema"), "missing field");
    }
    {
        TempTree t("daw_sandbox_writer_host");
        plant(t, "run", R"({"note": "written by the exporter"})", "host");
        c.expect("writer-as-host", run(t.root() / "run").contains("FINDING writer output under host role out/reports/f01.json"),
                 "writer output under the host role");
    }
    {
        TempTree t("daw_sandbox_hash");
        plant(t, "run", hostReport, "host");
        t.write("run/inputs/f01.mid", other);
        c.expect("hash-mismatch", run(t.root() / "run").contains("FINDING hash mismatch inputs/f01.mid"), "hash mismatch");
    }
    {
        TempTree t("daw_sandbox_one_tick");
        plant(t, "run", hostSays(reaperPlantedReport(721), "run"), "host");
        const auto o = run(t.root() / "run");
        c.expect("one-tick", o.exit == kExitDefects && o.contains("(tick 720)") && o.contains("host note not in file"),
                 "a note that ends one tick late fails");
        plant(t, "run", hostSays(replacedOnce(reaperPlantedReport(720), "\"schema_version\": 2", "\"schema_version\": 1"), "run"), "host");
        c.expect("no-note-list", run(t.root() / "run").contains("the report lists no single notes"), "a report without single notes is no proof");
    }
    // One change to a complete receipt, and what the check must say about it.
    const std::string other64(64, 'b');
    const std::vector<std::tuple<const char*, Change, const char*>> changes = {
        {"config-changed", [&](Json& j) { j["config"]["template"].mutArray()[0]["sha256_after"] = other64; },
         "FINDING the settings template changed during the run: reaper.ini"},
        {"config-gone", [](Json& j) { j["config"]["template"].mutArray()[0]["sha256_after"] = ""; },
         "FINDING the settings template changed during the run: reaper.ini"},
        {"config-added", [](Json& j) { j["config"]["template_added"].push("new.ini"); },
         "FINDING the settings template changed during the run: new.ini (new)"},
        {"config-not-stated", [](Json& j) { j["config"] = Json(); }, "FINDING receipt incomplete config.template"},
        {"profile-touched", [](Json& j) { j["user_profile"]["changed"].push("reaper.ini"); },
         "FINDING the user's REAPER profile was touched"},
        {"profile-not-looked-at", [](Json& j) { j["user_profile"]["checked"] = false; },
         "FINDING receipt incomplete user_profile (it was not looked at)"},
        {"other-run", [](Json& j) { j["instance"]["run"] = "20261216-190000-cccccccc"; },
         "FINDING another REAPER instance: the receipt is of run"},
        {"other-settings", [](Json& j) { j["instance"]["settings"] = "other"; },
         "FINDING another REAPER instance: its settings were other"},
        {"song-not-loaded", [](Json& j) { j["songs"].mutArray()[0]["status"] = "load_timeout"; },
         "FINDING song status load_timeout for inputs/f01.mid"},
        {"song-not-named", [](Json& j) { j["songs"] = Json::array(); }, "FINDING receipt incomplete songs: inputs/f01.mid"},
        {"unknown-origin", [](Json& j) { j["outputs"].mutArray()[0]["role"] = "daw"; },
         "FINDING unknown origin daw out/reports/f01.json"},
        {"outside-path", [](Json& j) { j["outputs"].mutArray()[0]["name"] = "../other/f01.json"; },
         "FINDING path outside the run folder ../other/f01.json"},
    };
    for (const auto& [name, change, finding] : changes) {
        TempTree t(std::string("daw_sandbox_") + name);
        plant(t, "run", hostReport, "host", change);
        const auto o = run(t.root() / "run");
        c.expect(name, o.exit == kExitDefects && o.contains(finding) && !o.contains("daw_sandbox_receipt: OK"), finding);
    }
    {
        TempTree t("daw_sandbox_other_instance");
        plant(t, "run", hostSays(reaperPlantedReport(720), "another"), "host");
        c.expect("other-instance-report", run(t.root() / "run").contains("FINDING another REAPER instance wrote out/reports/f01.json"),
                 "a report of another run");
    }
    {
        TempTree t("daw_sandbox_timeout");
        plant(t, "run", hostReport, "host", [](Json& j) { j["status"] = "timeout"; });
        const auto o = run(t.root() / "run");
        c.expect("timeout-fails", o.exit == kExitDefects && o.contains("FINDING run not ok (status timeout)") &&
                                      !o.contains("never started"), "a timed-out run never passes");
    }
    {
        TempTree t("daw_sandbox_not_started");
        plant(t, "run", hostReport, "host", [](Json& j) {
            j["status"] = "timeout";
            j["lua_started"] = false;
        });
        const auto o = run(t.root() / "run");
        c.expect("not-started", o.exit == kExitDefects && o.contains("FINDING the import script never started"),
                 "a run whose Lua never started says so");
    }
    {
        TempTree t("daw_sandbox_none");
        const auto o = run(t.root() / "no-sandbox");
        c.expect("no-sandbox", o.exit == kNotRun && o.contains("NOT RUN") && !o.contains("OK"), "no sandbox: NOT RUN, never OK");
        t.write("empty/readme.txt", "x");
        c.expect("no-receipt", run(t.root() / "empty").exit == kNotRun, "root without a receipt: NOT RUN");
    }
}

}  // namespace

MG_REPO_CHECK(daw_sandbox_receipt, "daw-sandbox-receipt",
              "the newest REAPER sandbox receipt names host build, script, input and output hashes and keeps writer apart from host (MG-1156)",
              sandboxMain, sandboxSelfTest);

}  // namespace mg::repo_check
