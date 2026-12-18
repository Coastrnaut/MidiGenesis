// MG-3522 Qt-free check: the SoundFont record beside a sound file (mock FluidSynth table, no FluidSynth, no SoundFont file).
// Covers SC-001..SC-004 of specs/3522-mg-3522-audio-export-soundfont-licence.
#include "mg_test_main.h"
#include "mg_temp_dir.h"

#include <algorithm>
#include <cstdio>
#include <filesystem>
#include <fstream>
#include <iterator>
#include <string>
#include <vector>

#include "fluid_mock.h"
#include "midigenesis/core/fs.h"
#include "midigenesis/core/json.h"
#include "midigenesis/core/project.h"
#include "midigenesis/export/export_assistant.h"
#include "midigenesis/export/fluidsynth.h"
#include "midigenesis/export/package.h"
#include "midigenesis/export/soundfont_record.h"

#define CHECK(x) do { if (!(x)) { std::fprintf(stderr, "CHECK failed: %s (%s:%d)\n", #x, __FILE__, __LINE__); return 1; } } while (0)

using namespace mg;
using namespace mg::exporter;
namespace fs = std::filesystem;

namespace {
std::vector<std::uint8_t> readAll(const fs::path& p) {
    std::ifstream f(p, std::ios::binary);
    return {std::istreambuf_iterator<char>(f), std::istreambuf_iterator<char>()};
}
std::string readText(const fs::path& p) {
    const auto b = readAll(p);
    return {b.begin(), b.end()};
}
std::string code(const Status& s) { return s ? std::string("ok") : s.error().code; }
}  // namespace

