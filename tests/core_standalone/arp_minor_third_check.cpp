// MG-3487 backlog.mg_3487.ac01_arpeggio_minor_third: an arpeggio step on which no chord sounds plays the third of the
// key's scale. Steps:
//   1. A minor without chords: every arp_* strategy (version 2) plays only A, C and E;
//   2. C major without chords, and A minor with chords: the notes equal those of the old rule;
//   3. scales with both thirds or neither keep the major third;
//   4. an MGL song: rules 2 change the notes, set the mark and print one note; rules 1 give the old notes without either;
//      a major-key song and a song with HARMONY are byte-identical under both rules and carry no mark;
//   5. replayPlan under rules 1 gives the old song's file.
#include "mg_test_main.h"
#include <cstdio>
#include <set>
#include <string>

#include "midigenesis/core/project.h"
#include "midigenesis/generators/discovery_lab.h"
#include "midigenesis/generators/math.h"
#include "midigenesis/generators/generators.h"
#include "midigenesis/mgl/compiler.h"
#include "midigenesis/mgl/editor.h"
#include "midigenesis/mgl/replay.h"
#include "midigenesis/midi/smf.h"

using namespace mg;

#define AT_CHECK(x) do { if (!(x)) { std::printf("arp_minor_third_check: FAIL %s (line %d)\n", #x, __LINE__); return 1; } } while (0)

namespace {
gen::StrategyInput input(int tonic, const char* scale, bool chords, bool oldRule) {
    gen::StrategyInput in;
    in.ctx.key = KeySignature{tonic, scale};
    in.ctx.arpMajorThird = oldRule;
    if (chords)
        for (int bar = 0; bar < 4; ++bar) {
            ChordEvent e;
            e.start = in.ctx.barTick(bar);
            e.duration = in.ctx.barTick(bar + 1) - e.start;
            e.root = (tonic + 5) % 12;
            e.pitchClasses = {(tonic + 5) % 12, (tonic + 8) % 12, tonic % 12};
            in.ctx.chords.push_back(e);
        }
    in.role = TrackRole::Arpeggio;
    in.startBar = 0;
    in.bars = 4;
    in.low = 48;
    in.high = 84;
    return in;
}

std::vector<Note> play(const std::string& id, const gen::StrategyInput& in) {
    auto out = gen::GeneratorRegistry::builtin().run(id, in, RandomStream(7));
    return out.ok() ? out.value() : std::vector<Note>{};
}

std::set<int> pitchClasses(const std::vector<Note>& notes) {
    std::set<int> out;
    for (const auto& n : notes) out.insert(n.pitch % 12);
    return out;
}

std::string plan(const char* key, const char* harmony) {
    return std::string("MGL 1\nKEY ") + key + "\nSECTION A 4 BARS\n" + harmony + "TRACK ARP { ENGINE arp_up; ROLE ARPEGGIO; REGISTER C4..C6 }\n";
}

mgl::CompileResult build(const std::string& text, int rules) {
    auto loaded = mgl::loadPlanSource(text);
    if (!loaded.document) return {};
    mgl::CompileOptions o;
    o.soundRules = rules;
    return mgl::compile(*loaded.document, o);
}

std::string fileHash(const mgl::CompileResult& r) {
    return sha256Hex(midi::writeSmf(midi::compositionToSmf(*r.composition, midi::SmfExportVersion::V3)));
}

int notesNamed(const mgl::CompileResult& r) {
    int n = 0;
    for (const auto& d : r.diagnostics) n += d.code == "mgl.compile.sound_rules";
    return n;
}
}  // namespace

MG_TEST_MAIN(arp_minor_third_check) {
    const auto& reg = gen::GeneratorRegistry::builtin();
    int patterns = 0;
    for (const auto& pattern : gen::arpPatterns()) {
        const std::string id = "arp_" + pattern;
        ++patterns;
        AT_CHECK(reg.info(id).ok() && reg.info(id).value().version == 2);
        // 1
        const auto minor = play(id, input(9, "minor", false, false));
        AT_CHECK(!minor.empty());
        AT_CHECK((pitchClasses(minor) == std::set<int>{9, 0, 4}));
        AT_CHECK((pitchClasses(play(id, input(9, "minor", false, true))) == std::set<int>{9, 1, 4}));  // the old rule: C sharp
        // 2
        AT_CHECK(play(id, input(0, "major", false, false)) == play(id, input(0, "major", false, true)));
        AT_CHECK(play(id, input(9, "minor", true, false)) == play(id, input(9, "minor", true, true)));
    }
    AT_CHECK(patterns == 8);
    // 3
    gen::Context ctx;
    for (const auto& [scale, third] : {std::pair<const char*, int>{"major", 4}, {"minor", 3}, {"dorian", 3}, {"phrygian", 3}, {"locrian", 3},
                                       {"harmonic_minor", 3}, {"mixolydian", 4}, {"lydian", 4}, {"chromatic", 4}, {"unknown_scale", 4}}) {
        ctx.key.scale = scale;
        if (gen::arpFallbackThird(ctx) != third) {
            std::printf("arp_minor_third_check: FAIL %s has third %d\n", scale, gen::arpFallbackThird(ctx));
            return 1;
        }
    }
    // 4
    const std::string bare = plan("A_MINOR", "");
    const auto now = build(bare, 2), before = build(bare, 1);
    AT_CHECK(now.ok() && before.ok() && now.composition->tracks.size() == 1);
    AT_CHECK((pitchClasses(now.composition->tracks[0].notes) == std::set<int>{9, 0, 4}));
    AT_CHECK((pitchClasses(before.composition->tracks[0].notes) == std::set<int>{9, 1, 4}));
    AT_CHECK(now.composition->metadata.at(mgl::kSoundRulesMetadata) == "2" && notesNamed(now) == 1);
    AT_CHECK(!before.composition->metadata.count(mgl::kSoundRulesMetadata) && notesNamed(before) == 0);
    for (const std::string& text : {plan("C_MAJOR", ""), plan("A_MINOR", "HARMONY { i | iv | VI | V }\n")}) {
        const auto a = build(text, 2), b = build(text, 1);
        AT_CHECK(a.ok() && b.ok() && toJson(*a.composition).dump() == toJson(*b.composition).dump());
        AT_CHECK(!a.composition->metadata.count(mgl::kSoundRulesMetadata) && notesNamed(a) == 0);
    }
    // 5
    const auto declared = gen::EngineFamily::Declared;
    const auto old = mgl::replayPlan(bare, 1, gen::EngineMode::Default, declared, false, 0, false, 1);
    const auto current = mgl::replayPlan(bare, 1);
    AT_CHECK(old.ok() && old.smfSha256 == fileHash(before) && !old.soundRules2);
    AT_CHECK(current.ok() && current.smfSha256 == fileHash(now) && current.soundRules2);
    AT_CHECK(old.smfSha256 != current.smfSha256);
    // 6: a promoted lab preset that names version 1 is refused, and the message names the version in use (US2-4).
    gen::PromotedPreset preset;
    preset.candidate = "made-up";
    preset.strategy = "arp_up";
    preset.version = 1;
    preset.role = TrackRole::Arpeggio;
    preset.bars = 4;
    const auto refused = gen::reproducePreset(preset);
    AT_CHECK(!refused.ok() && refused.error().message.find("arp_up") != std::string::npos && refused.error().message.find("version 2") != std::string::npos);
    std::printf("arp_minor_third_check: OK\n");
    return 0;
}
