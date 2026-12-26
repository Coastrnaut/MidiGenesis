// MG-4024 mgl.validate.place_same_in_cli_and_mcp: the place of a warning is the same from `midigenesis mgl validate` (plain, with
// --lint and with --brief, as JSON and as text) and from the MCP tools mgl.validate, mgl.lint and mgl.format. The registry checks
// each answer against the tool's published schema, which is closed, so an object that the schema does not name is an error here.
//   mg4024_place_same_check CLI WORK_DIR
// Offline: the local command line and in-process tools only.
#include "mg_test_main.h"

#include <chrono>
#include <cstdio>
#include <filesystem>
#include <fstream>
#include <string>
#include <vector>

#include "midigenesis/core/json.h"
#include "midigenesis/core/platform.h"
#include "midigenesis/mcp/schema_validator.h"
#include "midigenesis/mcp/tool_registry.h"

using mg::Json;
namespace fs = std::filesystem;

namespace {

int failures = 0;
void check(bool ok, const std::string& what) {
    if (ok) return;
    ++failures;
    std::printf("FAIL %s\n", what.c_str());
}

Json call(const mg::mcp::ToolRegistry& registry, const char* tool, const std::string& source) {
    mg::mcp::ToolContext ctx;
    ctx.deadline = std::chrono::steady_clock::now() + mg::mcp::kDefaultToolBudget;
    Json a = Json::object();
    a["source"] = Json(source);
    auto o = registry.call(tool, a, ctx);
    check(o && !o->isError, std::string(tool) + " answers in its published form" + (o ? ": " + o->text.substr(0, 300) : std::string()));
    return o && !o->isError ? o->structured : Json::object();
}

struct Run {
    int exit = 0;
    std::string out, err;
    Json json;
};

Run cli(const std::string& exe, std::vector<std::string> args) {
    std::fflush(nullptr);
    const auto r = mg::platform::runCommand(exe, args, mg::platform::CommandOptions{});
    Run run;
    run.exit = r.exitCode;
    run.out = r.out;
    run.err = r.err;
    if (auto j = Json::parse(r.out); j.ok()) run.json = j.value();
    return run;
}

// Every warning of a list carries the object; returns how many warnings there are.
int placed(const Json& list, const std::string& who) {
    int warnings = 0;
    for (const auto& e : list.asArray()) {
        if (e["severity"].asString() != "warning") continue;
        ++warnings;
        const Json& p = e["place"];
        check(p.isObject(), who + ": a warning without a place: " + e.dump());
        if (!p.isObject()) continue;
        check(p.contains("scope") && p.contains("song_bar") != p.contains("bar_reason"), who + ": a bar or a reason: " + p.dump());
        check(p.contains("song_bar") == p.contains("tick") && p.contains("song_bar") == p.contains("places"), who + ": bar, tick and places together: " + p.dump());
        check(!p.contains("bar"), who + ": no field is called just bar");
        // The fields of before are still there.
        for (const char* field : {"severity", "message"}) check(e.contains(field), who + ": the field " + field);
    }
    return warnings;
}

int linesWith(const std::string& text, const std::string& part) {
    int n = 0;
    for (std::size_t at = 0; at < text.size();) {
        const std::size_t end = std::min(text.find('\n', at), text.size());
        if (text.substr(at, end - at).find(part) != std::string::npos) ++n;
        at = end + 1;
    }
    return n;
}

}  // namespace

