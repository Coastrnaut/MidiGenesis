// MG-3522 Qt-free check: the SoundFont record beside a sound file (mock FluidSynth table, no FluidSynth, no SoundFont file).
// Covers SC-001..SC-004 of specs/3522-mg-3522-audio-export-soundfont-licence.
#include "mg_test_main.h"
#include "mg_temp_dir.h"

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

    std::printf("soundfont_record_check: OK\n");
    return 0;
}
