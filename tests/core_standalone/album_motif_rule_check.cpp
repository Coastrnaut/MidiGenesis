// MG-2599. Mode `motifs`: every song of the fixture album states an album motif (the rule passes), and planted albums
// break it: a song that states none, one motif, four motifs, no motif, and a song without a version.
// Mode `arc`: the album arc is rechecked on the compiled songs. The declared energies keep the arc; the same songs with
// the opener's notes made quiet break it, although the declared energies did not change.
// Mode `energy`: the album energy with the pilot's two readings (plan energy and note density, no velocity) and with the
// current three, against values computed here by hand.
// Usage: album_motif_rule_check motifs|arc|energy <tests/fixtures/album>. Prints "album_motif_rule_check: OK".
#include "mg_test_main.h"

#include <cstdio>
#include <filesystem>
#include <fstream>
#include <map>
#include <sstream>
#include <string>
#include <vector>

#include "midigenesis/composer/album.h"
#include "midigenesis/composer/album_metrics.h"
#include "midigenesis/mgl/compiler.h"
#include "midigenesis/mgl/parser.h"

#define CHECK(x) do { if (!(x)) { std::fprintf(stderr, "CHECK failed: %s (%s:%d)\n", #x, __FILE__, __LINE__); return 1; } } while (0)

namespace fs = std::filesystem;
using namespace mg;
using namespace mg::album;