MG_TEST_MAIN(soundfont_record_check) {
    gen::ComposeRequest r;
    r.preset = "synthwave";
    r.form = "intro:2";
    r.seed = 5;
    auto song = gen::composeSong(r);
    CHECK(song.ok());
    const Composition& c = song.value();
    const mgtest::ScopedTempDir temp("mg-sfrec-");
    CHECK(temp.ok());
    const auto at = [&](const std::string& name) { return pathToUtf8(temp.path() / name); };
    const std::string sha(64, 'a');

    FluidSynthConfig cfg;
    cfg.libraryPath = "C:/x/libfluidsynth-3.dll";
    cfg.soundFontPath = "C:/private/folder/gm.sf2";
    cfg.soundFontLicence = "CC-BY 3.0, see the author's page";
    FluidSynthBackend fl(mgtest::mockApi(), cfg, sha);
    CHECK(fl.soundFont().has_value() && fl.soundFont()->name == "gm.sf2");

    // SC-001 + SC-004: renderWav writes the record; the WAV equals the backend's own render, encoded.
    mgtest::resetMock();
    auto rep = renderWav(c, at("song.wav"), {}, &fl);
    CHECK(rep.ok());
    const auto wav = readAll(temp.path() / "song.wav");
    mgtest::resetMock();
    auto direct = fl.render(c, {});
    CHECK(direct.ok());
    CHECK(wav == audio::encodeWav16(direct.value()));
    const std::string recText = readText(temp.path() / "song.wav.soundfont.json");
    auto rec = Json::parse(recText);
    CHECK(rec.ok());
    const Json& j = rec.value();
    CHECK(j["schema"].asString() == "midigenesis.soundfont_record/1");
    CHECK(j["soundfont"]["name"].asString() == "gm.sf2");
    CHECK(j["soundfont"]["sha256"].asString() == sha);
    CHECK(j["soundfont"]["licence"].asString() == cfg.soundFontLicence);
    CHECK(j["soundfont"]["licence_known"].asBool());
    CHECK(!j["soundfont"]["licence_truncated"].asBool());
    CHECK(j["sound_file"]["name"].asString() == "song.wav");
    CHECK(j["sound_file"]["sha256"].asString() == sha256Hex(wav));
    CHECK(j["sound_file"]["bytes"].asInt() == static_cast<std::int64_t>(wav.size()));
    CHECK(j["renderer"].asString() == rep.value().instrumentSet);
    // FR-005: no folder of the render or the SoundFont, no time stamp.
    CHECK(recText.find("private") == std::string::npos && recText.find(pathToUtf8(temp.path().filename())) == std::string::npos);
    CHECK(recText.back() == '\n');

    // Determinism: an equal render gives a byte-identical record.
    mgtest::resetMock();
    CHECK(renderWav(c, at("again.wav"), {}, &fl).ok());
    CHECK(readAll(temp.path() / "again.wav") == wav);
    std::string again = readText(temp.path() / "again.wav.soundfont.json");
    const auto swap = again.find("again.wav");
    CHECK(swap != std::string::npos);
    again.replace(swap, 9, "song.wav");
    CHECK(again == recText);

    // SC-002: the record finds its own sound and a wrong pair.
    CHECK(code(checkSoundFontRecord(recText, wav)) == "ok");
    auto changed = wav;
    changed[changed.size() / 2] ^= 1;
    CHECK(code(checkSoundFontRecord(recText, changed)) == "soundfont_record.mismatch");
    CHECK(checkSoundFontRecord(recText, changed).error().message.find(sha256Hex(changed)) != std::string::npos);
    auto longer = wav;
    longer.push_back(0);
    CHECK(code(checkSoundFontRecord(recText, longer)) == "soundfont_record.mismatch");
    CHECK(code(checkSoundFontRecord("not json", wav)) == "soundfont_record.invalid");
    CHECK(code(checkSoundFontRecord("{\"schema\":\"other/1\"}", wav)) == "soundfont_record.invalid");
    CHECK(code(checkSoundFontRecord("{\"schema\":\"midigenesis.soundfont_record/1\",\"sound_file\":{\"bytes\":3}}", wav)) ==
          "soundfont_record.invalid");

    // FR-004: empty or blank licence -> unknown; over 64 KiB -> cut on a character boundary.
    const std::vector<std::uint8_t> tiny = {1, 2, 3};
    for (const char* blank : {"", "  \t\n"}) {
        auto u = Json::parse(soundFontRecordText({"x.sf2", sha, blank}, "r", "t.wav", tiny));
        CHECK(u.ok() && u.value()["soundfont"]["licence"].asString() == "unknown" && !u.value()["soundfont"]["licence_known"].asBool());
    }
    std::string big(kSoundFontLicenceMaxBytes - 1, 'a');
    big += "\xC3\xA9 tail";  // a two-byte character across the limit
    auto cut = Json::parse(soundFontRecordText({"x.sf2", sha, big}, "r", "t.wav", tiny));
    CHECK(cut.ok() && cut.value()["soundfont"]["licence_truncated"].asBool());
    CHECK(cut.value()["soundfont"]["licence"].asString().size() == kSoundFontLicenceMaxBytes - 1);
    const std::string quoted = "line one\n\"quoted\" \xC3\xA9";
    auto q = Json::parse(soundFontRecordText({"x.sf2", sha, quoted}, "r", "t.wav", tiny));
    CHECK(q.ok() && q.value()["soundfont"]["licence"].asString() == quoted);

    // A backend built without a licence reports unknown in the written record.
    FluidSynthConfig noLic = cfg;
    noLic.soundFontLicence.clear();
    FluidSynthBackend flNoLic(mgtest::mockApi(), noLic, sha);
    mgtest::resetMock();
    CHECK(renderWav(c, at("nolic.wav"), {}, &flNoLic).ok());
    auto nl = Json::parse(readText(temp.path() / "nolic.wav.soundfont.json"));
    CHECK(nl.ok() && nl.value()["soundfont"]["licence"].asString() == "unknown");

    // SC-003: oscillator renders write no record; the WAV is the oscillator render, encoded.
    OscillatorBackend osc;
    CHECK(!osc.soundFont().has_value());
    CHECK(renderWav(c, at("osc.wav")).ok());
    CHECK(renderWav(c, at("osc2.wav"), {}, &osc).ok());
    CHECK(!fs::exists(temp.path() / "osc.wav.soundfont.json") && !fs::exists(temp.path() / "osc2.wav.soundfont.json"));
    CHECK(readAll(temp.path() / "osc.wav") == audio::encodeWav16(audio::render(c, {}).value()));

    // FR-002: a bundle with the SoundFont backend lists the record; an oscillator bundle has none.
    BundleOptions bo;
    bo.includeVariations = false;
    bo.includeMusicXml = false;
    bo.audioBackend = &fl;
    mgtest::resetMock();
    auto bundle = exportBundle(c, nullptr, pathToUtf8(temp.path()), "with-sf", bo);
    CHECK(bundle.ok());
    const fs::path bdir = pathFromUtf8(bundle.value().directory);
    const auto bwav = readAll(bdir / "preview.wav");
    const std::string brec = readText(bdir / "preview.wav.soundfont.json");
    CHECK(code(checkSoundFontRecord(brec, bwav)) == "ok");
    auto man = Json::parse(readText(bdir / "manifest.json"));
    CHECK(man.ok() && man.value()["files"].contains("preview.wav.soundfont.json"));
    BundleOptions plain = bo;
    plain.audioBackend = nullptr;
    auto oscBundle = exportBundle(c, nullptr, pathToUtf8(temp.path()), "plain", plain);
    CHECK(oscBundle.ok());
    const fs::path pdir = pathFromUtf8(oscBundle.value().directory);
    CHECK(fs::exists(pdir / "preview.wav") && !fs::exists(pdir / "preview.wav.soundfont.json"));
    auto pman = Json::parse(readText(pdir / "manifest.json"));
    CHECK(pman.ok() && !pman.value()["files"].contains("preview.wav.soundfont.json"));
    for (const auto& f : oscBundle.value().files) CHECK(f.find(".soundfont.json") == std::string::npos);

    // MG-3701 (export assistant previews). US1: with a SoundFont source each preview is followed by its record in the
    // plan, before anything is written; the run writes every record and each one names its own preview.
    {
        const fs::path parent = temp.path() / "assistant";
        fs::create_directories(parent);
        AssistantChoice ch;
        ch.audioPreviews = true;
        ch.name = "Assist";
        auto bare = planAssistantExport(c, pathToUtf8(parent), ch);
        auto withSf = planAssistantExport(c, pathToUtf8(parent), ch, &fl);
        CHECK(bare.ok() && withSf.ok());
        std::vector<std::string> previews;
        for (const auto& f : bare.value().files)
            if (f.kind == AssistantKind::AudioPreview) previews.push_back(f.relative);
        CHECK(previews.size() >= 2);
        CHECK(withSf.value().files.size() == bare.value().files.size() + previews.size());
        std::size_t records = 0;
        const auto& wf = withSf.value().files;
        for (std::size_t i = 0; i < wf.size(); ++i) {
            if (wf[i].kind != AssistantKind::SoundFontRecord) continue;
            ++records;
            CHECK(i > 0 && wf[i - 1].kind == AssistantKind::AudioPreview && wf[i].relative == wf[i - 1].relative + ".soundfont.json");
        }
        CHECK(records == previews.size());
        CHECK(!fs::exists(parent / "Assist"));  // planning writes nothing

        // US2: an oscillator source, or no previews, plans exactly the backend-less files.
        OscillatorBackend oscB;
        auto oscPlan = planAssistantExport(c, pathToUtf8(parent), ch, &oscB);
        CHECK(oscPlan.ok() && oscPlan.value().files.size() == bare.value().files.size());
        for (std::size_t i = 0; i < bare.value().files.size(); ++i) CHECK(oscPlan.value().files[i].relative == bare.value().files[i].relative);
        AssistantChoice noAudio = ch;
        noAudio.audioPreviews = false;
        auto na = planAssistantExport(c, pathToUtf8(parent), noAudio, &fl);
        auto naBare = planAssistantExport(c, pathToUtf8(parent), noAudio);
        CHECK(na.ok() && naBare.ok() && na.value().files.size() == naBare.value().files.size());
        for (const auto& f : na.value().files) CHECK(f.kind != AssistantKind::SoundFontRecord);

        // FR-006: a plan shown without the SoundFont source is not the run's plan: refused, nothing written.
        const auto yes = [](const std::vector<std::string>&) { return true; };
        auto stale = runAssistantExport(c, pathToUtf8(parent), ch, yes, &fl, &bare.value());
        CHECK(!stale.ok() && stale.error().code == "export.target_changed");
        CHECK(!fs::exists(parent / "Assist"));

        // SC-001: the run writes every preview and its record; each record passes the check against its own preview.
        mgtest::resetMock();
        auto run = runAssistantExport(c, pathToUtf8(parent), ch, yes, &fl, &withSf.value());
        CHECK(run.ok() && run.value().audioError.empty());
        const fs::path dest = parent / "Assist";
        for (const auto& rel : previews) {
            const auto pwav = readAll(dest / pathFromUtf8(rel));
            const std::string prec = readText(dest / pathFromUtf8(rel + ".soundfont.json"));
            CHECK(!pwav.empty() && code(checkSoundFontRecord(prec, pwav)) == "ok");
            auto rj = Json::parse(prec);
            CHECK(rj.ok() && rj.value()["sound_file"]["name"].asString() == pathToUtf8(pathFromUtf8(rel).filename()));
            CHECK(rj.value()["soundfont"]["licence"].asString() == cfg.soundFontLicence);
            CHECK(prec.find(pathToUtf8(temp.path().filename())) == std::string::npos);  // no folder path
            CHECK(std::find(run.value().written.begin(), run.value().written.end(), rel + ".soundfont.json") != run.value().written.end());
        }
        CHECK(run.value().written.size() == wf.size() && run.value().replaced.empty());

        // US3 / SC-003: a record beside the wrong preview fails with soundfont_record.mismatch.
        const std::string songRec = readText(dest / pathFromUtf8(previews[0] + ".soundfont.json"));
        const auto otherWav = readAll(dest / pathFromUtf8(previews[1]));
        CHECK(code(checkSoundFontRecord(songRec, otherWav)) == "soundfont_record.mismatch");
        {
            std::ofstream planted(dest / pathFromUtf8(previews[1] + ".soundfont.json"), std::ios::binary | std::ios::trunc);
            planted << songRec;
        }
        CHECK(code(checkSoundFontRecord(readText(dest / pathFromUtf8(previews[1] + ".soundfont.json")), otherWav)) == "soundfont_record.mismatch");

        // FR-002: a second run marks the records as existing and replaces them only after the confirmation.
        auto replan = planAssistantExport(c, pathToUtf8(parent), ch, &fl);
        CHECK(replan.ok());
        int asked = 0;
        std::size_t existingRecords = 0;
        auto rerun = runAssistantExport(c, pathToUtf8(parent), ch, [&](const std::vector<std::string>& ex) {
            ++asked;
            for (const auto& e : ex) existingRecords += e.find(".soundfont.json") != std::string::npos;
            return true;
        }, &fl, &replan.value());
        CHECK(rerun.ok() && asked == 1 && existingRecords == previews.size());
        CHECK(code(checkSoundFontRecord(readText(dest / pathFromUtf8(previews[1] + ".soundfont.json")), readAll(dest / pathFromUtf8(previews[1])))) == "ok");

        // US2: an oscillator assistant run writes no record.
        const fs::path oscParent = temp.path() / "assistant-osc";
        fs::create_directories(oscParent);
        auto oscRun = runAssistantExport(c, pathToUtf8(oscParent), ch, yes, &oscB);
        CHECK(oscRun.ok());
        for (const auto& w : oscRun.value().written) CHECK(w.find(".soundfont.json") == std::string::npos);

        // Every file under a folder, '/'-separated relative paths (temporary files would show up here).
        const auto filesUnder = [](const fs::path& root) {
            std::vector<std::string> out;
            std::error_code e;
            for (auto it = fs::recursive_directory_iterator(root, e); !e && it != fs::recursive_directory_iterator(); it.increment(e))
                if (it->is_regular_file()) out.push_back(pathToUtf8(fs::relative(it->path(), root)));
            for (auto& f : out) std::replace(f.begin(), f.end(), '\\', '/');
            return out;
        };

        // FR-005: the preview render fails. The error names the preview; no preview and no record is written, the
        // MIDI files are, and nothing else (no temporary or staging file) is left.
        const fs::path failParent = temp.path() / "assistant-render-fail";
        fs::create_directories(failParent);
        mgtest::resetMock();
        mgtest::mockState().failSynth = true;
        auto failRun = runAssistantExport(c, pathToUtf8(failParent), ch, yes, &fl);
        mgtest::resetMock();
        CHECK(failRun.ok() && failRun.value().audioError.rfind(previews[0] + ": ", 0) == 0);
        for (const auto& w : failRun.value().written) CHECK(w.rfind("audio/", 0) != 0);
        CHECK(!fs::exists(failParent / "Assist" / "audio"));
        std::size_t midi = 0;
        for (const auto& f : wf) midi += f.kind != AssistantKind::AudioPreview && f.kind != AssistantKind::SoundFontRecord;
        CHECK(filesUnder(failParent / "Assist").size() == midi);
        CHECK(filesUnder(failParent).size() == midi);  // the staging folder is gone

        // Edge case: the record cannot be written (a folder sits at its path). The export stops with export.io naming
        // the record and the write error; the preview this run created is removed again, so no preview is left
        // without its record, and no temporary file stays.
        const fs::path wfParent = temp.path() / "assistant-record-fail";
        const fs::path blocked = wfParent / "Assist" / pathFromUtf8(previews[0] + ".soundfont.json");
        fs::create_directories(blocked);
        auto wfPlan = planAssistantExport(c, pathToUtf8(wfParent), ch, &fl);
        CHECK(wfPlan.ok() && wfPlan.value().existing() == std::vector<std::string>{previews[0] + ".soundfont.json"});
        mgtest::resetMock();
        auto wfRun = runAssistantExport(c, pathToUtf8(wfParent), ch, yes, &fl, &wfPlan.value());
        CHECK(!wfRun.ok() && wfRun.error().code == "export.io");
        CHECK(wfRun.error().message.find(previews[0] + ".soundfont.json") != std::string::npos);
        CHECK(wfRun.error().message.find("was removed") != std::string::npos);
        CHECK(!fs::exists(wfParent / "Assist" / pathFromUtf8(previews[0])));
        CHECK(fs::is_directory(blocked));  // the planted folder is not touched
        for (const auto& f : filesUnder(wfParent)) CHECK(f.rfind("Assist/audio/", 0) != 0 && f.rfind(".", 0) != 0);
        CHECK(filesUnder(wfParent).size() == midi);
    }

    std::printf("soundfont_record_check: OK\n");
    return 0;
}
