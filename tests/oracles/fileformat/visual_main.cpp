// mg_oracle_visual: sample adapter and independent oracle for the visual interchange (MG-130), the audiovisual export
// (MG-131) and the visual feed timestamp alignment (MG-296). C++ port (MG-861, R6-286) of the reference oracles;
// written separately from the C++ exporter.
//   mg_oracle_visual fixture <visual_events.json>   validate a checked-in interchange fixture
//   mg_oracle_visual av <export_dir>                 validate an audiovisual export (manifest, WAV, MIDI, alignment)
//   mg_oracle_visual feed <package_dir>              re-derive every frame range and cue of visual_feed.json (zero tolerance)
// The adapter consumes the interchange the way a visualizer bridge would: it builds a 30 fps frame plan (section
// index, beat phase, energy) from the beat and section lists. It is a sample consumer only; it drives no visualizer
// or video encoder. Exit codes: 0 agreement, 1 failure or mismatch, 2 usage.
// Independence rule: standard library only; no product library, include directory, header or copied code.
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <filesystem>
#include <iostream>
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

const char* SCHEMA = "midigenesis.visual-events";
constexpr int FPS = 30;
constexpr double EPS = 1e-9;

struct Fail : std::runtime_error {
    std::string type;
    Fail(std::string t, const std::string& m) : std::runtime_error(m), type(std::move(t)) {}
};
void require(bool cond, const std::string& msg = "") {
    if (!cond) throw Fail("AssertionError", msg);
}
const JValue& at(const JValue& o, const std::string& k) {
    if (!o.has(k)) throw Fail("KeyError", "'" + k + "'");
    return o[k];
}
const JValue& idx(const JValue& a, std::size_t i) {
    if (a.kind != JValue::Kind::Array || i >= a.arr.size()) throw Fail("IndexError", "list index out of range");
    return a.arr[i];
}
double D(const JValue& v) {
    if (v.kind != JValue::Kind::Number && v.kind != JValue::Kind::Bool) throw Fail("TypeError", "unsupported operand type");
    return v.d();
}
I N(const JValue& v) { return static_cast<I>(D(v)); }
std::string R(const JValue& v);  // Python repr of a JSON value (dicts included)
std::string R(const JValue& v) {
    if (v.kind == JValue::Kind::Object) {
        std::string o = "{";
        for (std::size_t k = 0; k < v.obj.size(); ++k) {
            if (k) o += ", ";
            o += pyRepr(Py::str(v.obj[k].first)) + ": " + R(v.obj[k].second);
        }
        return o + "}";
    }
    if (v.kind == JValue::Kind::Array) {
        std::string o = "[";
        for (std::size_t k = 0; k < v.arr.size(); ++k) o += (k ? ", " : "") + R(v.arr[k]);
        return o + "]";
    }
    return pyRepr(fromJson(v));
}
bool eqJ(const JValue& a, const JValue& b) {
    if (a.kind == JValue::Kind::Object || b.kind == JValue::Kind::Object || a.kind == JValue::Kind::Array ||
        b.kind == JValue::Kind::Array)
        return R(a) == R(b);
    return pyEq(fromJson(a), fromJson(b));
}
std::string F(double v) { return pyRepr(Py::real(v)); }

I floorDiv(I a, I b) {
    I q = a / b, r = a % b;
    if (r != 0 && ((r < 0) != (b < 0))) --q;
    return q;
}

std::string readFileTyped(const fs::path& p) {
    try {
        return readFileBytes(p.string());
    } catch (const std::exception& e) {
        throw Fail("FileNotFoundError", e.what());
    }
}
JValue readJson(const fs::path& p) {
    std::string t = readFileTyped(p);
    try {
        return parseJson(t);
    } catch (const std::exception& e) {
        throw Fail("JSONDecodeError", e.what());
    }
}

// ---------------------------------------------------------------- adapter
void refuseCheck(const JValue& doc) {
    if (doc.kind != JValue::Kind::Object || !doc.has("schema") || doc["schema"].kind != JValue::Kind::String ||
        doc["schema"].str != SCHEMA)
        throw Fail("Refused", "unknown schema");
    if (!doc.has("version")) throw Fail("Refused", "unsupported version None");
    const JValue& v = doc["version"];
    if (!(v.kind == JValue::Kind::Number && v.isInt && v.num == 1)) throw Fail("Refused", "unsupported version " + R(v));
    for (const char* k : {"tempoMap", "meters", "beats", "sections", "tracks"})
        if (!doc.has(k) || doc[k].kind != JValue::Kind::Array) throw Fail("Refused", std::string("missing ") + k);
}

