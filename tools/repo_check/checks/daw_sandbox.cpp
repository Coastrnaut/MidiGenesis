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
#include <iostream>
#include <map>
#include <set>

#include "midigenesis/core/project.h"
#include "repo_check.h"

namespace mg::repo_check {
namespace {

constexpr int kNotRun = 77;

}  // namespace
// daw_reports.cpp (MG-1156): the report must hold the fixture's tracks, notes and tempo map (from the file, never the report).
std::vector<std::string> reaperLoadGuard(const std::string& midBytes, const fs::path& reportPath);
std::string reaperPlantedSmf();
std::string reaperPlantedReport();
namespace {

bool isHex64(const std::string& s) {
    return s.size() == 64 && s.find_first_not_of("0123456789abcdef") == std::string::npos;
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
    need(j["schema"].asString() == "mg.daw.sandbox-receipt/1", "schema");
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
            inputShas[sha] = name;
            const auto text = readText(*run / pathFromUtf8(name));
            if (!text || sha256Hex(*text) != sha) findings.push_back("hash mismatch " + name);
        }
    int hosts = 0, writers = 0;
    std::set<std::string> reported;
    if (need(j["outputs"].isArray(), "outputs"))
        for (const auto& out : j["outputs"].asArray()) {
            const std::string name = out["name"].asString(), sha = out["sha256"].asString(), role = out["role"].asString();
            if (!need(!name.empty() && isHex64(sha) && (role == "host" || role == "writer"), "outputs[].name/sha256/role")) continue;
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
            ++hosts;
            // The content guard: an empty or partial import never counts (lead, 2026-12-16).
            const std::string inName = inputShas[rep.value()["input_sha256"].asString()];
            reported.insert(inName);
            if (const auto mid = readText(*run / pathFromUtf8(inName)))
                for (const auto& g : reaperLoadGuard(*mid, *run / pathFromUtf8(name))) findings.push_back("report " + name + ": " + g);
        }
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

void sandboxSelfTest(Cases& c, const Context& base) {
    const std::string mid = reaperPlantedSmf(), other = "other";
    const std::string sha = sha256Hex(mid), hex(64, 'a');
    auto plant = [&](const TempTree& t, const std::string& run, const std::string& report, const std::string& role,
                     const std::string& extraHost = "", bool dropSchema = false, const std::string& status = "ok",
                     const std::string& started = "true") {
        t.write(run + "/inputs/f01.mid", mid);
        t.write(run + "/out/reports/f01.json", report);
        t.write(run + "/out/reaper-run.log", "log\n");
        const std::string body = std::string("{") + (dropSchema ? "" : R"("schema": "mg.daw.sandbox-receipt/1", )") +
                                 R"("host": {"version": "7.22/win64")" + extraHost + R"(, "exe_sha256": ")" + hex + R"("}, "script_sha256": ")" + hex +
                                 R"(", "inputs": [{"name": "inputs/f01.mid", "sha256": ")" + sha + R"("}], "outputs": [{"name": "out/reports/f01.json", "sha256": ")" +
                                 sha256Hex(report) + R"(", "role": ")" + role + R"("}, {"name": "out/reaper-run.log", "sha256": ")" + sha256Hex(std::string("log\n")) +
                                 R"(", "role": "writer"}], "lua_started": )" + started + R"(, "time_est": "2026-12-16 21:00:00 EST", "status": ")" + status + R"("})";
        t.write(run + "/receipt.json", body);
    };
    const std::string body = reaperPlantedReport();  // agrees with reaperPlantedSmf(): 2 MIDI tracks, 3 notes, 100 BPM
    const std::string hostReport = R"({"reaper_version": "7.22/win64", "input_sha256": ")" + sha + R"(", )" + body.substr(1);
    const std::string emptyReport = R"({"reaper_version": "7.22/win64", "input_sha256": ")" + sha +
                                    R"(", "track_count": 0, "tracks": [], "tempo_timesig_markers": []})";
    auto run = [&](const fs::path& p) {
        Context ctx = base;
        ctx.args = {utf8(p)};
        return runCaptured(sandboxMain, ctx);
    };
    {
        TempTree t("daw_sandbox_ok");
        plant(t, "root/20261216-200000-aaaaaaaa", R"({"reaper_version": "7.22/win64"})", "writer");  // older run: ignored
        plant(t, "root/20261216-210000-bbbbbbbb", hostReport, "host");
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
        plant(t, "run", hostReport, "host", "", true);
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
        TempTree t("daw_sandbox_timeout");
        plant(t, "run", hostReport, "host", "", false, "timeout");
        const auto o = run(t.root() / "run");
        c.expect("timeout-fails", o.exit == kExitDefects && o.contains("FINDING run not ok (status timeout)") &&
                                      !o.contains("never started"), "a timed-out run never passes");
    }
    {
        TempTree t("daw_sandbox_not_started");
        plant(t, "run", hostReport, "host", "", false, "timeout", "false");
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
