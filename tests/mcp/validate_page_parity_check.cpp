// MG-2369 (extends MG-201): one validation result on the command line and over MCP, and paging that shows each bar once.
//   validate_page_parity_check validate CLI CORPUS_DIR EXAMPLES_DIR WORK_DIR    backlog.r8_096.ac01
//       For every .mgl of CORPUS_DIR and EXAMPLES_DIR, plus a generated plan with over 100 diagnostics, the stdout of
//       `CLI mgl validate FILE --json` equals the mgl.validate tool result run in process (compared as compact JSON).
//       Sources the MCP transport cannot carry (empty, over 256 KiB, not UTF-8) are skipped by name. The CLI object in
//       the MG-201-era shape (an empty "path" left out) is planted and must be reported as a mismatch.
//   validate_page_parity_check paging                                            backlog.r8_096.ac02
//       A 12-bar song: score.notes, score.harmony and score.sections paged at every limit from 1 to the total, and
//       score.notes and score.harmony read in bar windows of 1, 2 and 3 bars, show each item exactly once, in order,
//       equal to the one-page read, the last page ending with next_offset -1. A planted pager that repeats one item per
//       page and one that skips one must both be caught.
// Offline: the local CLI and in-process tools only; no provider, no network.
#include "mg_test_main.h"

#include <algorithm>
#include <cstdio>
#include <filesystem>
#include <fstream>
#include <functional>
#include <sstream>
#include <string>
#include <vector>

#include "mcp_workspace_fixture.h"
#include "midigenesis/core/json.h"
#include "midigenesis/core/platform.h"
#include "midigenesis/core/text.h"
#include "midigenesis/mcp/tool_registry.h"

using mg::Json;
namespace fs = std::filesystem;