double tickToSeconds(const JValue& tempoMap, double ppq, I tick) {
    double secs = 0.0;
    I prevTick = 0, us = 500000;
    for (const JValue& t : tempoMap.arr) {
        I tt = N(at(t, "tick"));
        if (tt > tick) break;
        secs += static_cast<double>((tt - prevTick) * us) / ppq / 1e6;
        prevTick = tt;
        us = N(at(t, "microsPerQuarter"));
    }
    return secs + static_cast<double>((tick - prevTick) * us) / ppq / 1e6;
}

int checkTimes(const JValue& doc) {
    double ppq = D(at(doc, "ppq"));
    const JValue& tm = at(doc, "tempoMap");
    double dur = D(at(doc, "durationSeconds"));
    auto same = [&](const JValue& tick, const JValue& secs, const std::string& what) {
        double exp = tickToSeconds(tm, ppq, N(tick));
        require(std::fabs(exp - D(secs)) < 1e-6, what + ": tick " + R(tick) + " -> " + R(secs) + ", expected " + F(exp));
    };
    same(at(doc, "endTick"), at(doc, "durationSeconds"), "duration");
    double last = -1.0;
    const JValue& beats = at(doc, "beats");
    for (const JValue& b : beats.arr) {
        same(at(b, "tick"), at(b, "seconds"), "beat");
        require(D(b["seconds"]) > last, "beats not increasing");
        last = D(b["seconds"]);
        double e = D(at(b, "energy"));
        require(0.0 <= e && e <= 1.0, "energy out of range");
        require(pyEq(fromJson(at(b, "downbeat")), Py::boolean(pyEq(fromJson(at(b, "beatInBar")), Py::integer(0)))));
    }
    if (!beats.arr.empty()) {
        double m = -INFINITY;
        for (const JValue& b : beats.arr) m = std::max(m, D(b["energy"]));
        require(m == 0.0 || m == 1.0, "energy not normalized");
    }
    for (const JValue& s : at(doc, "sections").arr) {
        same(at(s, "startTick"), at(s, "startSeconds"), "section start");
        same(at(s, "endTick"), at(s, "endSeconds"), "section end");
        require(D(s["endSeconds"]) <= dur + EPS);
    }
    int onsets = 0;
    for (const JValue& t : at(doc, "tracks").arr)
        for (const JValue& o : at(t, "onsets").arr) {
            same(at(o, "tick"), at(o, "seconds"), "onset");
            double p = D(at(o, "pitch")), v = D(at(o, "velocity"));
            require(0 <= p && p <= 127 && 0 <= v && v <= 127);
            double s = D(o["seconds"]);
            require(-EPS <= s && s <= dur + EPS);
            ++onsets;
        }
    std::vector<double> raw(beats.arr.size(), 0.0);
    std::vector<I> ticks;
    for (const JValue& b : beats.arr) ticks.push_back(N(b["tick"]));
    for (const JValue& t : doc["tracks"].arr) {
        if (at(t, "muted").truthy()) continue;
        for (const JValue& o : t["onsets"].arr) {
            I ot = N(o["tick"]);
            long long found = -1;
            for (std::size_t k = 0; k < ticks.size(); ++k)
                if (ticks[k] <= ot) found = static_cast<long long>(k);
            if (found >= 0) raw[static_cast<std::size_t>(found)] += D(o["velocity"]) / 127.0;
        }
    }
    double m = 0.0;
    for (double r : raw) m = std::max(m, r);
    for (std::size_t k = 0; k < raw.size(); ++k) {
        double exp = m > 0 ? raw[k] / m : 0.0;
        const JValue& b = beats.arr[k];
        require(std::fabs(exp - D(b["energy"])) < 1e-9,
                "energy mismatch at beat " + R(at(b, "index")) + ": " + R(b["energy"]) + " vs " + F(exp));
    }
    return onsets;
}

