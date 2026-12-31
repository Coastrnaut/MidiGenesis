// MG-3923 (part d of MG-2119, CAP-0502 AC-5) backlog.cap_0502.ac05_plan_fields_round_trip_midi: with song marks on,
// `studio export --format mid` stores the plan fields and re-importing the file restores them.
//   plan_marks_roundtrip_check <song.mgl> <scratch dir>
// In process on an in-memory project (as atomic_export_check). The head version gets four sections with distinct energy and
// tension, two motifs and chords. Then: (1) the export with --song-marks, read back with readSmf + smfToComposition, has the
// same chords, sections (label, type, start, bars, energy, tension), motifs and part roles; (2) the export without marks is
// byte-identical to writeSmf(compositionToSmf(score, V3)); (3) one broken mg:section mark gives one import.plan_mark_ignored
// and the other sections are kept; (4) planted fault energy-dropped: a read-back with every energy reset is refused. The
// (5) the plan marks win over the plain section markers, which stay in the file; a song without sections and motifs gets no plan mark. The
// package's full_composition.mid with --song-marks is read back too. Prints "plan_marks_roundtrip_check: OK". Offline, 0 USD.
#include "mg_test_main.h"

#include <algorithm>
#include <cstdio>
#include <optional>
#include <filesystem>
#include <fstream>
#include <memory>
#include <sstream>
#include <string>
#include <vector>

#include "midigenesis/core/json.h"
#include "midigenesis/core/project.h"
#include "midigenesis/midi/plan_marks.h"
#include "midigenesis/midi/smf.h"
#include "midigenesis/workspace/commands.h"
#include "midigenesis/workspace/envelope.h"
#include "midigenesis/workspace/legacy_import.h"
#include "midigenesis/workspace/store.h"
#include "studio_core.h"

namespace fs = std::filesystem;
using mg::Json;
namespace st = mg::studio;
namespace ws = mg::ws;
namespace midi = mg::midi;