namespace {

int failures = 0;
bool planted = false;  // planted runs: failures are counted and printed as expected
void check(bool ok, const std::string& what) {
    if (ok) return;
    ++failures;
    std::printf("validate_page_parity_check: %s %s\n", planted ? "planted (expected)" : "FAIL", what.c_str());
}

std::string readBytes(const fs::path& p) {
    std::ifstream in(p, std::ios::binary);
    std::ostringstream s;
    s << in.rdbuf();
    return s.str();
}

// ---------------- validate (AC-1) ----------------

Json mcpValidate(const mg::mcp::ToolRegistry& registry, const std::string& source) {
    mg::mcp::ToolContext ctx;
    ctx.deadline = std::chrono::steady_clock::now() + mg::mcp::kDefaultToolBudget;
    Json a = Json::object();
    a["source"] = Json(source);
    auto o = registry.call("mgl.validate", a, ctx);
    if (!o || o->isError) return Json();
    return o->structured;
}

// The MG-201-era command-line shape: an empty "path" is left out.
Json mg201Shape(Json result) {
    Json out = Json::object();
    out["ok"] = result["ok"];
    if (result.contains("flags")) out["flags"] = result["flags"];
    mg::JsonArray ds;
    for (const auto& d : result["diagnostics"].asArray()) {
        Json e = Json::object();
        for (const auto& [k, v] : d.asObject())
            if (!(k == "path" && v.asString().empty())) e[k] = v;
        ds.push_back(std::move(e));
    }
    out["diagnostics"] = Json(std::move(ds));
    return out;
}

int validateMode(const std::string& cli, const fs::path& corpus, const fs::path& examples, const fs::path& work) {
    std::error_code ec;
    fs::remove_all(work, ec);
    fs::create_directories(work);
    std::vector<fs::path> files;
    for (const auto& dir : {corpus, examples})
        for (const auto& e : fs::directory_iterator(dir))
            if (e.path().extension() == ".mgl") files.push_back(e.path());
    std::sort(files.begin(), files.end());
    // Over 100 diagnostics: 150 tracks with an unknown engine.
    std::string many = "MGL 1\nCOMPOSITION \"Many problems\"\nTEMPO 100\nKEY C_MAJOR\nMETER 4/4\nSECTION A 4 BARS\n";
    for (int i = 0; i < 150; ++i) many += "TRACK T" + std::to_string(i) + " { ROLE pad; ENGINE no_such_engine_" + std::to_string(i) + " }\n";
    const fs::path manyPath = work / "many_diagnostics.mgl";
    std::ofstream(manyPath, std::ios::binary) << many;
    files.push_back(manyPath);

    const auto registry = mg::mcp::builtinRegistry();
    int compared = 0, plantedCaught = 0;
    std::vector<std::string> skipped;
    std::size_t manyCount = 0;
    for (const auto& f : files) {
        const std::string name = f.filename().string();
        const std::string src = readBytes(f);
        if (src.empty() || src.size() > 262144 || !mg::text::isValidUtf8(src)) {
            skipped.push_back(name);
            continue;
        }
        const Json mcp = mcpValidate(registry, src);
        mg::platform::CommandOptions opt;
        std::fflush(nullptr);
        const auto r = mg::platform::runCommand(cli, {"mgl", "validate", f.string(), "--json"}, opt);
        auto cliJson = Json::parse(r.out);
        check(cliJson.ok(), name + ": the command line printed one JSON object (exit " + std::to_string(r.exitCode) + ")");
        check(!mcp.isNull(), name + ": mgl.validate answered");
        if (!cliJson.ok() || mcp.isNull()) continue;
        ++compared;
        check(cliJson.value().dump() == mcp.dump(), name + ": command line and MCP results are equal");
        check((r.exitCode == 0) == mcp["ok"].asBool(), name + ": exit 0 exactly when ok");
        if (mg201Shape(mcp).dump() != mcp.dump()) ++plantedCaught;  // the old shape would not match
        if (f == manyPath) {
            manyCount = mcp["diagnostics"].asArray().size();
            check(mcp["diagnostics"].asArray().back()["code"].asString() == "mgl.too_many_diagnostics", "the cut list ends with mgl.too_many_diagnostics");
        }
    }
    check(compared >= 50, "at least 50 sources compared (got " + std::to_string(compared) + ")");
    // The shared cap keeps 100 diagnostics and adds one mgl.too_many_diagnostics entry.
    check(manyCount == 101, "the generated plan is cut at 100 diagnostics plus the cut notice on both routes (got " + std::to_string(manyCount) + ")");
    check(plantedCaught > 0, "the planted MG-201-era shape mismatches at least one source");
    std::string skippedList;
    for (const auto& s : skipped) skippedList += (skippedList.empty() ? "" : ",") + s;
    std::printf("validate_page_parity_check: skipped by name (transport cannot carry): %s\n", skippedList.c_str());
    if (failures) return 1;
    std::printf("validate_page_parity_check: OK validate (%d compared, %zu skipped by name; planted shape caught on %d)\n", compared,
                skipped.size(), plantedCaught);
    return 0;
}

// ---------------- paging (AC-2) ----------------

const char* kSong = R"(MGL 1
COMPOSITION "Paging study"
TEMPO 110
KEY C_MAJOR
METER 4/4
SECTION A 4 BARS
SECTION B 4 BARS
SECTION C 4 BARS
HARMONY main { C | F | G | C | Am | Dm | G | C | F | G | Em | C }
TRACK BASS { ROLE bass; ENGINE bass_octave; FOLLOW HARMONY; REGISTER C2..C3 }
)";

enum class Pager { Faithful, Repeat, Skip };

// The largest page each tool accepts (score.notes 500, the other lists 200).
std::int64_t maxLimit(const char* tool) { return std::string(tool) == "score.notes" ? 500 : 200; }

struct Reader {
    mgtest::McpWorkspaceFixture& f;
    std::string session, project;
    Json base(const char* tool) const {
        Json a = Json::object();
        a["session_id"] = Json(session);
        a["project_id"] = Json(project);
        if (std::string(tool) == "score.notes") a["track"] = Json("BASS");
        return a;
    }
    // Pages from offset 0 with `limit` until next_offset is -1; returns the items in order and the page count.
    std::vector<std::string> pages(const char* tool, Json args, std::int64_t limit, Pager pager, bool& endedAtMinusOne) {
        std::vector<std::string> out;
        std::int64_t offset = 0;
        endedAtMinusOne = false;
        for (int guard = 0; guard < 10000; ++guard) {
            args["offset"] = Json(offset);
            args["limit"] = Json(limit);
            const auto r = f.call(tool, args);
            if (r.isError) break;
            for (const auto& i : r.structured["items"].asArray()) out.push_back(i.dump());
            const std::int64_t next = r.structured["next_offset"].asInt(-2);
            if (next == -1) {
                endedAtMinusOne = true;
                break;
            }
            if (next < 0) break;
            offset = pager == Pager::Repeat ? next - 1 : pager == Pager::Skip ? next + 1 : next;
        }
        return out;
    }
};