// Frame plan (what a visualizer bridge would consume); returns frame count and the section index of the last frame.
std::pair<I, I> framePlan(const JValue& doc) {
    I frames = static_cast<I>(std::ceil(D(doc["durationSeconds"]) * FPS));
    const JValue& beats = doc["beats"];
    const JValue& sections = doc["sections"];
    std::size_t bi = 0, si = 0;
    for (I f = 0; f < frames; ++f) {
        double t = static_cast<double>(f) / FPS;
        while (bi + 1 < beats.arr.size() && D(at(beats.arr[bi + 1], "seconds")) <= t) ++bi;
        while (si + 1 < sections.arr.size() && D(at(sections.arr[si + 1], "startSeconds")) <= t) ++si;
    }
    return {frames < 0 ? 0 : frames, static_cast<I>(si)};
}

void checkFixture(const std::string& path) {
    JValue doc = readJson(path);
    refuseCheck(doc);
    int onsets = checkTimes(doc);
    auto [frames, lastSection] = framePlan(doc);
    require(frames > 0 && lastSection == static_cast<I>(doc["sections"].arr.size()) - 1, "frame plan does not reach last section");
    auto withMember = [&](const std::string& key, JValue value) {
        JValue copy = doc;
        bool set = false;
        for (auto& [k, v] : copy.obj)
            if (k == key) { v = value; set = true; }
        if (!set) copy.obj.emplace_back(key, value);
        return copy;
    };
    JValue v2; v2.kind = JValue::Kind::Number; v2.num = 2; v2.isInt = true;
    JValue v1s; v1s.kind = JValue::Kind::String; v1s.str = "1";
    JValue sx; sx.kind = JValue::Kind::String; sx.str = "x";
    for (const JValue& bad : {withMember("version", v2), withMember("version", v1s), withMember("schema", sx)}) {
        bool refused = false;
        try { refuseCheck(bad); } catch (const Fail& f) { refused = f.type == "Refused"; }
        require(refused, "adapter accepted an unsupported document");
    }
    std::cout << "fixture ok: v" << R(doc["version"]) << " beats=" << doc["beats"].arr.size() << " sections="
              << doc["sections"].arr.size() << " onsets=" << onsets << " frames@" << FPS << "=" << frames << "\n";
}

std::pair<int, std::vector<std::pair<I, I>>> smfTempos(const std::string& data) {
    SmfFile f;
    try {
        f = parseSmf(data);
    } catch (const SmfError& e) {
        throw Fail("ValueError", e.what());
    }
    std::vector<std::pair<I, I>> tempos;
    for (const auto& tr : f.tracks)
        for (const Event& e : tr)
            if (e.kind == EvKind::Meta && e.type == 0x51) {
                I v = 0;
                for (unsigned char c : e.data) v = (v << 8) | c;
                tempos.emplace_back(e.tick, v);
            }
    std::sort(tempos.begin(), tempos.end());
    tempos.erase(std::unique(tempos.begin(), tempos.end()), tempos.end());
    return {f.division, tempos};
}

