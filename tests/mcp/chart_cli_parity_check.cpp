// MG-3634 (F25): CLI and MCP parity of the MG Chart commands. tests/mcp/chart_cli_parity.cmake runs the `midigenesis`
// CLI on the funk-002 fixture into WORK; this program runs the same requests through the native MCP registry in
// process and compares the normalized outcomes: equal results for accepted requests, the same refusal code (or the same
// refusal text) for refused ones, size limits on both sides, and refusal of every client path field by the tools.
// It also checks the parity map (include/midigenesis/mcp/cli_parity.h) against the registry, the CLI usage text and the
// review stdio adapter. Offline; no provider, no network.
//   chart_cli_parity_check <repo root> <work dir> <fixture.mgchart>
//   chart_cli_parity_check --print-json FILE   (MG-3694: writes the parity map as JSON for the interface index)
#include "mg_test_main.h"

#include <cstdio>
#include <filesystem>
#include <fstream>
#include <iterator>
#include <set>
#include <sstream>
#include <string>
#include <vector>

#include "midigenesis/core/json.h"
#include "midigenesis/core/project.h"
#include "midigenesis/mcp/cli_parity.h"
#include "midigenesis/mcp/tool_registry.h"

namespace fs = std::filesystem;
using namespace mg;

namespace {
int failures = 0;
void expect(bool ok, const std::string& what) {
    if (!ok) {
        ++failures;
        std::printf("PARITY FAIL %s\n", what.c_str());
    }
}

std::string slurp(const fs::path& p) {
    std::ifstream in(p, std::ios::binary);
    return {std::istreambuf_iterator<char>(in), std::istreambuf_iterator<char>()};
}
std::vector<std::uint8_t> bytesOf(const fs::path& p) {
    const auto s = slurp(p);
    return {s.begin(), s.end()};
}
Json jsonOf(const fs::path& p) {
    auto j = Json::parse(slurp(p));
    if (!j) throw std::runtime_error("not JSON: " + p.string());
    return j.value();
}
int rcOf(const fs::path& work, const std::string& name) { return std::stoi(slurp(work / (name + ".rc"))); }

// "error: [code] message" -> code; "error: message" -> message.
std::string cliCode(const std::string& err) {
    const auto open = err.find('['), close = err.find(']');
    if (open != std::string::npos && close != std::string::npos && close > open) return err.substr(open + 1, close - open - 1);
    return {};
}
std::string cliMessage(std::string err) {
    if (const auto at = err.rfind("error: "); at != std::string::npos) err = err.substr(at + 7);
    while (!err.empty() && (err.back() == '\n' || err.back() == '\r')) err.pop_back();
    return err;
}
std::string toolMessage(const mcp::ToolOutcome& o) { return o.text.substr(0, o.text.find('\n')); }
std::string toolCode(const mcp::ToolOutcome& o) {
    const auto m = toolMessage(o);
    const auto colon = m.find(':');
    return colon == std::string::npos ? m : m.substr(0, colon);
}

int run(const fs::path& root, const fs::path& work, const fs::path& fixture) {
    const mcp::ToolRegistry reg = mcp::builtinRegistry();
    const std::string source = slurp(fixture);
    auto call = [&](const std::string& tool, const Json& args) {
        mcp::ToolContext ctx;
        auto o = reg.call(tool, args, ctx);
        if (!o) throw std::runtime_error("unknown tool " + tool);
        return *o;
    };

    // 1. The map covers the registry, the CLI usage and the review stdio adapter.
    {
        const auto& rows = mcp::chartCliParity();
        std::set<std::string> mapped;
        for (const auto& r : rows) {
            expect(mapped.insert(r.cli + "|" + r.tool).second, "duplicate map row for " + r.cli + " " + r.tool);
            if (r.status == "cli-only")
                expect(r.tool.empty() && r.toolInputs == "none" && !r.note.empty(), r.cli + ": a CLI-only row says why and names no tool");
            else
                expect(r.toolInputs == "inline" || r.toolInputs == "opaque-id", r.tool + ": tool inputs must be inline or an opaque id");
            if (r.server == "native") expect(reg.find(r.tool) != nullptr, "mapped native tool missing from the registry: " + r.tool);
        }
        for (const auto* t : reg.tools())
            if (t->name.rfind("chart.", 0) == 0) {
                bool rowed = false;
                for (const auto& r : rows) rowed = rowed || r.tool == t->name;
                expect(rowed, "chart tool without a parity row: " + t->name);
            }
        const std::string usage = slurp(work / "usage.txt");
        for (const auto& r : rows) {
            if (r.cli.rfind("midigenesis ", 0) != 0) continue;
            std::string command = r.cli.substr(0, r.cli.find(' ', 12));
            expect(usage.find("  " + command + " ") != std::string::npos, "CLI command of the map not in the usage: " + command);
        }
        std::istringstream lines(usage);
        for (std::string line; std::getline(lines, line);) {
            const auto at = line.find("midigenesis ");
            if (at == std::string::npos) continue;
            const auto word = line.substr(at + 12, line.find(' ', at + 12) - (at + 12));
            if (word.find("chart") == std::string::npos && word != "suggest" && word != "experiment" && word != "lifecycle" &&
                word != "revisions")
                continue;
            bool found = false;
            for (const auto& r : rows) found = found || r.cli.rfind("midigenesis " + word, 0) == 0;
            expect(found, "CLI chart command without a parity row: " + word);
        }
        const std::string adapter = slurp(root / "scripts/experiments/review/morph_stdio.py");
        for (const auto& r : rows)
            if (r.server == "review-stdio" && !r.tool.empty())
                expect(adapter.find("\"" + r.tool + "\"") != std::string::npos, "review stdio tool not in morph_stdio.py: " + r.tool);
        const Json doc = mcp::chartCliParityJson();
        expect(doc["schema"].asString() == mcp::kCliParitySchema && doc["rows"].size() == rows.size(), "parity map JSON");
    }

    // MG-4253: a drum row that stops inside a bar (made-up chart): chart.check accepts it, chart.export_midi gives the MIDI of
    // the row written out and names code, line and steps. Planted fault: the old rule (both refuse).
    for (const char* dialect : {"funk", "industrial"}) {
        auto song = [](const std::string& rests) {
            return "CHART 3\nSONG \"Test Row\"\nTEMPO 100\nMETRE 4/4\nKEY E F# G A B C D\nPAT low BASS\nN 1:4:E2:100\nPAT beat KIT\n"
                   "snare (....X...)x4...x" + rests + "\nSECTION \"Groove\" bars=6\n1-6 low, beat\nEND OF SONG\n";
        };
        const auto cut = call("chart.export_midi", JsonObject{{"dialect", dialect}, {"source", song("")}});
        const auto written = call("chart.export_midi", JsonObject{{"dialect", dialect}, {"source", song("............")}});
        expect(!cut.isError && !written.isError && cut.structured["midi_sha256"] == written.structured["midi_sha256"] && written.structured["warnings"].size() == 0,
               std::string("chart.export_midi fills a drum row, ") + dialect + ": " + cut.text);
        expect(!cut.isError && cut.structured["warnings"].size() == 1 &&
                   cut.structured["warnings"].asArray()[0].asString().rfind("chart.count.bar_steps: line 9: the drum row stops inside a bar: 36 steps, bars here have 16;", 0) == 0,
               std::string("and names it, ") + dialect);
        const auto checked = call("chart.check", JsonObject{{"dialect", dialect}, {"source", song("")}});
        expect(!checked.isError && checked.structured["accepted"].asBool() && checked.structured["counts"]["warning"].asInt() == 1 &&
                   checked.structured["rules"].asString() == "mgchart-check/21",
               std::string("chart.check accepts it with a warning, ") + dialect);
        // The tools that read or write such a chart name the row in their result, and say nothing about a chart without one.
        const auto one = [](const Json& where) {
            return where["warnings"].size() == 1 && where["warnings"].asArray()[0].asString().rfind("chart.count.bar_steps: line ", 0) == 0;
        };
        for (const bool filled : {true, false}) {
            const std::string text = song(filled ? "" : "............");
            const auto part = call("chart.extract", JsonObject{{"dialect", dialect}, {"source", text}, {"section", 1}, {"lane", "BASS"}, {"boundary_policy", "preserve"}});
            expect(!part.isError && (filled ? one(part.structured) : !part.structured.contains("warnings")), std::string("chart.extract, ") + dialect);
            if (part.isError) continue;
            Json req = part.structured["request"];
            req["source"] = text;
            req["transpose"] = 12;
            const auto next = call("chart.write", req);
            expect(!next.isError && (filled ? one(next.structured) : !next.structured.contains("warnings")), std::string("chart.write, ") + dialect);
            Json edit = part.structured["request"];
            edit["source"] = text;
            edit["morph"] = JsonObject{{"changes", JsonArray{Json(JsonObject{{"index", 1}, {"velocity", 90}})}}};
            const auto morphed = call("chart.morph", edit);
            expect(!morphed.isError && (filled ? one(morphed.structured) : !morphed.structured.contains("warnings")), std::string("chart.morph, ") + dialect);
        }
        const Json anchors = JsonObject{{"schema", "mg.chart.identity-anchors/1"}, {"dialect", dialect}, {"phrases", JsonArray{}}};
        const auto same = call("chart.identity_check", JsonObject{{"dialect", dialect}, {"parent", song("............")}, {"candidate", song("")}, {"anchors", anchors}});
        expect(!same.isError && one(same.structured["candidate"]) && !same.structured["parent"].contains("warnings"), std::string("chart.identity_check, ") + dialect + ": " + same.text);
    }

    // 2. chart-extract and chart.extract.
    const Json extractArgs = JsonObject{{"dialect", "funk"}, {"source", source}, {"section", 3}, {"lane", "BASS"},
                                        {"boundary_policy", "preserve"}};
    {
        expect(rcOf(work, "extract") == 0, "CLI chart-extract accepted");
        const auto o = call("chart.extract", extractArgs);
        expect(!o.isError && o.structured == jsonOf(work / "extract.out"), "chart.extract equals chart-extract");
    }
    // 3. chart-write and chart.write (inline source in place of --base, the same pitch edit).
    {
        expect(rcOf(work, "write") == 0, "CLI chart-write accepted");
        Json req = jsonOf(work / "req.json");
        req["source"] = source;
        req["transpose"] = -12;
        req["note_indices"] = Json(JsonArray{Json(1)});
        const auto o = call("chart.write", req);
        expect(!o.isError && o.structured == jsonOf(work / "write.out"), "chart.write equals chart-write");
    }
    // 4. chart-morph and chart.morph: the catalogue and one explicit change.
    {
        expect(rcOf(work, "catalog") == 0 && rcOf(work, "morph") == 0, "CLI chart-morph accepted");
        const auto cat = call("chart.morph", JsonObject{{"catalog", true}});
        const bool same = !cat.isError && Json::parse(cat.structured.dump()).value() == jsonOf(work / "catalog.out");
        if (!same) {
            std::ofstream(work / "catalog-mcp.json", std::ios::binary) << (cat.isError ? cat.text : cat.structured.dump());
        }
        expect(same, "chart.morph catalog equals chart-morph --catalog (see catalog-mcp.json)");
        Json req = jsonOf(work / "req-morph.json");
        req["source"] = source;
        const auto o = call("chart.morph", req);
        expect(!o.isError && o.structured == jsonOf(work / "morph.out"), "chart.morph equals chart-morph");
    }
    // 5. midi-export FILE.mgchart and chart.export_midi, with and without a credit.
    {
        expect(rcOf(work, "export") == 0 && rcOf(work, "export-credit") == 0, "CLI midi-export accepted");
        const auto o = call("chart.export_midi", JsonObject{{"dialect", "funk"}, {"source", source}});
        expect(!o.isError && o.structured["midi_sha256"].asString() == sha256Hex(bytesOf(work / "cli.mid")) &&
                   o.structured["source_sha256"].asString() == sha256Hex(source) &&
                   o.structured["bytes"].asInt() == static_cast<std::int64_t>(fs::file_size(work / "cli.mid")),
               "chart.export_midi equals midi-export");
        const auto c = call("chart.export_midi", JsonObject{{"dialect", "funk"}, {"source", source}, {"credit", "Parity Test"}});
        expect(!c.isError && c.structured["midi_sha256"].asString() == sha256Hex(bytesOf(work / "cli-credit.mid")) &&
                   c.structured["midi_sha256"].asString() != o.structured["midi_sha256"].asString(),
               "chart.export_midi --credit equals midi-export --credit");
    }
    // 6. Refusals: the same code, or the same text where the CLI prints no code.
    {
        expect(rcOf(work, "bad-extract") == 5, "CLI refuses an unknown section");
        Json bad = extractArgs;
        bad["section"] = 999;
        const auto o = call("chart.extract", bad);
        const auto code = cliCode(slurp(work / "bad-extract.err"));
        expect(o.isError && !code.empty() && toolCode(o) == code, "same refusal code for an unknown section (" + code + ")");
        // MG-3765: section_selector gives the CLI's selector extract; an index past the matches is the same bad argument.
        Json sel = extractArgs;
        sel.mutObject().erase("section");
        sel["section_selector"] = "refrain[last]";
        const auto picked = call("chart.extract", sel);
        expect(rcOf(work, "sel-extract") == 0 && !picked.isError && picked.structured == jsonOf(work / "sel-extract.out") &&
                   picked.structured["request"]["section"].asInt() == 9,
               "chart.extract section_selector equals chart-extract --section refrain[last] (section 9)");
        sel["section_selector"] = "refrain[9]";
        const auto selBad = call("chart.extract", sel);
        expect(rcOf(work, "bad-sel") == 2 && cliCode(slurp(work / "bad-sel.err")) == "chart.extract.section" &&
                   selBad.isError && toolCode(selBad) == "chart.extract.section",
               "same bad-argument refusal for a selector past the matches");

        expect(rcOf(work, "bad-write") == 5 && cliCode(slurp(work / "bad-write.err")) == "chart.write.request",
               "CLI refuses a request field that is not in the contract");
        Json req = jsonOf(work / "req.json");
        req["source"] = source;
        req["path"] = "C:/Windows/win.ini";
        const auto w = call("chart.write", req);
        expect(w.isError && toolCode(w) == "mcp.tool.invalid_arguments", "chart.write refuses the same field at its schema");

        expect(rcOf(work, "broken-export") == 4, "CLI refuses broken chart text");
        const auto b = call("chart.export_midi", JsonObject{{"dialect", "funk"}, {"source", slurp(work / "broken.mgchart")}});
        expect(b.isError && toolCode(b) == "chart.export.invalid" &&
                   toolMessage(b) == "chart.export.invalid: " + cliMessage(slurp(work / "broken-export.err")),
               "same refusal text for broken chart text");
    }
    // 7. Size limits: 262144 bytes of chart text for chart-extract and both tools; midi-export reads up to 16 MiB (MG-3714).
    {
        const std::string big = slurp(work / "oversize.mgchart");
        expect(big.size() == 262145, "oversize fixture size");  // no trailing newline (CMake would write CRLF)
        for (const char* name : {"oversize-extract", "oversize-export"}) expect(rcOf(work, name) == 3, std::string("CLI size cap: ") + name);
        Json args = extractArgs;
        args["source"] = big;
        expect(toolCode(call("chart.extract", args)) == "mcp.tool.invalid_arguments", "chart.extract size cap");
        expect(toolCode(call("chart.export_midi", JsonObject{{"dialect", "funk"}, {"source", big}})) == "mcp.tool.invalid_arguments",
               "chart.export_midi size cap");
        const std::string fits = source + std::string(262144 - source.size(), '\n');
        expect(!call("chart.export_midi", JsonObject{{"dialect", "funk"}, {"source", fits}}).isError, "chart text at the cap is accepted");
    }
    // 8. Client filesystem injection: no chart tool takes a path, at the top level or nested.
    {
        const std::vector<std::pair<std::string, Json>> bases = {
            {"chart.extract", extractArgs},
            {"chart.export_midi", JsonObject{{"dialect", "funk"}, {"source", source}}},
            {"chart.check", JsonObject{{"dialect", "funk"}, {"source", source}}},
            {"chart.analyze", JsonObject{{"dialect", "funk"}, {"source", source}, {"weights", "funk"}}},
            {"chart.format_preview", JsonObject{{"dialect", "funk"}, {"text", source}}},
            {"chart.morph", JsonObject{{"catalog", true}}},
        };
        for (const auto& [tool, args] : bases) {
            for (const char* key : {"path", "file", "out", "base", "dir", "workspace", "handoff_root", "bin_dir"}) {
                Json injected = args;
                injected[key] = (root / "scripts").string();
                const auto o = call(tool, injected);
                expect(o.isError && toolCode(o) == "mcp.tool.invalid_arguments", tool + " refuses the client path field " + key);
            }
        }
        Json nested = jsonOf(work / "req-morph.json");
        nested["source"] = source;
        nested["morph"]["policy"] = JsonObject{{"path", fixture.string()}};
        expect(call("chart.morph", nested).isError, "chart.morph refuses a nested path field");
        Json ref = JsonObject{{"dialect", "funk"}, {"source", source}, {"weights", "funk"}};
        ref["references"] = Json(JsonArray{Json(JsonObject{{"id", "r"}, {"source", source}, {"dialect", "funk"},
                                                            {"provenance", "original"}, {"path", fixture.string()}})});
        expect(call("chart.analyze", ref).isError, "chart.analyze refuses a path in a reference");
        // A path given where chart text belongs is read as text, never opened.
        Json asPath = extractArgs;
        asPath["source"] = fixture.string();
        const auto p = call("chart.extract", asPath);
        expect(p.isError, "chart.extract reads a path as chart text, not as a file");
        const auto e = call("chart.export_midi", JsonObject{{"dialect", "funk"}, {"source", fixture.string()}});
        expect(e.isError, "chart.export_midi reads a path as chart text, not as a file");
    }
    // 10. Experiment status, cancel and resume: the same run record as chart.experiment status and cancel.
    {
        expect(rcOf(work, "exp-status") == 0 && jsonOf(work / "exp-status.out") == jsonOf(work / "run-running/result.json"),
               "experiment status prints the run record");
        expect(rcOf(work, "exp-status-queued") == 0 &&
                   jsonOf(work / "exp-status-queued.out") ==
                       Json(JsonObject{{"run_id", "00000000000000000000000000000124"}, {"stop", "queued"}}),
               "experiment status of a run with no record yet is queued");
        expect(rcOf(work, "exp-cancel") == 0 && fs::exists(work / "run-running/cancel") &&
                   jsonOf(work / "exp-cancel.out") ==
                       Json(JsonObject{{"run_id", "0123456789abcdef0123456789abcdef"}, {"stop", "cancellation requested"}}),
               "experiment cancel records the request with the tool's answer");
        expect(rcOf(work, "exp-cancel-done") == 5 && cliCode(slurp(work / "exp-cancel-done.err")) == "monitor.cancel.not_running" &&
                   !fs::exists(work / "run-retained/cancel"),
               "experiment cancel refuses a finished run");
        expect(rcOf(work, "exp-status-none") == 5 && cliCode(slurp(work / "exp-status-none.err")) == "monitor.run.unknown",
               "experiment status refuses a folder without a run");
        expect(rcOf(work, "exp-resume-none") == 5 && cliCode(slurp(work / "exp-resume-none.err")) == "experiment.resume.nothing",
               "experiment resume refuses a folder without an earlier run");
    }
    // 11. Lifecycle controller workspaces: experiment status and cancel give the controller's own answers.
    {
        expect(rcOf(work, "life-status") == 0 && rcOf(work, "life-status-lifecycle") == 0 &&
                   jsonOf(work / "life-status.out") == jsonOf(work / "life-status-lifecycle.out"),
               "experiment status equals lifecycle status");
        expect(rcOf(work, "life-cancel") == 0 && jsonOf(work / "life-cancel-file.json")["schema"].asString() == "mg.experiment.cancel/1",
               "experiment cancel writes the controller's cancel request");
        expect(rcOf(work, "life-cancel-done") == 5 && cliCode(slurp(work / "life-cancel-done.err")) == "monitor.cancel.not_running" &&
                   !fs::exists(work / "life-retained/cancel"),
               "experiment cancel refuses a finished controller run");
    }
    // 12. A lifecycle plan given to `experiment` runs as `lifecycle run`; the review stdio adapter runs it too.
    {
        expect(rcOf(work, "life-run-experiment") == 0 && rcOf(work, "life-run-lifecycle") == 0 &&
                   slurp(work / "lw1/result.json") == slurp(work / "lw2/result.json") && !slurp(work / "lw1/result.json").empty(),
               "experiment PLAN equals lifecycle run for a controller plan");
        if (fs::exists(work / "adapter-run.jsonl")) {
            const auto reply = Json::parse(slurp(work / "adapter-run.out"));
            expect(reply && reply.value()["result"]["structuredContent"].isObject() && fs::exists(work / "adapter-result.json"),
                   "chart.experiment runs a controller plan (see adapter-run.out/.err)");
            if (fs::exists(work / "adapter-result.json")) {
                Json a = jsonOf(work / "adapter-result.json"), c = jsonOf(work / "lw2/result.json");
                expect(a["decision"] == c["decision"] && a["state"] == c["state"] && a["stop"] == c["stop"],
                       "chart.experiment and lifecycle run reach the same decision");
                expect(rcOf(work, "adapter-status") == 0 && jsonOf(work / "adapter-status.out") == jsonOf(work / "adapter-runrec.json"),
                       "experiment status of the adapter's run is the controller's run record");
            }
        }
    }
    // 13. The revision store commands: reads, the lease, and refusals without the lease or a pointer.
    {
        expect(rcOf(work, "rev-usage") == 2, "revisions usage");
        expect(rcOf(work, "rev-scan") == 0 && jsonOf(work / "rev-scan.out")["revisions"].size() == 0, "revisions scan of an empty store");
        expect(rcOf(work, "rev-show-missing") == 7, "revisions show of an unknown id is refused");
        expect(rcOf(work, "rev-pointer") == 0 && jsonOf(work / "rev-pointer.out").isNull(), "no pointer before the first selection");
        expect(rcOf(work, "rev-promote-nolease") == 7 && cliCode(slurp(work / "rev-promote-nolease.err")) == "revision.lease",
               "promote without the title lease is refused");
        expect(rcOf(work, "rev-lease") == 0 && jsonOf(work / "rev-lease.out")["holder"].asString() == "me", "the lease is taken");
        expect(rcOf(work, "rev-lease-other") == 7 && cliCode(slurp(work / "rev-lease-other.err")) == "experiment.lease_held",
               "a second holder is refused while the lease is live");
        expect(rcOf(work, "rev-rollback-none") == 7, "rollback with no pointer is refused");
        expect(rcOf(work, "rev-release") == 0, "the lease is released");
    }
    // 9. Cancellation: native chart tools are synchronous and bounded by the tool time budget; an expired budget
    // returns the typed timeout and no result.
    {
        mcp::ToolContext ctx;
        ctx.deadline = std::chrono::steady_clock::now() - std::chrono::seconds(1);
        const auto o = reg.call("chart.export_midi", JsonObject{{"dialect", "funk"}, {"source", source}}, ctx);
        expect(o && o->isError && toolCode(*o) == "mcp.tool.timeout", "an expired budget cancels chart.export_midi");
    }
    if (failures) {
        std::printf("chart_cli_parity_check: %d failure(s)\n", failures);
        return 1;
    }
    std::printf("chart_cli_parity_check: OK %zu rows\n", mcp::chartCliParity().size());
    return 0;
}
}  // namespace

MG_TEST_MAIN_ARGS(chart_cli_parity_check, int argc, char** argv) {
    if (argc == 3 && std::string(argv[1]) == "--print-json") {  // MG-3694: input of mg_repo_check interface-index
        std::ofstream out(std::filesystem::path(argv[2]), std::ios::binary);
        out << mcp::chartCliParityJson().dump(2) << "\n";
        if (!out) {
            std::fprintf(stderr, "chart_cli_parity_check: cannot write %s\n", argv[2]);
            return 2;
        }
        return 0;
    }
    if (argc < 4) {
        std::fprintf(stderr, "usage: chart_cli_parity_check <repo root> <work dir> <fixture.mgchart>\n");
        return 2;
    }
    try {
        return run(argv[1], argv[2], argv[3]);
    } catch (const std::exception& e) {
        std::fprintf(stderr, "exception: %s\n", e.what());
        return 1;
    }
}
