// MG-897 core.r6_engine_family: the four E44 engine families (contract
// docs/lab/engineering/rounds/round6/contracts/engine-families.md), on development songs only (never an R6-004 song,
// E44 output or out/r6-holdout; no metric is computed).
//   T1 the derived table: familyEngine() for every role and family equals the contract's rows (contrast: first
//      candidate, and the second when the declared engine is the first); primary/alternate equal fallbackChain [0]/[1];
//      every named engine is registered and enabled; a role without a candidate stays declared;
//   T2 names: declared|primary|alternate|contrast round-trip; any other name is refused;
//   T3 declared equals no option (byte-identical SMF and identical diagnostics) on every development song and seed;
//   T4 each family gives a realisation distinct from the others for every development song and seed, byte-identical
//      on repeat;
//   T5 counts: declared substitutes nothing; for every family engine_cells = substituted + kept_declared, the
//      authored (theme/phrase) cell count is the same for all families, and the theme/phrase notes are identical
//      across families (authored material untouched).
// Usage: r6_engine_family_check <development songs dir>
#include "mg_test_main.h"

#include <algorithm>
#include <cstdio>
#include <filesystem>
#include <fstream>
#include <map>
#include <optional>
#include <sstream>
#include <string>
#include <tuple>
#include <vector>

#include "midigenesis/core/project.h"
#include "midigenesis/generators/engine_limits.h"
#include "midigenesis/generators/math.h"
#include "midigenesis/midi/smf.h"
#include "midigenesis/mgl/compiler.h"
#include "midigenesis/mgl/editor.h"

namespace {
using namespace mg;
namespace fs = std::filesystem;
using gen::EngineFamily;

int failures = 0;
void fail(const std::string& what) {
    if (failures < 80) std::printf("FAIL %s\n", what.c_str());
    ++failures;
}
#define EXPECT(cond, what) do { if (!(cond)) fail(what); } while (0)

std::string readFile(const fs::path& p) {
    std::ifstream in(p, std::ios::binary);
    std::ostringstream s;
    s << in.rdbuf();
    return s.str();
}

constexpr EngineFamily kFamilies[] = {EngineFamily::Declared, EngineFamily::Primary, EngineFamily::Alternate, EngineFamily::Contrast};

// The contract's derived table: role -> primary, alternate, contrast first, contrast second ("" = stays declared).
struct Row { TrackRole role; const char* primary; const char* alternate; const char* contrast1; const char* contrast2; };
const Row kTable[] = {
    {TrackRole::Drums, "drums_rock", "drums_four_on_floor", "drums_ambient_pulse", "drums_breakbeat"},
    {TrackRole::Percussion, "drums_rock", "drums_four_on_floor", "clave_son", "pc_breakbeat_variation"},
    {TrackRole::Bass, "bass_root_fifth", "tresillo_bass", "af_ground_bass", "bass_arpeggiated"},
    {TrackRole::Lead, "contour_arch", "chord_tone_weighted", "additive_meter_riff", "additive_process"},
    {TrackRole::Winds, "contour_arch", "chord_tone_weighted", "ii_wind_breath", "ii_wind_runs"},
    {TrackRole::Brass, "comp_block", "chord_tone_weighted", "ii_brass_call_response", "ii_brass_chorale"},
    {TrackRole::Guitar, "comp_block", "chord_tone_weighted", "ii_guitar_voicing", "ii_picked_guitar"},
    {TrackRole::Other, "contour_arch", "chord_tone_weighted", "", ""},
    {TrackRole::Piano, "comp_block", "arp_up", "at_broken_contrary", "at_ostinato_development"},
    {TrackRole::Chords, "comp_block", "arp_up", "at_broken_contrary", "at_ostinato_development"},
    {TrackRole::Pad, "pad_voice_led", "drone_fifths", "ambient_texture", "ca_rule90_texture"},
    {TrackRole::Strings, "pad_voice_led", "drone_fifths", "cnf_augmentation_canon", "cnf_delayed_canon"},
    {TrackRole::Arpeggio, "arp_up", "arp_down", "arp_converge", "arp_diverge"},
};

std::string orDeclared(const std::optional<std::string>& v) { return v ? *v : std::string(); }

void checkTable() {
    const auto& reg = gen::GeneratorRegistry::builtin();
    const std::string none = "no_such_declared_engine";
    for (const auto& r : kTable) {
        const std::string role = roleName(r.role);
        EXPECT(orDeclared(gen::familyEngine(reg, EngineFamily::Declared, r.role, none)).empty(), role + ": declared keeps the plan's engine");
        EXPECT(orDeclared(gen::familyEngine(reg, EngineFamily::Primary, r.role, none)) == r.primary, role + ": primary");
        EXPECT(orDeclared(gen::familyEngine(reg, EngineFamily::Alternate, r.role, none)) == r.alternate, role + ": alternate");
        EXPECT(orDeclared(gen::familyEngine(reg, EngineFamily::Contrast, r.role, none)) == r.contrast1,
               role + ": contrast first candidate (got '" + orDeclared(gen::familyEngine(reg, EngineFamily::Contrast, r.role, none)) + "')");
        if (*r.contrast1)
            EXPECT(orDeclared(gen::familyEngine(reg, EngineFamily::Contrast, r.role, r.contrast1)) == r.contrast2,
                   role + ": contrast when the declared engine is the first candidate");
        // A pick equal to the declared engine keeps the cell declared.
        EXPECT(!gen::familyEngine(reg, EngineFamily::Primary, r.role, r.primary), role + ": primary equal to the declared engine stays declared");
        const auto& chain = gen::fallbackChain(r.role);
        EXPECT(chain.size() >= 2 && chain[0] == r.primary && chain[1] == r.alternate, role + ": primary/alternate equal fallbackChain [0]/[1]");
        for (const char* e : {r.primary, r.alternate, r.contrast1, r.contrast2})
            if (*e) EXPECT(reg.contains(e) && reg.enabled(e), role + ": " + e + " registered and enabled");
    }
}

void checkNames() {
    for (auto f : kFamilies) EXPECT(gen::engineFamilyFromName(gen::engineFamilyName(f)) == f, "name round-trip " + gen::engineFamilyName(f));
    for (const char* bad : {"", "Declared", "default", "contrast ", "nope"}) EXPECT(!gen::engineFamilyFromName(bad), std::string("refused name '") + bad + "'");
    EXPECT(std::string(gen::kEngineFamilyValues) == "declared|primary|alternate|contrast", "value list");
}

struct Compiled {
    bool ok = false;
    std::string smfSha;
    std::vector<std::string> diags;
    mgl::FamilyCounts counts;
    std::vector<std::tuple<std::string, Tick, Tick, int>> authored;  // (track path, start, duration, pitch) of theme/phrase notes
};

Compiled compileWith(const std::string& source, std::uint64_t seed, std::optional<EngineFamily> family) {
    Compiled r;
    auto loaded = mgl::loadPlanSource(source);
    if (!loaded.document) return r;
    mgl::CompileOptions o;
    o.seed = seed;
    if (family) o.engineFamily = *family;
    auto c = mgl::compile(*loaded.document, o);
    for (const auto& d : c.diagnostics) r.diags.push_back(d.code + "|" + d.message);
    if (!c.composition) return r;
    r.counts = c.familyCounts;
    std::map<StableId, const Note*> byId;
    for (const auto& t : c.composition->tracks)
        for (const auto& n : t.notes) byId[n.id] = &n;
    for (const auto& e : c.sourceMap.entries)
        if (e.origin.rfind("theme:", 0) == 0 || e.origin.rfind("phrase:", 0) == 0)
            for (StableId id : e.noteIds)
                if (auto it = byId.find(id); it != byId.end())
                    r.authored.emplace_back(e.scorePath, it->second->start, it->second->duration, it->second->pitch);
    std::sort(r.authored.begin(), r.authored.end());
    r.smfSha = sha256Hex(midi::writeSmf(midi::compositionToSmf(*c.composition, midi::SmfExportVersion::V3)));
    r.ok = true;
    return r;
}

}  // namespace

