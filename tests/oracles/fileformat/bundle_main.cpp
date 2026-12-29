// mg_oracle_bundle: independent oracle for exported production bundles (MG-100, MG-101, MG-103, MG-104).
// C++ port (MG-861, R6-286) of the reference bundle oracle: verifies manifest hashes, MIDI format, tempo, track
// synchronization, note lifecycle and the WAV preview with the independent SMF reader (smf.h) and RIFF reader (wav.h).
//   mg_oracle_bundle BUNDLE_DIR
// "bundle oracle OK: T tracks, N notes, B.BB BPM, wav S.SSSs" (exit 0); "bundle oracle FAILED: <reason>" (exit 1); usage 2.
// Independence rule: standard library only; no product library, include directory, header or copied code.
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <filesystem>
#include <iostream>
#include <map>
#include <set>
#include <stdexcept>
#include <string>
#include <vector>

#include "../metric_family/json.h"
#include "pyval.h"
#include "sha256.h"
#include "smf.h"
#include "wav.h"

using namespace oracle;
namespace fs = std::filesystem;
using I = std::int64_t;

namespace {

void require(bool cond, const std::string& msg) {
    if (!cond) throw std::runtime_error(msg);
}
const JValue& at(const JValue& o, const std::string& k) {
    if (!o.has(k)) throw std::runtime_error("KeyError: '" + k + "'");
    return o[k];
}

struct TrackStats {
    std::vector<std::pair<I, I>> tempo;  // (tick, us per quarter)
    I on = 0, off = 0, stuck = 0;
    bool hasEot = false;
    I eot = 0;
};

std::vector<TrackStats> stats(const SmfFile& f) {
    std::vector<TrackStats> out;
    for (const auto& tr : f.tracks) {
        TrackStats s;
        std::map<std::pair<int, int>, I> open;
        for (const Event& e : tr) {
            if (e.kind == EvKind::Meta && e.type == 0x51) {
                I v = 0;
                for (unsigned char c : e.data) v = (v << 8) | c;
                s.tempo.emplace_back(e.tick, v);
            }
            if (e.kind == EvKind::Meta && e.type == 0x2F) { s.hasEot = true; s.eot = e.tick; }
            if (e.kind == EvKind::NoteOn) { ++s.on; open[{e.ch, e.key}] += 1; }
            if (e.kind == EvKind::NoteOff) { ++s.off; open[{e.ch, e.key}] -= 1; }
        }
        for (const auto& [k, v] : open)
            if (v > 0) s.stuck += v;
        out.push_back(std::move(s));
    }
    return out;
}

std::string fmt(const char* f, double v) {
    char buf[64];
    std::snprintf(buf, sizeof buf, f, v);
    return buf;
}

int run(const std::string& bundle) {
    fs::path b(bundle);
    JValue manifest = parseJson(readFileBytes((b / "manifest.json").string()));
    for (const auto& [f, h] : at(manifest, "files").obj)
        require(h.kind == JValue::Kind::String && sha256Hex(readFileBytes((b / fs::path(f)).string())) == h.str, "hash mismatch " + f);
    SmfFile song = parseSmf(readFileBytes((b / "full_composition.mid").string()));
    std::vector<TrackStats> tracks = stats(song);
    require(song.format == 1, "not type 1");
    require(pyEq(Py::integer(song.division), fromJson(at(manifest, "ppq"))), "division mismatch");
    require(!tracks.empty(), "list index out of range");
    const auto& tempo = tracks[0].tempo;
    require(!tempo.empty() && tempo[0].first == 0, "missing initial tempo");
    double bpm = 60000000.0 / static_cast<double>(tempo[0].second);
    require(std::fabs(bpm - at(manifest, "tempoBpm").d()) < 0.01, "tempo " + pyRepr(Py::real(bpm)));
    std::set<I> ends;
    bool noneEnd = false;
    for (const auto& t : tracks) {
        if (t.hasEot) ends.insert(t.eot);
        else noneEnd = true;
    }
    if (ends.size() + (noneEnd ? 1 : 0) != 1) {
        std::string s = "{";
        bool firstItem = true;
        for (I e : ends) { s += (firstItem ? "" : ", ") + std::to_string(e); firstItem = false; }
        if (noneEnd) s += firstItem ? "None" : ", None";
        throw std::runtime_error("tracks not synchronized: " + s + "}");
    }
    I total = 0;
    for (std::size_t i = 0; i < tracks.size(); ++i) {
        require(tracks[i].on == tracks[i].off, "track " + std::to_string(i) + " on/off mismatch");
        require(tracks[i].stuck == 0, "track " + std::to_string(i) + " stuck notes");
        total += tracks[i].on;
    }
    require(pyEq(Py::integer(total), fromJson(at(manifest, "noteCount"))), "note count mismatch");
    std::vector<fs::path> perTrack;
    if (fs::is_directory(b / "tracks"))
        for (const auto& entry : fs::directory_iterator(b / "tracks"))
            if (entry.is_regular_file() && entry.path().extension() == ".mid") perTrack.push_back(entry.path());
    std::sort(perTrack.begin(), perTrack.end());
    for (const auto& f : perTrack) {
        SmfFile t = parseSmf(readFileBytes(f.string()));
        auto st = stats(t);
        require(!st.empty() && !st[0].tempo.empty(), "list index out of range");
        require(t.format == 1 && t.division == song.division && st[0].tempo[0].second == tempo[0].second,
                "per-track file " + f.filename().string() + " not synchronized");
        // MG-101 FR-001: the whole tempo map and the metres, and the part's notes at the song's ticks (not only the first tempo).
        require(st[0].tempo == tempo && meterList(t.tracks[0]) == meterList(song.tracks[0]),
                "per-track file " + f.filename().string() + " has another tempo map than the song");
        for (std::size_t i = 1; i < t.tracks.size(); ++i) {
            const auto part = noteSpans(t.tracks[i]);
            require(std::any_of(song.tracks.begin(), song.tracks.end(), [&](const auto& s) { return noteSpans(s) == part; }),
                    "per-track file " + f.filename().string() + " has notes at other places than the song");
        }
    }
    WaveModuleView w = waveModuleView(readFileBytes((b / "preview.wav").string()));
    const JValue& audio = at(manifest, "audio");
    require(w.sampleWidth == 2 && w.channels == 2 && pyEq(Py::integer(w.rate), fromJson(at(audio, "sampleRate"))), "");
    double secs = static_cast<double>(w.frames) / static_cast<double>(w.rate);
    require(std::fabs(secs - at(audio, "seconds").d()) < 0.001, "wav duration " + pyRepr(Py::real(secs)));
    std::cout << "bundle oracle OK: " << tracks.size() << " tracks, " << pyRepr(fromJson(manifest["noteCount"])) << " notes, "
              << fmt("%.2f", bpm) << " BPM, wav " << fmt("%.3f", secs) << "s\n";
    return 0;
}

}  // namespace

int main(int argc, char** argv) {
    if (argc != 2) {
        std::cout << "usage: mg_oracle_bundle BUNDLE_DIR\n";
        return 2;
    }
    try {
        return run(argv[1]);
    } catch (const std::exception& e) {
        std::cout << "bundle oracle FAILED: " << e.what() << "\n";
        return 1;
    }
}