void checkAv(const std::string& directory) {
    fs::path d(directory);
    JValue man = readJson(d / "av_manifest.json");
    require(pyEq(fromJson(at(man, "schema")), Py::str("midigenesis.av-manifest")) && pyEq(fromJson(at(man, "version")), Py::integer(1)));
    std::vector<std::string> expected;
    for (const auto& [f, h] : at(man, "files").obj) {
        require(eqJ(h, [&] { JValue s; s.kind = JValue::Kind::String; s.str = sha256Hex(readFileTyped(d / fs::path(f))); return s; }()),
                "hash mismatch " + f);
        expected.push_back(f);
    }
    std::vector<std::string> present;
    for (const auto& entry : fs::directory_iterator(d)) present.push_back(entry.path().filename().string());
    std::sort(present.begin(), present.end());
    expected.push_back("av_manifest.json");
    std::sort(expected.begin(), expected.end());
    if (present != expected) {
        std::vector<Py> items;
        for (const auto& p : present) items.push_back(Py::str(p));
        throw Fail("AssertionError", "unexpected files " + pyRepr(Py::list(items)));
    }
    const JValue& enc = at(at(man, "video"), "encoded");
    require(enc.kind == JValue::Kind::Bool && !enc.b);
    const JValue& integ = at(man, "integrations");
    require(pyEq(fromJson(at(integ, "visualcore")), Py::str("not_performed")) &&
            pyEq(fromJson(at(integ, "projectm")), Py::str("not_performed")));
    JValue doc = readJson(d / fs::path(at(at(man, "visual"), "file").s()));
    refuseCheck(doc);
    int onsets = checkTimes(doc);
    auto [div, tempos] = smfTempos(readFileTyped(d / fs::path(at(at(man, "midi"), "file").s())));
    require(pyEq(Py::integer(div), fromJson(doc["ppq"])), "ppq mismatch between MIDI and interchange");
    {
        bool same = tempos.size() == doc["tempoMap"].arr.size();
        for (std::size_t k = 0; same && k < tempos.size(); ++k) {
            const JValue& t = doc["tempoMap"].arr[k];
            same = pyEq(Py::integer(tempos[k].first), fromJson(at(t, "tick"))) &&
                   pyEq(Py::integer(tempos[k].second), fromJson(at(t, "microsPerQuarter")));
        }
        require(same, "tempo map differs from MIDI");
    }
    std::string wavBytes = readFileTyped(d / fs::path(at(at(man, "audio"), "file").s()));
    WaveModuleView w;
    try {
        w = waveModuleView(wavBytes);
    } catch (const std::exception& e) {
        throw Fail("Error", e.what());
    }
    const JValue& audio = man["audio"];
    require(pyEq(Py::integer(w.rate), fromJson(at(audio, "sampleRate"))) && w.channels == 2 && w.sampleWidth == 2 &&
            pyEq(Py::integer(w.frames), fromJson(at(audio, "frames"))));
    I rate = w.rate, frames = w.frames;
    std::size_t pcmEnd = std::min(wavBytes.size(), w.dataOffset + static_cast<std::size_t>(frames) * 4);
    std::string pcm = w.dataOffset < wavBytes.size() ? wavBytes.substr(w.dataOffset, pcmEnd - w.dataOffset) : std::string();
    require(static_cast<double>(frames) / static_cast<double>(rate) >= D(doc["durationSeconds"]), "audio shorter than composition");
    const JValue& align = at(man, "alignment");
    const JValue& pts = at(align, "points");
    for (const JValue& p : pts.arr) {
        double exp = tickToSeconds(doc["tempoMap"], D(doc["ppq"]), N(at(p, "tick")));
        require(std::fabs(exp - D(at(p, "seconds"))) < 1e-6, "alignment seconds " + R(p));
        require(pyEq(fromJson(at(p, "sample")), Py::integer(static_cast<I>(std::floor(D(p["seconds"]) * static_cast<double>(rate) + 0.5)))),
                "alignment sample " + R(p));
        I s = N(p["sample"]);
        require(0 <= s && s < frames);
    }
    {
        std::vector<Py> got, want;
        for (const JValue& p : pts.arr)
            if (pyEq(fromJson(at(p, "kind")), Py::str("section_start"))) got.push_back(fromJson(p["tick"]));
        for (const JValue& s : doc["sections"].arr) want.push_back(fromJson(at(s, "startTick")));
        require(pyEq(Py::list(got), Py::list(want)), "section starts missing from alignment");
    }
    std::vector<const JValue*> first;
    for (const JValue& p : pts.arr)
        if (pyEq(fromJson(p["kind"]), Py::str("first_onset"))) first.push_back(&p);
    bool anyAudible = false;
    I minAudible = 0;
    for (const JValue& t : doc["tracks"].arr) {
        if (at(t, "muted").truthy()) continue;
        for (const JValue& o : t["onsets"].arr) {
            I ot = N(o["tick"]);
            if (!anyAudible || ot < minAudible) minAudible = ot;
            anyAudible = true;
        }
    }
    if (anyAudible) {
        require(!first.empty() && N(at(*first[0], "tick")) == minAudible, "first onset wrong");
        I s0 = N(at(*first[0], "sample"));
        long long nz = -1;
        for (I i = 0; i < frames; ++i) {
            std::size_t off = static_cast<std::size_t>(i) * 4;
            bool zero = off + 4 <= pcm.size() && pcm[off] == 0 && pcm[off + 1] == 0 && pcm[off + 2] == 0 && pcm[off + 3] == 0;
            if (!zero) { nz = i; break; }
        }
        require(nz >= 0 && nz >= s0, "audio starts before declared onset (" + (nz >= 0 ? std::to_string(nz) : std::string("None")) +
                                         " < " + std::to_string(s0) + ")");
        require(nz - s0 <= floorDiv(rate, 100), "audio starts " + std::to_string(nz - s0) + " samples after declared onset");
        require(std::fabs(D(at(align, "firstNonSilentFrame")) - static_cast<double>(s0)) <= 1, "float-domain onset beyond 1 sample");
    }
    require(D(at(align, "maxErrorSamples")) <= D(at(align, "toleranceSamples")) && D(align["toleranceSamples"]) == 1);
    auto [planFrames, lastSection] = framePlan(doc);
    (void)lastSection;
    std::cout << "av ok: wav " << rate << " Hz " << frames << " frames, " << pts.arr.size() << " alignment points, onsets=" << onsets
              << ", frames@" << FPS << "=" << planFrames << "\n";
}