MG_TEST_MAIN_ARGS(mg4024_place_same_check, int argc, char** argv) {
    if (argc < 3) return 2;
    const std::string exe = argv[1];
    const fs::path work = argv[2];
    std::error_code ec;
    fs::remove_all(work, ec);
    fs::create_directories(work);
    const std::string song = "MGL 1\nTEMPO 120\nMETER 4/4\nKEY C_MAJOR\nSECTION A 4 BARS { HARMONY h }\nSECTION B 4 BARS { HARMONY h }\nHARMONY h { C | Am | F | G }\n";
    const std::string plan = song + "// a comment\nTHEME T { MOTIF C5 E5 G5 A5 C5 E5; RHYTHM 1/1 1/1 1/2 3/4 1/4 1/2 }\nTRACK LEAD { ROLE LEAD; THEME T; SECTIONS B }\n"
                                    "TRACK LOW { ROLE BASS; ENGINE bass_octave; REGISTER C2..C4; SECTIONS B; PARAM density_mode = 1 }\n";
    const std::string asJson = R"({"mgl_version":1,"sections":[{"name":"A","bars":4},{"name":"B","bars":4}],"tracks":[{"name":"LOW","role":"bass","engine":"bass_octave","sections":["B"],"params":{"density_mode":1}}]})";
    std::string many = song;
    for (int i = 0; i < 110; ++i) many += "TRACK P" + std::to_string(i) + " { ENGINE pad_voice_led; ROLE PAD; PARAM density_mode = 1 }\n";
    const std::string unread = song + "TRACK LEAD { ROLE }\n";
    std::ofstream(work / "brief.json", std::ios::binary) << R"({"schema":"mg.composer.brief/1","prompt":"a song","duration_seconds":180})";
    const std::string brief = (work / "brief.json").string();

    const auto registry = mg::mcp::builtinRegistry();
    const std::vector<std::pair<std::string, std::string>> plans = {{"plan.mgl", plan}, {"plan.json", asJson}, {"many.mgl", many}, {"unread.mgl", unread}};
    for (const auto& [name, source] : plans) {
        const std::string file = (work / name).string();
        std::ofstream(file, std::ios::binary) << source;

        const Json validate = call(registry, "mgl.validate", source);
        const Run plain = cli(exe, {"mgl", "validate", file, "--json"});
        check(plain.json["diagnostics"].dump() == validate["diagnostics"].dump(), name + ": mgl validate --json and mgl.validate give the same list");
        for (const auto& d : validate["diagnostics"].asArray()) check(d["place"].isObject(), name + ": each entry of mgl.validate has the object: " + d.dump());
        const int warnings = placed(validate["diagnostics"], name + " mgl.validate");

        const Json lint = call(registry, "mgl.lint", source);
        for (const auto& f : lint["findings"].asArray()) check(f["place"].isObject(), name + ": each finding of mgl.lint has the object: " + f.dump());
        placed(lint["findings"], name + " mgl.lint");
        const Json format = call(registry, "mgl.format", source);
        for (const auto& d : format["diagnostics"].asArray()) check(d["place"].isObject(), name + ": each entry of mgl.format has the object: " + d.dump());
        if (name == "plan.mgl") check(!format["diagnostics"].asArray().empty(), "mgl.format has a message about the comment");
        if (name == "unread.mgl") {
            check(validate["diagnostics"].asArray().front()["place"]["bar_reason"].asString() == "plan_has_errors", "a plan that cannot be read");
            continue;
        }

        const Run linted = cli(exe, {"mgl", "validate", file, "--lint", "--json"});
        placed(linted.json["validation"], name + " --lint --json validation");
        const auto& mine = linted.json["findings"].asArray();
        const auto& theirs = lint["findings"].asArray();
        check(!mine.empty() && mine.size() <= theirs.size(), name + ": the findings of --lint are in mgl.lint");
        for (std::size_t i = 0; i < mine.size() && i < theirs.size(); ++i) check(mine[i].dump() == theirs[i].dump(), name + ": finding " + std::to_string(i) + " is the same");

        // With a brief: one more warning, about the whole song, in every form.
        const Run withBrief = cli(exe, {"mgl", "validate", file, "--brief", brief, "--json"});
        const Run briefLint = cli(exe, {"mgl", "validate", file, "--brief", brief, "--lint", "--json"});
        placed(withBrief.json["diagnostics"], name + " --brief --json");
        placed(briefLint.json["validation"], name + " --brief --lint --json");
        if (name != "many.mgl") {
            for (const Json* list : {&withBrief.json["diagnostics"], &briefLint.json["validation"]}) {
                bool found = false;
                for (const auto& d : list->asArray())
                    if (d["code"].asString() == "mgl.sem.brief_duration_mismatch") found = d["place"]["bar_reason"].asString() == "whole_song";
                check(found, name + ": the length against the brief is about the whole song");
            }
        }

        // The printed line: file and line first, the place in brackets last.
        const Run text = cli(exe, {"mgl", "validate", file});
        check(text.exit == plain.exit, name + ": the exit code is the same in both forms");
        check(linesWith(text.err, ": warning ") == warnings, name + ": as many printed warnings as in the answer");
        if (name == "plan.mgl") {
            check(text.exit == 0, "warnings do not change the exit code");
            check(linesWith(text.err, "or remove the parameter) (bar 5, tick 7680)") == 1, "the printed place:\n" + text.err);
            const Run lintText = cli(exe, {"mgl", "validate", file, "--lint"});
            check(linesWith(lintText.out, "(song bar 7, tick 12480; the message means bar 3 of theme T)") == 1, "the printed place of a finding:\n" + lintText.out);
        }
        if (name == "plan.json") check(linesWith(text.err, "(bar 5, tick 7680; no MGL line: the plan is JSON)") == 1, "the printed place of a JSON plan:\n" + text.err);
        if (name == "many.mgl") {
            check(linesWith(text.err, "(no bar and no line: the list was cut)") == 1, "the closing line of a cut list");
            check(withBrief.json["diagnostics"].asArray().back()["place"]["line_reason"].asString() == "list_cut", "the closing line with a brief");
        }
    }
    if (failures) {
        std::printf("mg4024_place_same_check: %d failure(s)\n", failures);
        return 1;
    }
    std::printf("mg4024_place_same_check: OK\n");
    return 0;
}
