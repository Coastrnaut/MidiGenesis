// MG-1532: `studio export --export-report` writes what a file says differently and names the version of the song.
//   export_report_check <scratch dir> report | revision
#include "mg_test_main.h"

#include <algorithm>
#include <cstdio>
#include <filesystem>
#include <map>
#include <sstream>
#include <string>
#include <vector>

#include "midigenesis/core/hash.h"
#include "midigenesis/core/json.h"
#include "midigenesis/core/project.h"
#include "studio_catalog.h"
#include "studio_core.h"

#define CHECK(x, why) do { if (!(x)) { std::fprintf(stderr, "CHECK failed: %s [%s] (%s:%d)\n", #x, std::string(why).c_str(), __FILE__, __LINE__); return 1; } } while (0)

namespace fs = std::filesystem;
using mg::Json;
namespace st = mg::studio;

namespace {

std::string run(std::vector<std::string> args) {  // "<exit code> <output>"
    st::Host host;
    host.program = "export_report_check";
    std::ostringstream out, err;
    std::istringstream in;
    args.insert(args.begin(), "studio");
    args.push_back("--json");
    const int code = st::run(args, host, out, err, in, st::builtinRegistry());
    return std::to_string(code) + " " + out.str();
}
std::string text(const fs::path& p) {
    auto r = mg::readText(p.string());
    return r.ok() ? std::move(r).take() : std::string();
}
Json json(const fs::path& p) {
    auto r = Json::parse(text(p));
    return r.ok() ? std::move(r).take() : Json();
}

// Two notes of one key overlap (the MIDI writer shortens one) and the muted part is left out only when asked for.
mg::Composition song() {
    mg::Composition c;
    c.title = "Report";
    c.key = {2, "dorian"};  // a MIDI key signature cannot name it
    c.timeMap.setTempo(0, 120);
    c.sections = {{"a", "a", 0, 2, 0.5, 0.5, false}};
    for (int i = 0; i < 2; ++i) {
        mg::Track t;
        t.id = c.allocateId();
        t.name = i == 0 ? "Sketch" : "Pad";
        t.role = mg::TrackRole::Pad;
        t.channel = i;
        t.muted = i == 0;
        for (int n = 0; n < 4; ++n) t.notes.push_back({c.allocateId(), mg::Tick(n) * 480, 600, 60, 80 + n});
        c.tracks.push_back(t);
    }
    return c;
}
int items(const Json& report, const std::string& target, const std::string& kind) {
    int n = 0;
    for (const auto& i : report["items"].asArray()) n += i["target"].asString() == target && i["kind"].asString() == kind ? 1 : 0;
    return n;
}

int report(const fs::path& dir, const std::string& project) {
    const std::map<std::string, std::string> files = {{"mid", "song.mid"}, {"musicxml", "song.musicxml"}};
    for (const auto& [format, name] : files) {
        const fs::path plain = dir / (format + "-plain"), asked = dir / (format + "-report");
        fs::create_directories(plain);
        fs::create_directories(asked);
        std::string r = run({"export", "--input", project, "--format", format, "--out", plain.string()});
        CHECK(r.rfind("0 ", 0) == 0, r);
        r = run({"export", "--input", project, "--format", format, "--export-report", "--exclude-muted", "--out", asked.string()});
        CHECK(r.rfind("0 ", 0) == 0, r);
        CHECK(r.find("muted track left out with its") != std::string::npos, r);  // the result itself says it
        const fs::path silent = dir / (format + "-muted");
        fs::create_directories(silent);
        r = run({"export", "--input", project, "--format", format, "--exclude-muted", "--out", silent.string()});
        CHECK(r.rfind("0 ", 0) == 0 && r.find("muted track left out with its") != std::string::npos, "also without --export-report: " + r);
        const std::string reportName = name + ".export_report.json";
        CHECK(!fs::exists(plain / reportName), "only when asked for");
        const Json doc = json(asked / reportName);
        CHECK(doc["items"].isArray() && items(doc, name, "muted_track") == 1, doc.dump());
        CHECK(format != "mid" || items(doc, name, "key_change") == 1, doc.dump());
        CHECK(items(doc, name, format == "mid" ? "overlap_truncated" : "velocities") > 0 || items(doc, name, "same_pitch_overlap") > 0, doc.dump());
        for (const auto& i : doc["items"].asArray()) CHECK(i["target"].asString() == name, i.dump());
        // The manifest lists the report like every other file.
        bool listed = false;
        const Json manifest = json(asked / (name + ".manifest.json"));
        for (const auto& f : manifest["files"].asArray())
            listed = listed || (f["name"].asString() == reportName && f["sha256"].asString() == mg::sha256Hex(text(asked / reportName)));
        CHECK(listed, manifest.dump());
        // Without --exclude-muted the file keeps its bytes.
        const fs::path same = dir / (format + "-same");
        fs::create_directories(same);
        r = run({"export", "--input", project, "--format", format, "--export-report", "--out", same.string()});
        CHECK(r.rfind("0 ", 0) == 0 && text(same / name) == text(plain / name) && !text(same / name).empty(), r);
        CHECK(text(asked / name) != text(plain / name), "the muted part is gone");
    }
    return 0;
}

int revision(const fs::path& dir, const std::string& project) {
    std::vector<Json> versions;
    for (const std::string format : {"mid", "musicxml", "package"}) {
        const fs::path out = dir / ("revision-" + format);
        fs::create_directories(out);
        const std::string r = run({"export", "--input", project, "--format", format, "--export-report", "--out", out.string()});
        CHECK(r.rfind("0 ", 0) == 0, r);
        const Json doc = json(format == "package" ? out / "song" / "export_report.json" : out / ("song." + format + ".export_report.json"));
        CHECK(doc["revision"]["id"].isString() && !doc["revision"]["id"].asString().empty() && !doc["revision"]["token"].asString().empty(), doc.dump());
        versions.push_back(doc["revision"]);
    }
    CHECK(versions[0]["token"] == versions[1]["token"] && versions[1]["token"] == versions[2]["token"], "one version, one token");
    const fs::path plain = dir / "package-plain";
    fs::create_directories(plain);
    const std::string r = run({"export", "--input", project, "--format", "package", "--out", plain.string()});
    CHECK(r.rfind("0 ", 0) == 0 && !json(plain / "song" / "export_report.json").contains("revision"), r);
    return 0;
}

}  // namespace

MG_TEST_MAIN_ARGS(export_report_check, int argc, char** argv) {
    if (argc < 3) return 2;
    const fs::path dir = argv[1];
    const std::string mode = argv[2], project = (dir / "song.mgproj").string();
    fs::remove_all(dir);
    fs::create_directories(dir);
    CHECK(mg::saveProject(project, song()).ok(), "song");
    if (mode == "report" ? report(dir, project) : mode == "revision" ? revision(dir, project) : 2) return 1;
    std::printf("export_report_check %s: OK\n", mode.c_str());
    return 0;
}