// ---------------------------------------------------------------- feed (MG-296 timestamp alignment)
int checkFeed(const std::string& pkgArg) {
    fs::path pkg(pkgArg);
    JValue feed = readJson(pkg / "visual_feed.json");
    JValue events = readJson(pkg / "visual_events.json");
    JValue manifest = readJson(pkg / "av_manifest.json");
    std::vector<std::string> bad;
    auto expect = [&](bool cond, const std::string& msg) { if (!cond) bad.push_back(msg); };
    expect(feed.has("schema") && pyEq(fromJson(feed["schema"]), Py::str("midigenesis.visual-feed")) && feed.has("version") &&
               pyEq(fromJson(feed["version"]), Py::integer(1)),
           "schema/version");
    const JValue& faudio = at(feed, "audio");
    std::string wavBytes = readFileTyped(pkg / fs::path(at(faudio, "file").s()));
    WavInfo w = readWavHeader(wavBytes);
    if (!w.hasFmt || !w.hasData) throw Fail("ValueError", "missing fmt or data chunk");
    if (w.blockAlign == 0) throw Fail("ZeroDivisionError", "integer division or modulo by zero");
    I rate = w.rate, channels = w.channels, bits = w.bits, samples = w.dataSize / w.blockAlign;
    I fps = N(at(feed, "fps"));
    expect(bits == 16, "wav bits");
    expect(pyEq(fromJson(at(faudio, "sampleRate")), Py::integer(rate)), "sampleRate vs WAV header");
    expect(pyEq(fromJson(at(faudio, "channels")), Py::integer(channels)), "channels vs WAV header");
    expect(pyEq(fromJson(at(faudio, "samples")), Py::integer(samples)), "samples vs WAV header");
    for (const std::string key : {"audio", "events"}) {
        std::string name = at(at(feed, key), "file").s();
        std::string h = sha256Hex(readFileTyped(pkg / fs::path(name)));
        expect(pyEq(fromJson(at(feed[key], "sha256")), Py::str(h)), key + " sha256");
        const JValue& files = at(manifest, "files");
        expect(files.has(name) && pyEq(fromJson(files[name]), Py::str(h)), name + " sha256 vs manifest");
    }
    auto start = [&](I f) { return floorDiv(f * rate, fps); };
    I frames = -floorDiv(-(samples * fps), rate);
    while (start(frames) < samples) ++frames;
    while (frames > 1 && start(frames - 1) >= samples) --frames;
    expect(pyEq(fromJson(at(feed, "frames")), Py::integer(frames)), "frames " + R(feed["frames"]) + " != " + std::to_string(frames));
    I covered = 0;
    for (I f = 0; f < frames; ++f) {
        I a = start(f), b = std::min(start(f + 1), samples);
        expect(a == covered && b > a, "frame " + std::to_string(f) + " range [" + std::to_string(a) + "," + std::to_string(b) + ")");
        covered = b;
    }
    expect(covered == samples, "frames do not cover the audio exactly");
    auto checkCue = [&](const std::string& kind, std::size_t i, const JValue& cue, const JValue& secondsJ) {
        double prod = D(secondsJ) * static_cast<double>(rate);
        I s = static_cast<I>(std::round(prod));  // round half away from zero of the exact double product
        s = std::min(std::max<I>(s, 0), samples - 1);
        I f = floorDiv((s + 1) * fps - 1, rate);
        std::string tag = kind + "[" + std::to_string(i) + "]";
        expect(pyEq(fromJson(at(cue, "sample")), Py::integer(s)), tag + " sample " + R(cue["sample"]) + " != " + std::to_string(s));
        expect(pyEq(fromJson(at(cue, "frame")), Py::integer(f)), tag + " frame " + R(cue["frame"]) + " != " + std::to_string(f));
        expect(start(f) <= s && s < start(f + 1), tag + " not inside its frame");
        expect(eqJ(at(cue, "seconds"), secondsJ), tag + " seconds");
    };
    const JValue& secs = at(events, "sections");
    const JValue& sCues = at(feed, "sectionCues");
    expect(sCues.arr.size() == secs.arr.size(), "section cue count");
    std::vector<const JValue*> points;
    for (const JValue& p : at(at(manifest, "alignment"), "points").arr)
        if (pyEq(fromJson(at(p, "kind")), Py::str("section_start"))) points.push_back(&at(p, "sample"));
    for (std::size_t i = 0; i < std::min(sCues.arr.size(), secs.arr.size()); ++i) {
        const JValue& cue = sCues.arr[i];
        const JValue& sec = secs.arr[i];
        checkCue("section", i, cue, at(sec, "startSeconds"));
        expect(eqJ(at(cue, "label"), at(sec, "label")) && pyEq(fromJson(at(cue, "presetSlot")), Py::integer(static_cast<I>(i))),
               "section[" + std::to_string(i) + "] label/slot");
        if (i < points.size())
            expect(eqJ(cue["sample"], *points[i]), "section[" + std::to_string(i) + "] sample vs av_manifest alignment point");
    }
    const JValue& beats = at(events, "beats");
    const JValue& bCues = at(feed, "beatCues");
    expect(bCues.arr.size() == beats.arr.size(), "beat cue count");
    for (std::size_t i = 0; i < std::min(bCues.arr.size(), beats.arr.size()); ++i) {
        const JValue& cue = bCues.arr[i];
        const JValue& b = beats.arr[i];
        checkCue("beat", i, cue, at(b, "seconds"));
        expect(eqJ(at(cue, "tick"), at(b, "tick")) && eqJ(at(cue, "energy"), at(b, "energy")) &&
                   eqJ(at(cue, "downbeat"), at(b, "downbeat")),
               "beat[" + std::to_string(i) + "] fields");
    }
    if (!bad.empty()) {
        for (std::size_t k = 0; k < bad.size() && k < 50; ++k) std::cout << "MISMATCH " << bad[k] << "\n";
        std::cout << "alignment FAILED: mismatches=" << bad.size() << "\n";
        return 1;
    }
    std::cout << "alignment ok: frames=" << frames << " section_cues=" << secs.arr.size() << " beat_cues=" << beats.arr.size()
              << " mismatches=0\n";
    return 0;
}

}  // namespace

int main(int argc, char** argv) {
    std::vector<std::string> args(argv + 1, argv + argc);
    if (args.size() != 2 || (args[0] != "fixture" && args[0] != "av" && args[0] != "feed")) {
        std::cout << "usage: mg_oracle_visual fixture <visual_events.json> | av <export_dir> | feed <package_dir>\n";
        return 2;
    }
    if (args[0] == "feed") {
        try {
            return checkFeed(args[1]);
        } catch (const Fail& e) {
            std::cout << "alignment FAILED: " << e.type << ": " << e.what() << "\n";
            return 1;
        } catch (const std::exception& e) {
            std::cout << "alignment FAILED: " << e.what() << "\n";
            return 1;
        }
    }
    try {
        if (args[0] == "fixture") checkFixture(args[1]);
        else checkAv(args[1]);
        return 0;
    } catch (const Fail& e) {
        std::cout << "FAIL: " << e.type << ": " << e.what() << "\n";
        return 1;
    } catch (const std::exception& e) {
        std::cout << "FAIL: Error: " << e.what() << "\n";
        return 1;
    }
}