namespace {

int g_failures = 0;
#define EXPECT(cond, what)                                                                         \
    do {                                                                                           \
        if (!(cond)) {                                                                             \
            ++g_failures;                                                                          \
            std::fprintf(stderr, "FAIL %s (%s:%d)\n", std::string(what).c_str(), __FILE__, __LINE__); \
        }                                                                                          \
    } while (0)

std::string readFile(const fs::path& p) {
    std::ifstream in(p, std::ios::binary);
    std::ostringstream ss;
    ss << in.rdbuf();
    return ss.str();
}

struct RunOut {
    int code = -1;
    std::string out, err;
};

RunOut runStudio(const std::vector<std::string>& args, const st::Host& host) {
    std::ostringstream out, err;
    std::istringstream in;
    RunOut r;
    r.code = st::run(args, host, out, err, in);
    r.out = out.str();
    r.err = err.str();
    return r;
}

struct TestProject {
    std::unique_ptr<ws::MemoryWorkspaceStore> store = std::make_unique<ws::MemoryWorkspaceStore>();
    fs::path dir;
    st::Host host() {
        st::Host h;
        h.program = "plan_marks_roundtrip_check";
        ws::MemoryWorkspaceStore* s = store.get();
        h.openProject = [s](const std::string&, bool, bool) -> mg::Result<st::ProjectAccess> {
            st::ProjectAccess a;
            a.store = std::shared_ptr<ws::WorkspaceStore>(std::shared_ptr<void>(), s);  // non-owning
            return a;
        };
        return h;
    }
};

bool makeProject(TestProject& proj, const std::string& song, const fs::path& work) {
    proj.dir = work / "project";
    fs::create_directories(proj.dir);
    auto created = ws::WorkspaceService::create(*proj.store, "plan marks check");
    if (!created.ok()) return std::fprintf(stderr, "create: %s\n", created.error().message.c_str()), false;
    ws::WorkspaceService svc = std::move(created).take();
    auto read = ws::readLegacy(song, ws::LegacyFormat::Mgl, 1);
    if (!read.ok()) return std::fprintf(stderr, "read: %s\n", read.error().message.c_str()), false;
    auto imported = ws::importLegacy(svc, read.value(), std::nullopt, ws::hostActor(ws::Host::Cli));
    if (!imported.ok()) return std::fprintf(stderr, "import: %s\n", imported.error().message.c_str()), false;
    return true;
}

// The plan of the test: four sections, two motifs, two chords; committed as a manual edit. Returns the head score.
std::optional<mg::Composition> givePlan(TestProject& proj) {
    auto opened = ws::WorkspaceService::open(*proj.store);
    if (!opened.ok()) return std::nullopt;
    ws::WorkspaceService svc = std::move(opened).take();
    const ws::Snapshot head = svc.snapshot("main").value();
    mg::Composition edited = head.envelope.score;
    const int bars = std::max(4, edited.totalBars());
    const int each = bars / 4;
    const char* types[] = {"intro", "verse", "chorus", "outro"};
    const double energy[] = {0.2, 0.45, 0.875, 0.3};
    const double tension[] = {0.1, 0.6, 0.75, 0.25};
    edited.sections.clear();
    for (int i = 0; i < 4; ++i) {
        mg::Section s;
        s.label = std::string(types[i]) + " " + std::to_string(i + 1);
        s.type = types[i];
        s.startBar = i * each;
        s.bars = i == 3 ? bars - 3 * each : each;
        s.energy = energy[i];
        s.tension = tension[i];
        edited.sections.push_back(s);
    }
    // The song's own motifs stay; two test motifs are added. A note that names a motif the song does not define (the
    // fixture's notes carry their THEME names) is cleared, so the read back has no plan mark to ignore.
    edited.motifs.push_back({"hook", {0, 2, 4, 2}, {240, 240, 480, 960}, "test motif a"});
    edited.motifs.push_back({"answer", {4, 3, 1}, {480, 480, 960}, "test motif b"});
    for (auto& t : edited.tracks)
        for (auto& n : t.notes)
            if (!n.motifId.empty() && std::none_of(edited.motifs.begin(), edited.motifs.end(), [&n](const mg::MotifDef& m) { return m.id == n.motifId; }))
                n.motifId.clear();
    const mg::Tick bar = edited.timeMap.barToTick(1);
    mg::ChordEvent c1;
    c1.start = 0;
    c1.duration = bar;
    c1.symbol = "C";
    c1.roman = "I";
    c1.root = 0;
    c1.pitchClasses = {0, 4, 7};
    mg::ChordEvent c2 = c1;
    c2.start = bar;
    c2.symbol = "Am";
    c2.roman = "vi";
    c2.root = 9;
    c2.pitchClasses = {9, 0, 4};
    edited.chords = {c1, c2};
    auto env = ws::applyManualEdit(head.envelope, edited, "plan of the check");
    if (!env.ok()) return std::fprintf(stderr, "edit: %s\n", env.error().message.c_str()), std::nullopt;
    ws::ChangeRequest change;
    change.branch = "main";
    change.baseToken = head.token.str();
    change.proposed = env.value();
    change.reason = "plan of the check";
    if (!svc.commit(change, ws::hostActor(ws::Host::Cli)).ok()) return std::nullopt;
    return svc.snapshot("main").value().envelope.score;
}

std::vector<std::string> exportCmd(const TestProject& proj, const std::string& format, const fs::path& out, bool marks) {
    std::vector<std::string> v = {"studio", "export", "--format", format, "--out", out.generic_string()};
    if (marks) v.push_back("--song-marks");
    v.insert(v.end(), {"--project", proj.dir.generic_string(), "--json"});
    return v;
}

struct Reread {
    bool ok = false;
    mg::Composition song;
    midi::ImportReport report;
};
Reread reread(const std::string& bytes) {
    Reread r;
    auto f = midi::readSmf(std::vector<std::uint8_t>(bytes.begin(), bytes.end()));
    if (!f.ok()) return r;
    auto c = midi::smfToComposition(f.value(), r.report);
    if (!c.ok()) return r;
    r.song = c.value();
    r.ok = true;
    return r;
}

// The comparison of the check: empty when the plan fields of `got` equal `want`; else the first difference.
std::string planMiss(const mg::Composition& want, const mg::Composition& got) {
    if (got.sections.size() != want.sections.size())
        return "sections: " + std::to_string(got.sections.size()) + " instead of " + std::to_string(want.sections.size());
    for (std::size_t i = 0; i < want.sections.size(); ++i) {
        const auto& a = want.sections[i];
        const auto& b = got.sections[i];
        if (a.label != b.label || a.type != b.type || a.startBar != b.startBar || a.bars != b.bars) return "section " + std::to_string(i + 1) + " placement or name";
        if (a.energy != b.energy) return "section " + std::to_string(i + 1) + " energy";
        if (a.tension != b.tension) return "section " + std::to_string(i + 1) + " tension";
    }
    if (got.motifs != want.motifs) return "motifs";
    if (got.chords.size() != want.chords.size()) return "chords: " + std::to_string(got.chords.size()) + " instead of " + std::to_string(want.chords.size());
    for (std::size_t i = 0; i < want.chords.size(); ++i) {
        auto a = want.chords[i];
        a.locked = false;
        if (got.chords[i] != a) return "chord " + std::to_string(i + 1);
    }
    if (got.tracks.size() != want.tracks.size()) return "tracks: " + std::to_string(got.tracks.size()) + " instead of " + std::to_string(want.tracks.size());
    for (std::size_t i = 0; i < want.tracks.size(); ++i)
        if (got.tracks[i].role != want.tracks[i].role) return "role of track " + std::to_string(i + 1);
    return {};
}

int run(const std::string& songPath, const fs::path& work) {
    TestProject proj;
    if (!makeProject(proj, songPath, work)) return 1;
    const auto score = givePlan(proj);
    if (!score) return std::fprintf(stderr, "the plan could not be committed\n"), 1;
    st::Host host = proj.host();

    // (1) with song marks
    fs::create_directories(work / "marks");
    auto r = runStudio(exportCmd(proj, "mid", work / "marks", true), host);
    EXPECT(r.code == 0, "export with --song-marks: " + r.out + r.err);
    const std::string marked = readFile(work / "marks" / "song.mid");
    const Reread back = reread(marked);
    EXPECT(back.ok, "the marked file reads back");
    const std::string miss = planMiss(*score, back.song);
    EXPECT(miss.empty(), "round trip: " + miss);
    int ignoredClean = 0;
    for (const auto& w : back.report.warnings) ignoredClean += w.code == "import.plan_mark_ignored";
    EXPECT(ignoredClean == 0, "the marked file reads back with no ignored plan mark (got " + std::to_string(ignoredClean) + ")");

    // (2) without song marks: the plain export, byte for byte
    fs::create_directories(work / "plain");
    r = runStudio(exportCmd(proj, "mid", work / "plain", false), host);
    EXPECT(r.code == 0, "export without marks: " + r.out + r.err);
    const auto plain = midi::writeSmf(midi::compositionToSmf(*score, midi::SmfExportVersion::V3));
    EXPECT(readFile(work / "plain" / "song.mid") == std::string(plain.begin(), plain.end()), "without --song-marks the bytes equal compositionToSmf alone");
    EXPECT(readFile(work / "plain" / "song.mid").find("mg:section") == std::string::npos, "no plan mark without --song-marks");

    // (3) one broken section mark (same length, so the file stays readable)
    std::string broken = marked;
    const auto at = broken.find("mg:section {");
    EXPECT(at != std::string::npos, "the marked file has an mg:section mark");
    if (at != std::string::npos) {
        broken[at + std::string("mg:section ").size()] = '#';
        const Reread b = reread(broken);
        int warned = 0;
        for (const auto& w : b.report.warnings) warned += w.code == "import.plan_mark_ignored";
        EXPECT(b.ok && warned == 1, "one broken mark gives one import.plan_mark_ignored (got " + std::to_string(warned) + ")");
        int kept = 0;
        for (std::size_t i = 1; i < score->sections.size(); ++i)
            for (const auto& s : b.song.sections)
                kept += s.startBar == score->sections[i].startBar && s.energy == score->sections[i].energy && s.tension == score->sections[i].tension;
        EXPECT(kept == 3, "the other three sections are kept (got " + std::to_string(kept) + ")");
    }

    // (4) planted fault energy-dropped
    mg::Composition dropped = back.song;
    for (auto& s : dropped.sections) s.energy = 0.5;
    EXPECT(!planMiss(*score, dropped).empty(), "planted fault energy-dropped not caught");

    // (5) other programs still find a plain marker for each section; with other names in them the plan marks give the sections
    auto file = midi::readSmf(std::vector<std::uint8_t>(marked.begin(), marked.end()));
    EXPECT(file.ok(), "the marked file is read");
    if (file.ok()) {
        std::vector<std::string> plainNames;
        for (auto& track : file.value().tracks)
            for (auto& e : track.events)
                if (e.isMeta() && e.metaType == 0x06) {
                    plainNames.emplace_back(e.data.begin(), e.data.end());
                    const std::string other = "another name";
                    e.data.assign(other.begin(), other.end());
                }
        std::vector<std::string> labels;
        for (const auto& s : score->sections) labels.push_back(s.label);
        EXPECT(plainNames == labels, "one plain marker for each section, with its name (got " + std::to_string(plainNames.size()) + ")");
        const auto bytes = midi::writeSmf(file.value());
        const Reread both = reread(std::string(bytes.begin(), bytes.end()));
        const std::string bothMiss = both.ok ? planMiss(*score, both.song) : "not read";
        EXPECT(bothMiss.empty(), "the plan marks win over the plain markers: " + bothMiss);
    }
    mg::Composition bare = *score;
    bare.sections.clear();
    bare.motifs.clear();
    for (auto& t : bare.tracks)
        for (auto& n : t.notes) n.motifId.clear();
    midi::SmfFile unmarked = midi::compositionToSmf(bare, midi::SmfExportVersion::V3);
    const auto bareBytes = midi::writeSmf(unmarked);
    midi::addPlanMarks(bare, unmarked);
    EXPECT(midi::writeSmf(unmarked) == bareBytes, "a song without sections and motifs gets no plan mark");

    // The package: full_composition.mid carries the plan too.
    fs::create_directories(work / "package");
    r = runStudio(exportCmd(proj, "package", work / "package", true), host);
    EXPECT(r.code == 0, "package with --song-marks: " + r.out + r.err);
    const Reread pkg = reread(readFile(work / "package" / "song" / "full_composition.mid"));
    EXPECT(pkg.ok && pkg.song.sections.size() == score->sections.size() && pkg.song.motifs == score->motifs,
           "the package's full_composition.mid brings the sections and motifs back");

    // The same through the export command: a project whose song has no plan fields.
    {
        auto opened = ws::WorkspaceService::open(*proj.store);
        EXPECT(opened.ok(), "the project opens");
        if (opened.ok()) {
            ws::WorkspaceService svc = std::move(opened).take();
            const ws::Snapshot head = svc.snapshot("main").value();
            auto env = ws::applyManualEdit(head.envelope, bare, "without plan fields");
            ws::ChangeRequest change;
            change.branch = "main";
            change.baseToken = head.token.str();
            if (env.ok()) change.proposed = env.value();
            change.reason = "without plan fields";
            EXPECT(env.ok() && svc.commit(change, ws::hostActor(ws::Host::Cli)).ok(), "the song without plan fields is stored");
            const auto without = svc.snapshot("main");
            EXPECT(without.ok() && without->envelope.score.sections.empty() && without->envelope.score.motifs.empty(), "the stored song has no plan fields");
        }
        fs::create_directories(work / "bare");
        r = runStudio(exportCmd(proj, "mid", work / "bare", true), host);
        EXPECT(r.code == 0, "export of a song without plan fields: " + r.out + r.err);
        const std::string bytes = readFile(work / "bare" / "song.mid");
        EXPECT(bytes.find("mg:role ") != std::string::npos, "the song marks are on");
        EXPECT(bytes.find("mg:section") == std::string::npos && bytes.find("mg:motif") == std::string::npos, "studio export --song-marks writes no plan mark for a song without plan fields");
    }

    std::printf("round trip: %zu sections, %zu motifs, %zu chords, %zu roles\n", score->sections.size(), score->motifs.size(), score->chords.size(), score->tracks.size());
    if (g_failures) return 1;
    std::printf("plan_marks_roundtrip_check: OK\n");
    return 0;
}

}  // namespace

MG_TEST_MAIN_ARGS(plan_marks_roundtrip_check, int argc, char** argv) {
    if (argc != 3) {
        std::fprintf(stderr, "usage: plan_marks_roundtrip_check SONG.mgl SCRATCH\n");
        return 2;
    }
    try {
        std::error_code ec;
        fs::remove_all(argv[2], ec);
        fs::create_directories(argv[2]);
        return run(argv[1], argv[2]);
    } catch (const std::exception& e) {
        std::fprintf(stderr, "exception: %s\n", e.what());
        return 1;
    }
}