MG_TEST_MAIN_ARGS(r6_engine_family_check, int argc, char** argv) {
    if (argc < 2) {
        std::printf("usage: r6_engine_family_check <development songs dir>\n");
        return 2;
    }
    checkTable();
    checkNames();
    std::vector<fs::path> songs;
    for (const auto& e : fs::directory_iterator(argv[1]))
        if (e.path().extension() == ".mgl") songs.push_back(e.path());
    std::sort(songs.begin(), songs.end());
    EXPECT(songs.size() >= 3, "at least 3 development songs");
    int compiles = 0, substituted = 0;
    for (const auto& s : songs) {
        const std::string src = readFile(s);
        for (std::uint64_t seed : {20261203ull, 20261204ull}) {
            const std::string what = s.filename().string() + " seed " + std::to_string(seed);
            const Compiled none = compileWith(src, seed, std::nullopt);
            ++compiles;
            EXPECT(none.ok, what + ": compiles");
            if (!none.ok) continue;
            std::map<std::string, std::string> shas;
            for (auto f : kFamilies) {
                const std::string fw = what + " " + gen::engineFamilyName(f);
                const Compiled a = compileWith(src, seed, f), b = compileWith(src, seed, f);
                compiles += 2;
                EXPECT(a.ok && b.ok, fw + ": compiles");
                if (!a.ok || !b.ok) continue;
                EXPECT(a.smfSha == b.smfSha, fw + ": byte-identical on repeat");
                EXPECT(a.counts.engineCells == none.counts.engineCells && a.counts.authoredCells == none.counts.authoredCells,
                       fw + ": same engine and authored cell counts as no option");
                EXPECT(a.authored == none.authored, fw + ": theme and phrase notes identical to no option");
                if (f == EngineFamily::Declared) {
                    EXPECT(a.smfSha == none.smfSha && a.diags == none.diags, fw + ": declared equals no option (bytes and diagnostics)");
                    EXPECT(a.counts.substituted == 0 && a.counts.keptDeclared == 0, fw + ": declared substitutes nothing");
                } else {
                    EXPECT(a.counts.engineCells == a.counts.substituted + a.counts.keptDeclared, fw + ": engine cells = substituted + kept declared");
                    EXPECT(a.counts.substituted > 0, fw + ": at least one cell substituted");
                    substituted += static_cast<int>(a.counts.substituted);
                }
                for (const auto& [name, sha] : shas) EXPECT(sha != a.smfSha, fw + ": distinct from " + name);
                shas[gen::engineFamilyName(f)] = a.smfSha;
            }
        }
    }
    if (failures) {
        std::printf("r6_engine_family_check: %d failure(s)\n", failures);
        return 1;
    }
    std::printf("r6_engine_family_check: OK (%d compiles, %zu development songs, %d substituted cells, 13 roles x 4 families)\n", compiles,
                songs.size(), substituted);
    return 0;
}
