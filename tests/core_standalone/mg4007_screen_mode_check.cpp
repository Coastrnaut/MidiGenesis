// MG-4007: the mode of the originality check on the assistant's tool and in the exported folder. Every melody is made up.
// Cases:
//   tool    score.screen: a tune under a higher voice, in the song and in the reference, is found only with a mode that reads
//           inner voices; an unknown mode is refused; the result form lists the mode; the error numbers keep their note
//   bundle  originality_screen.json is the report of the chosen mode, and that of top without a choice
// Usage: mg4007_screen_mode_check <case> <work folder>
#include "mg_test_main.h"

#include <cstdio>
#include <filesystem>
#include <fstream>
#include <iterator>
#include <optional>
#include <string>
#include <vector>

#include "../support/mcp_workspace_fixture.h"
#include "midigenesis/analysis/originality_screen.h"
#include "midigenesis/core/project.h"
#include "midigenesis/export/package.h"

#define CHECK(x) do { if (!(x)) { std::printf("mg4007_screen_mode_check: FAIL %s (line %d)\n", #x, __LINE__); return 1; } } while (0)

namespace {
using namespace mg;
using analysis::ScreenMode;
namespace fs = std::filesystem;

const std::vector<int> kTune = {72, 74, 76, 77, 79, 81, 79, 76};  // C5 D5 E5 F5 G5 A5 G5 E5
const std::vector<int> kAbove(8, 84);                             // C6 eight times
const char* const kModes[] = {"top", "all_voice", "combined"};

// Quarter notes in one track; the voices sound together.
Composition songOf(const std::vector<std::vector<int>>& voices) {
    Composition c;
    c.title = "Mode study";
    Track t;
    t.id = c.allocateId();
    t.name = "LEAD";
    t.role = TrackRole::Lead;
    for (std::size_t i = 0; i < kTune.size(); ++i)
        for (const auto& v : voices) {
            Note n;
            n.id = c.allocateId();
            n.start = static_cast<Tick>(i) * 480;
            n.duration = 480;
            n.pitch = v[i];
            n.velocity = 90;
            t.notes.push_back(n);
        }
    c.tracks.push_back(t);
    return c;
}

Json reference(const std::string& label, const Composition& c) {
    Json notes = Json::array();
    for (const auto& n : c.tracks[0].notes)
        notes.push(mgtest::args({{"pitch", Json(n.pitch)}, {"start", Json(static_cast<std::int64_t>(n.start))}, {"duration", Json(static_cast<std::int64_t>(n.duration))}}));
    return mgtest::args({{"label", Json(label)}, {"provenance", Json("original")}, {"notes", notes}});
}

// The same song as a plan: the tool's workspace opens plans only.
std::string planOf(const std::vector<std::vector<int>>& voices) {
    static const char* const kNames[] = {"C", "C#", "D", "D#", "E", "F", "F#", "G", "G#", "A", "A#", "B"};
    std::string notes;
    for (std::size_t i = 0; i < kTune.size(); ++i)
        for (const auto& v : voices)
            notes += "NOTE " + std::string(kNames[v[i] % 12]) + std::to_string(v[i] / 12 - 1) + " AT BAR " + std::to_string(i / 4 + 1) + " BEAT " +
                     std::to_string(i % 4 + 1) + " LENGTH 1/4; ";
    return "MGL 1\nCOMPOSITION \"Mode study\"\nTEMPO 100\nKEY C_MAJOR\nMETER 4/4\nSECTION A 2 BARS\nTRACK LEAD { ROLE LEAD }\n"
           "PATCH TRACK LEAD BARS 1..2 { " + notes + "}\n";
}

struct Tool {
    mgtest::McpWorkspaceFixture f;
    mgtest::McpWorkspaceFixture::Opened o;
    explicit Tool(const std::vector<std::vector<int>>& voices) : f({{"song.mgl", planOf(voices)}}), o(f.open("song.mgl")) {}
    mgtest::ToolCall screen(const Json& ref, const std::optional<std::string>& mode) {
        Json a = mgtest::args({{"session_id", Json(o.session)}, {"project_id", Json(o.project)}, {"references", Json(JsonArray{ref})}});
        if (mode) a["mode"] = Json(*mode);
        return f.call("score.screen", a);
    }
};

int tool() {
    const Composition tune = songOf({kTune}), covered = songOf({kAbove, kTune});
    Tool inSong({kAbove, kTune}), inReference({kTune});
    const struct { const char* name; Tool& tool; Json ref; } sides[] = {{"in the song", inSong, reference("tune", tune)},
                                                                       {"in the reference", inReference, reference("chords", covered)}};
    for (const auto& side : sides) {
        const auto plain = side.tool.screen(side.ref, std::nullopt);
        if (plain.isError) std::printf("  %s\n", plain.text.c_str());
        CHECK(!plain.isError && plain.structured["screen"]["outcome"].asString() == "clear");
        CHECK(plain.structured["screen"]["mode"].asString() == "top");
        CHECK(plain.structured.dump() == side.tool.screen(side.ref, "top").structured.dump());
        for (const char* mode : kModes) {
            const auto r = side.tool.screen(side.ref, mode);
            if (r.isError) std::printf("  %s\n", r.text.c_str());
            CHECK(!r.isError);
            const Json& s = r.structured["screen"];
            const std::string want = std::string(mode) == "top" ? "clear" : "hit";
            if (s["outcome"].asString() != want) std::printf("  %s, %s: %s\n", side.name, mode, s["outcome"].asString().c_str());
            CHECK(s["mode"].asString() == mode && s["outcome"].asString() == want);
            CHECK(s["sources"].asArray()[0]["ppq"].asInt() == 480 && s["sources"].asArray()[0]["ppq_source"].asString() == "assumed");
            // The numbers of misses and false hits never stand alone.
            CHECK(s["error_rates"]["misses"]["count"].isInt() && s["error_rates"]["mode"].asString() == mode);
            CHECK(s["error_rates"]["basis"].asString().find("planted synthetic pairs") != std::string::npos);
            CHECK(s["error_rates"]["basis"].asString().find("not error rates for real music") != std::string::npos);
        }
    }
    const auto odd = inSong.screen(sides[0].ref, "every_voice");
    if (odd.text.find("/mode") == std::string::npos) std::printf("  unknown mode: %s\n", odd.text.substr(0, 300).c_str());
    CHECK(odd.isError && !odd.structured.contains("screen") && odd.text.find("/mode") != std::string::npos);
    // A wrong grid is refused with its label in these modes too.
    Json wrong = sides[1].ref;
    wrong["ppq"] = Json(0);
    const auto refused = inReference.screen(wrong, "combined");
    CHECK(refused.isError && refused.text.find("source 'chords': ppq must be 1 to 32767") != std::string::npos);

    const auto* entry = inSong.f.registry().find("score.screen");
    CHECK(entry != nullptr);
    CHECK(entry->inputSchema["properties"]["mode"]["enum"].size() == 3);
    const Json& form = entry->outputSchema["properties"]["screen"];
    CHECK(form["properties"]["mode"]["enum"].dump() == "[\"top\",\"all_voice\",\"combined\"]");
    CHECK(form["properties"]["outcome"]["enum"].size() == 5 && form["properties"]["error_rates"]["type"].asString() == "object");
    std::string required;
    for (const auto& k : form["required"].asArray()) required += k.asString() + " ";
    CHECK(required.find("mode ") != std::string::npos && required.find("error_rates ") != std::string::npos);
    return 0;
}

std::string exported(const Composition& song, const std::vector<analysis::ScreenSource>& refs, std::optional<ScreenMode> mode, const fs::path& work) {
    exporter::BundleOptions opt;
    opt.renderAudio = opt.includeVariations = opt.includeMusicXml = false;
    opt.originalityScreen = true;
    opt.screenSources = refs;
    if (mode) opt.screenMode = *mode;
    std::error_code ec;
    fs::remove_all(work / "song", ec);
    if (!exporter::exportBundle(song, nullptr, work.string(), "song", opt).ok()) return "";
    std::ifstream in(work / "song" / "originality_screen.json", std::ios::binary);
    return {std::istreambuf_iterator<char>(in), std::istreambuf_iterator<char>()};
}

int bundle(const fs::path& work) {
    std::error_code ec;
    fs::remove_all(work, ec);
    fs::create_directories(work, ec);
    const Composition tune = songOf({kTune}), covered = songOf({kAbove, kTune});
    const std::vector<analysis::ScreenSource> refs = {{"tune", "original", Json(), analysis::screenLinesOf(tune), tune}};
    for (const ScreenMode mode : {ScreenMode::Top, ScreenMode::AllVoice, ScreenMode::Combined}) {
        analysis::ScreenOptions o;
        o.mode = mode;
        o.baseline = true;
        const auto want = analysis::originalityScreenJson(covered, refs, analysis::kScreenDefaultThreshold, false, o);
        CHECK(want.ok());
        const std::string file = exported(covered, refs, mode, work);
        if (file != want.value().dump(1) + "\n") std::printf("  the file of mode %s is another report\n", analysis::screenModeName(mode));
        CHECK(file == want.value().dump(1) + "\n");
        CHECK(want.value()["mode"].asString() == analysis::screenModeName(mode));
        CHECK(want.value()["outcome"].asString() == (mode == ScreenMode::Top ? "clear" : "hit"));
    }
    const std::string plain = exported(covered, refs, std::nullopt, work);
    CHECK(!plain.empty() && plain == exported(covered, refs, ScreenMode::Top, work));
    fs::remove_all(work, ec);
    return 0;
}

}  // namespace

MG_TEST_MAIN_ARGS(mg4007_screen_mode_check, int argc, char** argv) {
    const std::string wanted = argc > 1 ? argv[1] : "";
    int failed = 1;
    if (wanted == "tool") failed = tool();
    else if (wanted == "bundle" && argc > 2) failed = bundle(fs::path(argv[2]));
    else std::printf("mg4007_screen_mode_check: unknown case '%s'\n", wanted.c_str());
    if (failed == 0) std::printf("mg4007_screen_mode_check %s: OK\n", wanted.c_str());
    return failed;
}