void pagingAssertions(Reader& rd, Pager pager, const std::string& label) {
    for (const char* tool : {"score.notes", "score.harmony", "score.sections"}) {
        bool end = false;
        const auto all = rd.pages(tool, rd.base(tool), maxLimit(tool), Pager::Faithful, end);
        check(!all.empty() && end, label + std::string(": ") + tool + " one-page read ends with next_offset -1");
        for (std::int64_t limit = 1; limit <= static_cast<std::int64_t>(all.size()); ++limit) {
            const auto got = rd.pages(tool, rd.base(tool), limit, pager, end);
            if (got != all || !end) {
                check(false, label + ": " + tool + " paged at limit " + std::to_string(limit) + " shows each item once, in order (" +
                                 std::to_string(got.size()) + " of " + std::to_string(all.size()) + " items)");
                break;
            }
        }
    }
}

int barWindows(Reader& rd) {
    int windows = 0;
    for (const char* tool : {"score.notes", "score.harmony"}) {
        bool end = false;
        const auto all = rd.pages(tool, rd.base(tool), maxLimit(tool), Pager::Faithful, end);
        for (int width : {1, 2, 3}) {
            std::vector<std::string> joined;
            for (int from = 1; from <= 12; from += width) {
                Json a = rd.base(tool);
                a["from_bar"] = Json(from);
                a["to_bar"] = Json(std::min(12, from + width - 1));
                const auto items = rd.pages(tool, a, maxLimit(tool), Pager::Faithful, end);
                ++windows;
                check(end, std::string(tool) + " window " + std::to_string(from) + " ends with next_offset -1");
                for (const auto& i : items) {
                    const auto bar = Json::parse(i).value()["bar"].asInt();
                    check(bar >= from && bar <= from + width - 1, std::string(tool) + " item of bar " + std::to_string(bar) +
                                                                      " only in its own window (" + std::to_string(from) + ")");
                    joined.push_back(i);
                }
            }
            check(joined == all, std::string(tool) + " bar windows of " + std::to_string(width) + " show each item once");
        }
        Json past = rd.base(tool);
        past["from_bar"] = Json(13);
        past["to_bar"] = Json(20);
        const auto none = rd.pages(tool, past, 50, Pager::Faithful, end);
        check(none.empty() && end, std::string(tool) + " window past the end is empty with next_offset -1");
        Json off = rd.base(tool);
        off["offset"] = Json(static_cast<std::int64_t>(all.size() + 5));
        off["limit"] = Json(10);
        const auto r = rd.f.call(tool, off);
        check(r.structured["items"].asArray().empty() && r.structured["next_offset"].asInt() == -1,
              std::string(tool) + " offset past the total is an empty page with next_offset -1");
    }
    return windows;
}

int pagingMode() {
    mgtest::McpWorkspaceFixture f({{"paging.mgl", kSong}});
    const auto o = f.open("paging.mgl");
    Reader rd{f, o.session, o.project};
    bool end = false;
    const auto notes = rd.pages("score.notes", rd.base("score.notes"), maxLimit("score.notes"), Pager::Faithful, end);
    const auto chords = rd.pages("score.harmony", rd.base("score.harmony"), maxLimit("score.harmony"), Pager::Faithful, end);
    check(notes.size() >= 12 && chords.size() == 12, "the fixture has notes and 12 chords (" + std::to_string(notes.size()) + " notes, " +
                                                         std::to_string(chords.size()) + " chords)");
    pagingAssertions(rd, Pager::Faithful, "faithful");
    const int windows = barWindows(rd);
    for (const auto& [pager, name] : {std::make_pair(Pager::Repeat, "repeat"), std::make_pair(Pager::Skip, "skip")}) {
        const int before = failures;
        planted = true;
        pagingAssertions(rd, pager, std::string("planted ") + name);
        planted = false;
        const bool caught = failures > before;
        failures = before;
        check(caught, std::string("the planted ") + name + " pager is caught");
    }
    if (failures) return 1;
    std::printf("validate_page_parity_check: OK paging (%zu notes, %zu chords, 3 sections; %d bar windows; planted repeat and skip caught)\n",
                notes.size(), chords.size(), windows);
    return 0;
}

}  // namespace

MG_TEST_MAIN_ARGS(validate_page_parity_check, int argc, char** argv) {
    const std::string mode = argc > 1 ? argv[1] : "";
    if (mode == "validate" && argc == 6) return validateMode(argv[2], argv[3], argv[4], argv[5]);
    if (mode == "paging") return pagingMode();
    std::fprintf(stderr, "usage: validate_page_parity_check validate CLI CORPUS EXAMPLES WORK | paging\n");
    return 2;
}
