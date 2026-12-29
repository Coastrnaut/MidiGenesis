// Qt-free export assistant check (MG-524). It covers the plan, reuse of the MG-295 production export (byte identity),
// overwrite confirmation, untouched files outside the plan, staging clean-up and the audio previews.
// Links only mg_core and runs in every preset.
#include "mg_test_main.h"
#include "mg_temp_dir.h"
#include <chrono>
#include <cstdio>
#include <filesystem>
#include <set>
#include <string>

#include "midigenesis/export/audio.h"
#include "midigenesis/export/export_assistant.h"
#include "midigenesis/export/package.h"
#include "midigenesis/export/production_midi.h"
#include "midigenesis/midi/smf.h"

#define CHECK(x) do { if (!(x)) { std::fprintf(stderr, "CHECK failed: %s (%s:%d)\n", #x, __FILE__, __LINE__); return 1; } } while (0)

using namespace mg;
using namespace mg::exporter;
namespace fs = std::filesystem;

namespace {
Composition song() {
    Composition c;
    c.title = "Assist Song";
    c.timeMap.setTempo(0, 120);
    const char* names[] = {"Piano", "Bass", "Empty", "Muted lead"};
    for (int i = 0; i < 4; ++i) {
        Track t;
        t.id = c.allocateId();
        t.name = names[i];
        t.channel = i;
        if (i != 2)
            for (int n = 0; n < 4; ++n) t.notes.push_back({c.allocateId(), Tick(n) * 480, 400, 48 + 12 * (i % 2) + n, 90});
        t.muted = i == 3;
        c.tracks.push_back(t);
    }
    return c;
}
// A backend that always fails (T012: audio failure must not lose the MIDI files).
class FailingBackend : public SynthBackend {
public:
    std::string name() const override { return "failing"; }
    bool available(std::string*) const override { return true; }
    Result<audio::Buffer> render(const Composition&, const audio::RenderOptions&) const override {
        return Result<audio::Buffer>::fail("audio.test", "render refused by the test backend");
    }
};
std::vector<std::uint8_t> bytes(const fs::path& p) { return midi::readFileBytes(p.string()).value(); }
std::set<std::string> listRel(const fs::path& root) {
    std::set<std::string> out;
    for (const auto& e : fs::recursive_directory_iterator(root))
        if (e.is_regular_file()) out.insert(fs::relative(e.path(), root).generic_string());
    return out;
}
bool noStaging(const fs::path& parent) {
    for (const auto& e : fs::directory_iterator(parent))
        if (e.path().filename().string().find(".assistant-") != std::string::npos) return false;
    return true;
}
}  // namespace