namespace {

std::string readFile(const fs::path& p) {
    std::ifstream in(p, std::ios::binary);
    std::ostringstream ss;
    ss << in.rdbuf();
    return ss.str();
}

struct Songs {
    Album album;
    std::vector<mgl::Document> plans;
    std::vector<Composition> scores;
};

const std::map<std::string, std::string> kFiles = {
    {"ignition", "01_ignition.mgl"}, {"long-watch", "02_long_watch.mgl"}, {"squall-line", "03_squall_line.mgl"}, {"first-light", "04_first_light.mgl"}};

// The fixture album in its sequenced order, every song compiled with seed 1.
bool load(const fs::path& dir, Songs& out) {
    auto j = Json::parse(readFile(dir / "album.json"));
    if (!j.ok()) return false;
    auto a = albumFromJson(j.value());
    if (!a.ok()) return false;
    std::vector<TrackReadings> planned;
    for (const auto& t : a->tracks) planned.push_back(plannedReadings(t));
    out.album = applySequence(a.value(), sequenceAlbum(a.value(), planned));
    for (const auto& t : out.album.tracks) {
        auto parsed = mgl::parseText(readFile(dir / kFiles.at(t.id)));
        if (!parsed.ok()) return false;
        mgl::CompileOptions o;
        o.seed = 1;
        auto compiled = mgl::compile(*parsed.document, o);
        if (!compiled.ok()) return false;
        out.plans.push_back(*parsed.document);
        out.scores.push_back(*compiled.composition);
    }
    return true;
}

std::vector<TrackReadings> measured(const Songs& s) {
    std::vector<TrackReadings> r;
    for (std::size_t i = 0; i < s.scores.size(); ++i) r.push_back(measuredReadings(s.album.tracks[i], s.scores[i], &s.plans[i]));
    return r;
}

// The rule for this album; `without` is the index of a song that has no version yet.
MotifRule ruleOf(const Songs& s, std::size_t without = 99) {
    std::vector<const Composition*> scores;
    for (std::size_t i = 0; i < s.scores.size(); ++i) scores.push_back(i == without ? nullptr : &s.scores[i]);
    auto m = measureAlbum(s.album, measured(s), scores);
    return m.ok() ? checkMotifRule(m.value()) : MotifRule{"error", "", 0, {}};
}

int checkMotifs(const Songs& s) {
    const MotifRule kept = ruleOf(s);
    CHECK(kept.outcome == "pass" && kept.motifCount == "pass" && kept.motifs == 2 && kept.tracks.size() == 4);
    for (const auto& t : kept.tracks) CHECK(t.outcome == "pass" && !t.motifs.empty());
    CHECK(motifRuleToJson(kept)["tracks"].size() == 4 && motifRuleToJson(kept)["outcome"].asString() == "pass");

    // One song states no album motif: all its pitched notes become the same pitch.
    Songs flat = s;
    for (auto& track : flat.scores[1].tracks)
        if (track.channel != kPercussionChannel)
            for (auto& n : track.notes) n.pitch = 60;
    const MotifRule broken = ruleOf(flat);
    CHECK(broken.outcome == "fail" && broken.tracks[1].outcome == "fail" && broken.tracks[1].motifs.empty());
    CHECK(broken.tracks[0].outcome == "pass" && broken.tracks[2].outcome == "pass" && broken.tracks[3].outcome == "pass");

    // The bible holds two or three motifs.
    Songs count = s;
    count.album.bible.motifs.resize(1);
    CHECK(ruleOf(count).motifCount == "fail" && ruleOf(count).outcome == "fail");
    count.album.bible.motifs = {s.album.bible.motifs[0], s.album.bible.motifs[1], s.album.bible.motifs[0]};
    count.album.bible.motifs[2].name = "THIRD";
    CHECK(ruleOf(count).motifCount == "pass" && ruleOf(count).outcome == "pass");
    count.album.bible.motifs.push_back(s.album.bible.motifs[1]);
    count.album.bible.motifs[3].name = "FOURTH";
    CHECK(ruleOf(count).motifCount == "fail" && ruleOf(count).outcome == "fail");
    count.album.bible.motifs.clear();
    CHECK(ruleOf(count).outcome == "not_applicable");

    // A song without a version is never a pass.
    const MotifRule open = ruleOf(s, 2);
    CHECK(open.outcome == "not_measured" && open.tracks[2].outcome == "not_measured" && open.tracks[0].outcome == "pass");
    return 0;
}

const RuleResult* arcRule(const ArcReport& r, const std::string& id) {
    for (const auto& x : r.rules)
        if (x.id == id) return &x;
    return nullptr;
}

int checkArcAfterCompile(const Songs& s) {
    std::vector<TrackReadings> declared;
    for (const auto& t : s.album.tracks) declared.push_back(plannedReadings(t));
    CHECK(checkArc(s.album, declared).pass);

    const auto real = measured(s);
    for (const auto& r : real) CHECK(r.measured && r.notesPerSecond && r.meanVelocity && r.tempo > 0);
    const ArcReport compiled = checkArc(s.album, real);
    const auto* opener = arcRule(compiled, "opener_strongest");
    CHECK(opener != nullptr);

    // The opener's notes become very quiet and few; its declared energy stays the highest of the album.
    Songs quiet = s;
    for (auto& track : quiet.scores[0].tracks) {
        if (track.notes.size() > 4) track.notes.resize(4);
        for (auto& n : track.notes) n.velocity = 1;
    }
    const auto weak = measured(quiet);
    CHECK(weak[0].energy < real[0].energy);
    const ArcReport after = checkArc(quiet.album, weak);
    const auto* broken = arcRule(after, "opener_strongest");
    CHECK(broken && broken->outcome == Outcome::Fail && !after.pass);
    CHECK(checkArc(quiet.album, declared).pass);  // the declared energies alone do not notice it
    return 0;
}

bool near(double a, double b) { return a - b < 1e-9 && b - a < 1e-9; }

int checkEnergy(const Songs& s) {
    const std::map<std::string, double> pilot = {{"ignition", 0.82}, {"long-watch", 0.47}, {"squall-line", 0.78}, {"first-light", 0.52}};
    for (const auto& r : measured(s)) {
        CHECK(r.planEnergy && r.notesPerSecond && r.meanVelocity);
        CHECK(*r.planEnergy - pilot.at(r.trackId) < 0.006 && pilot.at(r.trackId) - *r.planEnergy < 0.006);
        const double density = *r.notesPerSecond / 32.0 < 1.0 ? *r.notesPerSecond / 32.0 : 1.0;
        CHECK(near(r.energy, (*r.planEnergy + density + *r.meanVelocity / 127.0) / 3.0));
        TrackReadings two = r;
        two.meanVelocity.reset();
        CHECK(near(combinedEnergy(two), (*r.planEnergy + density) / 2.0));
        CHECK(!near(combinedEnergy(two), r.energy));
    }
    return 0;
}

}  // namespace

MG_TEST_MAIN_ARGS(album_motif_rule_check, int argc, char** argv) {
    Songs s;
    if (argc != 3 || !load(argv[2], s)) {
        std::fprintf(stderr, "usage: album_motif_rule_check motifs|arc|energy <tests/fixtures/album>\n");
        return 2;
    }
    const std::string mode = argv[1];
    const int rc = mode == "arc" ? checkArcAfterCompile(s) : mode == "energy" ? checkEnergy(s) : checkMotifs(s);
    if (rc == 0) std::puts("album_motif_rule_check: OK");
    return rc;
}
