// MG-3482 (backlog.mg3482.ac01..ac02, part 1 of 2): one part of one section as a named MIDI clip (ac01: name, notes equal
// to the part after the shift, nothing else; unknown or ambiguous part and unknown section refused, nothing written) and an
// audition sound file beside it (ac02: length = lead-in + section + tail to the sample for two choices; silent lead-in;
// the part sounds; an empty part is silent; negative times refused). Original offline synthesizer only; files go to the
// system temp folder. Qt-free (mg_core only), offline, synthetic fixture. Usage: mg3482_part_clip_check ac01|ac02|pair_kept (MG-3922).
#include "mg_test_main.h"

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <filesystem>
#include <fstream>
#include <iterator>
#include <string>
#include <vector>

#include "midigenesis/core/platform.h"
#include "midigenesis/export/part_clip.h"
#include "midigenesis/midi/smf.h"

#define CHECK(x) do { if (!(x)) { std::fprintf(stderr, "CHECK failed: %s (%s:%d)\n", #x, __FILE__, __LINE__); return 1; } } while (0)

using namespace mg;
namespace fs = std::filesystem;

namespace {

constexpr Tick B = 1920;  // 4/4 at 480 per quarter; at 120 bpm a bar lasts 2 s

Composition song() {
    Composition c;
    c.title = "Night Drive";
    c.timeMap.setTempo(0, 120.0);
    for (int t = 0; t < 2; ++t) {
        Track tr;
        tr.id = c.allocateId();
        tr.name = t == 0 ? "bass" : "keys";
        tr.channel = t;
        for (int bar = 0; bar < 4; ++bar)
            for (int beat = 0; beat < 2; ++beat) {
                Note n;
                n.id = c.allocateId();
                n.start = bar * B + beat * 960;
                n.duration = 480 + 10 * beat;
                n.pitch = 36 + 24 * t + bar;
                n.velocity = 70 + bar;
                tr.notes.push_back(n);
            }
        c.tracks.push_back(tr);
    }
    Section verse;
    verse.label = "verse";
    verse.startBar = 0;
    verse.bars = 2;
    Section chorus = verse;
    chorus.label = "chorus";
    chorus.startBar = 2;
    c.sections = {verse, chorus};
    return c;
}

fs::path freshWork(const char* name) {
    const fs::path w = fs::temp_directory_path() / name;
    std::error_code ec;
    fs::remove_all(w, ec);
    fs::create_directories(w);
    return w;
}
std::vector<std::uint8_t> readBytes(const fs::path& p) {
    std::ifstream in(p, std::ios::binary);
    return std::vector<std::uint8_t>((std::istreambuf_iterator<char>(in)), std::istreambuf_iterator<char>());
}
bool same(const Note& a, const Note& b, Tick shift) {
    return a.start == b.start + shift && a.duration == b.duration && a.pitch == b.pitch && a.velocity == b.velocity;
}

int ac01() {
    const Composition c = song();
    exporter::PartClipRequest q;
    q.part = "bass";
    q.section = "chorus";
    auto clip = exporter::makePartClip(c, q);
    CHECK(clip.ok());
    const auto& p = clip.value();
    CHECK(p.name == "Night Drive - bass - chorus");
    CHECK(p.sectionStart == 2 * B && p.sectionEnd == 4 * B);
    // The clip's notes are the bass notes that start in bars 3-4, moved by the chorus start; nothing else.
    std::vector<Note> want;
    for (const auto& n : c.tracks[0].notes)
        if (n.start >= 2 * B && n.start < 4 * B) want.push_back(n);
    CHECK(want.size() == 4 && p.clip.tracks.size() == 1 && p.clip.tracks[0].notes.size() == want.size());
    for (std::size_t i = 0; i < want.size(); ++i) CHECK(same(want[i], p.clip.tracks[0].notes[i], 2 * B));
    CHECK(p.clip.tracks[0].notes.front().start == 0);
    // Written, read back: the same notes and the name as the sequence name.
    const fs::path w = freshWork("mg3482_ac01");
    auto files = exporter::writePartClip(p, w.string(), false);
    CHECK(files.ok() && fs::path(files.value().midi).filename() == "Night Drive - bass - chorus.mid" && fs::exists(files.value().wav));
    auto f = midi::readSmf(readBytes(files.value().midi));
    CHECK(f.ok());
    midi::ImportReport rep;
    auto back = midi::smfToComposition(f.value(), rep);
    CHECK(back.ok() && back.value().title == p.name);
    std::size_t notes = 0;
    for (const auto& t : back.value().tracks) {
        for (std::size_t i = 0; i < t.notes.size(); ++i) CHECK(same(want[i], t.notes[i], 2 * B));
        notes += t.notes.size();
    }
    CHECK(notes == want.size());
    // Planted contrasts: the keys part of the verse holds other notes; refusals write nothing.
    q.part = "keys";
    q.section = "verse";
    auto keys = exporter::makePartClip(c, q);
    CHECK(keys.ok() && keys.value().clip.tracks[0].notes.front().pitch == 60 && keys.value().clip.tracks[0].notes.size() == 4);
    q.part = "drums";
    auto noPart = exporter::makePartClip(c, q);
    CHECK(!noPart.ok() && noPart.error().code == "export.part_clip.part");
    Composition twice = c;
    twice.tracks[1].name = "bass";
    q.part = "bass";
    auto ambiguous = exporter::makePartClip(twice, q);
    CHECK(!ambiguous.ok() && ambiguous.error().code == "export.part_clip.part");
    q.section = "bridge";
    auto noSection = exporter::makePartClip(c, q);
    CHECK(!noSection.ok() && noSection.error().code == "export.part_clip.section");
    // FR-004: the refusals made nothing, so the folder still holds only the two files of the first clip.
    CHECK(std::distance(fs::directory_iterator(w), fs::directory_iterator{}) == 2);
    // By stable id and by start bar.
    exporter::PartClipRequest byId;
    byId.part = std::to_string(c.tracks[0].id);
    byId.startBar = 3;
    auto viaId = exporter::makePartClip(c, byId);
    CHECK(viaId.ok() && viaId.value().name == p.name);
    // T010: when the audition cannot be written (a folder already holds its name), the export fails and leaves no .mid.
    const fs::path blocked = freshWork("mg3482_ac01_blocked");
    fs::create_directories(blocked / "Night Drive - bass - chorus.wav");
    auto failed = exporter::writePartClip(p, blocked.string(), true);
    CHECK(!failed.ok() && failed.error().code == "export.part_clip.write");
    CHECK(!fs::exists(blocked / "Night Drive - bass - chorus.mid"));
    return 0;
}

int ac02() {
    const Composition c = song();
    exporter::PartClipRequest q;
    q.part = "bass";
    q.section = "chorus";  // two bars at 120 bpm: exactly 4 s
    q.leadInSeconds = 0.5;
    q.tailSeconds = 1.5;
    auto a = exporter::makePartClip(c, q);
    CHECK(a.ok());
    const auto& p = a.value();
    CHECK(std::abs(p.sectionSeconds - 4.0) < 1e-9);
    CHECK(p.audio.sampleRate == 44100 && p.audio.frames() == 6 * 44100 && p.leadInFrames == 22050);
    bool leadSilent = true, partSounds = false;
    for (std::size_t i = 0; i < p.leadInFrames * 2; ++i) leadSilent = leadSilent && p.audio.samples[i] == 0.0f;
    for (std::size_t i = p.leadInFrames * 2; i < p.audio.samples.size(); ++i) partSounds = partSounds || p.audio.samples[i] != 0.0f;
    CHECK(leadSilent && partSounds);
    // The written file has the same length.
    const fs::path w = freshWork("mg3482_ac02");
    auto files = exporter::writePartClip(p, w.string(), false);
    CHECK(files.ok());
    auto info = audio::parseWav(readBytes(files.value().wav));
    CHECK(info.ok() && info.value().frames == 6 * 44100 && info.value().sampleRate == 44100);
    // Another choice: no lead-in, no tail: exactly the section.
    q.leadInSeconds = 0;
    q.tailSeconds = 0;
    auto bare = exporter::makePartClip(c, q);
    CHECK(bare.ok() && bare.value().audio.frames() == 4 * 44100 && bare.value().leadInFrames == 0);
    // An empty part: silent, no notes.
    Composition empty = c;
    empty.tracks[0].notes.clear();
    q.tailSeconds = 1.0;
    auto quiet = exporter::makePartClip(empty, q);
    CHECK(quiet.ok() && quiet.value().clip.tracks[0].notes.empty() && quiet.value().audio.frames() == 5 * 44100);
    for (const float s : quiet.value().audio.samples) CHECK(s == 0.0f);
    // Negative times are refused.
    q.leadInSeconds = -0.1;
    auto bad = exporter::makePartClip(c, q);
    CHECK(!bad.ok() && bad.error().code == "export.part_clip.bad_time");
    q.leadInSeconds = 0;
    q.tailSeconds = -1;
    CHECK(!exporter::makePartClip(c, q).ok());
    return 0;
}

std::vector<std::string> namesIn(const fs::path& dir) {
    std::vector<std::string> out;
    for (const auto& e : fs::directory_iterator(dir)) out.push_back(e.path().filename().string());
    std::sort(out.begin(), out.end());
    return out;
}

// MG-3922: a second export of the same clip that fails at any step keeps the earlier pair, byte for byte.
int pairKept() {
    exporter::PartClipRequest q;
    q.part = "bass";
    q.section = "chorus";
    q.leadInSeconds = q.tailSeconds = 0;
    const Composition c = song();
    Composition changed = c;
    for (auto& n : changed.tracks[0].notes) n.pitch += 5;
    auto first = exporter::makePartClip(c, q), second = exporter::makePartClip(changed, q);
    CHECK(first.ok() && second.ok() && first.value().name == second.value().name);
    const fs::path w = freshWork("mg3922_pair_kept");
    auto files = exporter::writePartClip(first.value(), w.string(), false);
    CHECK(files.ok());
    const auto midi = readBytes(files.value().midi), wav = readBytes(files.value().wav);
    const auto pair = namesIn(w);
    CHECK(pair.size() == 2 && !midi.empty() && !wav.empty());
    const auto kept = [&] { return readBytes(files.value().midi) == midi && readBytes(files.value().wav) == wav && namesIn(w) == pair; };
    exporter::PartClipFaults faults;
    auto r = exporter::writePartClip(second.value(), w.string(), false);  // MG-4755: without a yes nothing is replaced
    CHECK(!r.ok() && r.error().code == "export.part_clip.exists" && r.error().message.find("--overwrite") != std::string::npos && kept());
    faults.wavWrite = true;  // the sound file can't be written
    r = exporter::writePartClip(second.value(), w.string(), true, faults);
    CHECK(!r.ok() && r.error().code == "export.part_clip.write" && r.error().message.find("no file was changed") != std::string::npos);
    CHECK(kept());
    faults = {};
    faults.wavReplace = true;  // the clip has its name already when the sound file can't take its own
    r = exporter::writePartClip(second.value(), w.string(), true, faults);
    CHECK(!r.ok() && r.error().code == "export.part_clip.write");
    CHECK(kept());
    if (platform::kWindows) {  // the real refusal: a write-protected sound file can't be replaced
        fs::permissions(files.value().wav, fs::perms::owner_write | fs::perms::group_write | fs::perms::others_write, fs::perm_options::remove);
        r = exporter::writePartClip(second.value(), w.string(), true);
        fs::permissions(files.value().wav, fs::perms::owner_write, fs::perm_options::add);
        CHECK(!r.ok() && kept());
    }
    faults = {};
    faults.midiLook = true;  // it can't be seen whether an earlier clip is there: that is not "none"
    r = exporter::writePartClip(second.value(), w.string(), true, faults);
    CHECK(!r.ok() && r.error().message.find("no file was changed") != std::string::npos && kept());
    // The earlier clip can't be put back either: it is kept beside the new one, and the message names it.
    faults = {};
    faults.wavReplace = faults.midiPutBack = true;
    r = exporter::writePartClip(second.value(), w.string(), true, faults);
    CHECK(!r.ok() && r.error().message.find(".mid.old-part") != std::string::npos);
    CHECK(readBytes(files.value().midi + ".old-part") == midi && readBytes(files.value().wav) == wav);
    // A later export replaces the pair and leaves that rescued copy alone.
    r = exporter::writePartClip(second.value(), w.string(), true);
    CHECK(r.ok() && readBytes(files.value().midi) != midi && readBytes(files.value().midi + ".old-part") == midi);
    CHECK(namesIn(w).size() == 3);
    CHECK(r.value().left.size() == 1 && r.value().left[0].find(".mid.old-part is an earlier clip") != std::string::npos);

    // MG-4755: without a yes, a file of that name that another program makes in that very moment stays, and nothing is left beside it.
    for (const bool simple : {false, true})
        for (const std::string suffix : {".mid", ".wav"}) {
            const fs::path at = freshWork("mg4755_no_gap");
            const fs::path theirs = at / (first.value().name + suffix);
            faults = {};
            faults.simpleDisk = simple;
            (suffix == ".mid" ? faults.beforeClip : faults.between) = [&] { std::ofstream(theirs, std::ios::binary) << "theirs"; };
            r = exporter::writePartClip(first.value(), at.string(), false, faults);
            CHECK(!r.ok() && r.error().code == "export.part_clip.exists" && r.error().message.find(theirs.filename().string()) != std::string::npos);
            CHECK(namesIn(at) == std::vector<std::string>{theirs.filename().string()} && fs::file_size(theirs) == 6);
            fs::remove(theirs);
            faults = {};
            faults.simpleDisk = simple;
            r = exporter::writePartClip(first.value(), at.string(), false, faults);
            CHECK(r.ok() && readBytes(r.value().midi) == midi && readBytes(r.value().wav) == wav && namesIn(at) == pair);
        }

    // The program ends after the clip took its name and before the sound file did: nothing of its own clears up.
    const fs::path cut = freshWork("mg3922_pair_cut");
    files = exporter::writePartClip(first.value(), cut.string(), false);
    CHECK(files.ok() && files.value().left.empty());
    faults = {};
    faults.between = [] { throw std::string("ended"); };
    bool ended = false;
    try {
        (void)exporter::writePartClip(second.value(), cut.string(), true, faults);
    } catch (const std::string&) {
        ended = true;
    }
    CHECK(ended && readBytes(files.value().midi) != midi && readBytes(files.value().wav) == wav);  // the mixed pair
    CHECK(readBytes(files.value().midi + ".old-part") == midi && fs::exists(files.value().wav + ".new-part"));  // nothing is lost
    // The next export makes the pair whole and says what is left; one that fails says it too.
    faults = {};
    faults.wavWrite = true;
    r = exporter::writePartClip(second.value(), cut.string(), true, faults);
    CHECK(!r.ok() && r.error().message.find(".mid.old-part is an earlier clip") != std::string::npos);
    r = exporter::writePartClip(second.value(), cut.string(), true);
    CHECK(r.ok() && r.value().left.size() == 2 && readBytes(r.value().midi) == readBytes(w / fs::path(r.value().midi).filename()) &&
          readBytes(r.value().wav) == readBytes(w / fs::path(r.value().wav).filename()));
    CHECK(readBytes(files.value().midi + ".old-part") == midi && namesIn(cut).size() == 4);
    return 0;
}

}  // namespace

MG_TEST_MAIN_ARGS(mg3482_part_clip_check, int argc, char** argv) {
    const std::string which = argc > 1 ? argv[1] : "";
    int rc = 2;
    if (which == "ac01") rc = ac01();
    else if (which == "ac02") rc = ac02();
    else if (which == "pair_kept") rc = pairKept();
    else std::fprintf(stderr, "usage: mg3482_part_clip_check ac01|ac02|pair_kept\n");
    if (rc == 0) std::printf("mg3482_part_clip_check %s: OK\n", which.c_str());
    return rc;
}