MG_TEST_MAIN(export_assistant_core_check) {
    const fs::path base = fs::temp_directory_path() /
                          ("mg_export_assistant_" + std::to_string(std::chrono::steady_clock::now().time_since_epoch().count()));
    const mgtest::TempGuard tempGuard(base);  // chore C49: removed on every exit, MG_KEEP_TEMP=1 keeps it
    fs::create_directories(base / "a");
    fs::create_directories(base / "b");
    const Composition c = song();

    // Plan: song, stems (3 non-empty tracks; the muted one is included, the empty one is not), metadata; nothing written.
    AssistantChoice choice;
    auto plan = planAssistantExport(c, (base / "a").string(), choice);
    CHECK(plan.ok());
    CHECK(plan.value().name == "Assist Song");
    std::vector<std::string> rel;
    for (const auto& f : plan.value().files) rel.push_back(f.relative);
    CHECK((rel == std::vector<std::string>{"Assist Song.mid", "stems/01-Piano.mid", "stems/02-Bass.mid", "stems/04-Muted lead.mid",
                                           "stems.json", "daw_import_checklist.md"}));
    CHECK(plan.value().existing().empty());
    CHECK(!fs::exists(base / "a" / "Assist Song"));
    // Audio adds a song WAV and one WAV per stem.
    AssistantChoice withAudio = choice;
    withAudio.audioPreviews = true;
    auto planAudio = planAssistantExport(c, (base / "a").string(), withAudio);
    CHECK(planAudio.ok() && planAudio.value().files.size() == 6 + 4);
    CHECK(planAudio.value().files.back().relative == "audio/04-Muted lead.wav");
    CHECK(planAudio.value().files[6].relative == "audio/Assist Song.wav");

    // Refusals.
    AssistantChoice none;
    none.songMidi = none.trackMidi = none.stemMetadata = none.audioPreviews = false;
    CHECK(planAssistantExport(c, (base / "a").string(), none).error().code == "export.nothing");
    CHECK(planAssistantExport(c, (base / "missing").string(), choice).error().code == "production.no_parent");
    CHECK(planAssistantExport(Composition{}, (base / "a").string(), choice).error().code == "production.empty");

    // Run: byte-identical to the MG-295 production export of the same song and name.
    int asked = 0;
    auto confirmYes = [&](const std::vector<std::string>&) { ++asked; return true; };
    auto run = runAssistantExport(c, (base / "a").string(), withAudio, confirmYes);
    CHECK(run.ok());
    CHECK(asked == 0);  // nothing existed: no confirmation
    CHECK(run.value().written.size() == 10 && run.value().replaced.empty());
    CHECK(run.value().audioError.empty());
    ProductionOptions po;
    po.name = "Assist Song";
    // MG-1517 FR-004: the reference is `midi-export` without --articulations (its "none" map).
    po.articulation = builtinArticulationMap("none", c.timeMap.ppq()).take();
    auto prod = exportProductionMidi(c, (base / "b").string(), po);
    CHECK(prod.ok());
    for (const auto& f : prod.value().files) CHECK(bytes(base / "a" / "Assist Song" / f) == bytes(base / "b" / "Assist Song" / f));
    // Plan equals files written (SC-004); staging removed.
    std::set<std::string> planned;
    for (const auto& f : planAudio.value().files) planned.insert(f.relative);
    CHECK(listRel(base / "a" / "Assist Song") == planned);
    CHECK(noStaging(base / "a"));
    // Audio previews are valid 16-bit stereo WAV files with a duration.
    auto wav = audio::parseWav(bytes(base / "a" / "Assist Song" / "audio" / "Assist Song.wav"));
    CHECK(wav.ok());
    CHECK(wav.value().channels == 2 && wav.value().bitsPerSample == 16 && wav.value().frames > 0);

    // Overwrite: an unrelated file survives; a declined confirmation changes nothing and lists exactly the planned files.
    const fs::path dest = base / "a" / "Assist Song";
    { std::FILE* f = std::fopen((dest / "my notes.txt").string().c_str(), "wb"); std::fputs("keep me", f); std::fclose(f); }
    const auto songBefore = bytes(dest / "Assist Song.mid");
    std::vector<std::string> shown;
    auto decline = [&](const std::vector<std::string>& existing) { shown = existing; return false; };
    Composition edited = c;
    edited.tracks[0].notes[0].pitch = 72;
    auto declined = runAssistantExport(edited, (base / "a").string(), choice, decline);
    CHECK(declined.ok() && declined.value().cancelled && declined.value().written.empty());
    CHECK(shown.size() == 6);
    CHECK(bytes(dest / "Assist Song.mid") == songBefore);
    CHECK(noStaging(base / "a"));
    // Confirmed: exactly the planned files are replaced; the unrelated file and the audio previews (not selected) stay.
    const auto wavBefore = bytes(dest / "audio" / "Assist Song.wav");
    auto replaced = runAssistantExport(edited, (base / "a").string(), choice, confirmYes);
    CHECK(replaced.ok() && !replaced.value().cancelled);
    CHECK(replaced.value().replaced.size() == 6);
    CHECK(bytes(dest / "Assist Song.mid") != songBefore);
    CHECK(bytes(dest / "my notes.txt") == std::vector<std::uint8_t>({'k', 'e', 'e', 'p', ' ', 'm', 'e'}));
    CHECK(bytes(dest / "audio" / "Assist Song.wav") == wavBefore);
    CHECK(noStaging(base / "a"));
    // Only some items: track MIDI alone writes only the stems.
    AssistantChoice stemsOnly;
    stemsOnly.songMidi = false;
    stemsOnly.stemMetadata = false;
    stemsOnly.name = "Stems only";
    auto st = runAssistantExport(c, (base / "a").string(), stemsOnly, confirmYes);
    CHECK(st.ok());
    CHECK(listRel(base / "a" / "Stems only") == (std::set<std::string>{"stems/01-Piano.mid", "stems/02-Bass.mid", "stems/04-Muted lead.mid"}));

    // T013: the destination folder exists but holds none of the planned files: no confirmation.
    fs::create_directories(base / "a" / "Fresh");
    AssistantChoice fresh;
    fresh.name = "Fresh";
    int askedFresh = 0;
    auto freshRun = runAssistantExport(c, (base / "a").string(), fresh, [&](const std::vector<std::string>&) { ++askedFresh; return false; });
    CHECK(freshRun.ok() && !freshRun.value().cancelled && askedFresh == 0 && freshRun.value().written.size() == 6);
    // T012: an audio failure still writes the MIDI files and reports the error; nothing is left in staging.
    AssistantChoice failing = withAudio;
    failing.name = "Audio fails";
    FailingBackend bad;
    auto failed = runAssistantExport(c, (base / "a").string(), failing, confirmYes, &bad);
    CHECK(failed.ok());
    CHECK(!failed.value().audioError.empty());
    CHECK(fs::exists(base / "a" / "Audio fails" / "Audio fails.mid"));
    CHECK(!fs::exists(base / "a" / "Audio fails" / "audio"));
    CHECK(noStaging(base / "a"));

    // MG-3546 A1-FR-004: two instruments on one MIDI channel are said once, with both tracks; the plain song says nothing.
    CHECK(run.value().sharedChannels.empty());
    Composition mixed = c;
    mixed.title = "Mixed";
    mixed.tracks[1].channel = mixed.tracks[0].channel;
    mixed.tracks[1].program = mixed.tracks[0].program + 1;
    const auto said = runAssistantExport(mixed, (base / "a").string(), choice, confirmYes);
    CHECK(said.ok());
    CHECK(said.value().sharedChannels.rfind("2 tracks share a MIDI channel", 0) == 0);
    CHECK(said.value().sharedChannels.find("'Piano' and 'Bass' on channel 1") != std::string::npos);

    // MG-3555: clips of every section. The listed clip files are the written ones and equal to the production export's.
    Composition sectioned = c;
    sectioned.sections = {{"verse", "verse", 0, 1, 0.5, 0.5, false}, {"verse", "verse", 1, 1, 0.5, 0.5, false}};
    AssistantChoice clipsOnly;
    clipsOnly.songMidi = clipsOnly.trackMidi = clipsOnly.stemMetadata = false;
    clipsOnly.sectionClips = true;
    clipsOnly.name = "Clips";
    auto clipPlan = planAssistantExport(sectioned, (base / "a").string(), clipsOnly);
    CHECK(clipPlan.ok());
    std::set<std::string> clipFiles;
    for (const auto& f : clipPlan.value().files) {
        CHECK(f.kind == AssistantKind::SectionClip);
        clipFiles.insert(f.relative);
    }
    CHECK(clipFiles.count("clips/verse/01-Piano.mid") == 1 && clipFiles.count("clips/verse 2/01-Piano.mid") == 0);  // the notes end in bar 1
    auto clipRun = runAssistantExport(sectioned, (base / "a").string(), clipsOnly, confirmYes);
    CHECK(clipRun.ok());
    CHECK(listRel(base / "a" / "Clips") == clipFiles);  // clips alone: no stems.json
    ProductionOptions withClips;
    withClips.name = "Clips";
    withClips.clips = sectionClips(sectioned);
    fs::create_directories(base / "c");
    auto prodClips = exportProductionMidi(sectioned, (base / "c").string(), withClips);
    CHECK(prodClips.ok());
    for (const auto& f : clipFiles) CHECK(bytes(base / "a" / "Clips" / f) == bytes(base / "c" / "Clips" / f));
    // Again: the clip files of the earlier export are named for replacement.
    std::vector<std::string> again;
    auto clipAgain = runAssistantExport(sectioned, (base / "a").string(), clipsOnly, [&](const std::vector<std::string>& e) { again = e; return false; });
    CHECK(clipAgain.ok() && clipAgain.value().cancelled && std::set<std::string>(again.begin(), again.end()) == clipFiles);
    // Without the box the plan is as before; a song without sections cannot have clips.
    CHECK(planAssistantExport(sectioned, (base / "a").string(), choice).value().files.size() == 6);
    CHECK(planAssistantExport(c, (base / "a").string(), clipsOnly).error().code == "production.clip_range");

    std::error_code ec;
    fs::remove_all(base, ec);
    std::printf("export_assistant_check: OK\n");
    return 0;
}
