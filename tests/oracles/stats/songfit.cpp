// Independent song-fit oracle (MG-863, R6-287; former MG-623 Python oracle). Standard C++20 only.
// Reference: the research lab's melody-chord fit definition (docs/lab/songs/fit.py, read here as a specification and
// reimplemented, never run): for each pitched non-drum track of a compiled project, share of note time on chord tones,
// share of strong-beat onsets (beats 1 and 3 in 4/4, beat 1 otherwise) on chord tones, share of note time inside the
// key scale (rounded to 3 decimals) and the pitch range. The product's `analyze` report must agree within 0.02 (range,
// note count and role exactly); single-melody songs must agree at song level too; a 160-bar probe without sections
// must report song.section_contrast known with confidence > 0.
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <map>
#include <optional>
#include <set>
#include <sstream>

#include "pyfmt.h"
#include "stats.h"

namespace fs = std::filesystem;

namespace oracle {

namespace {

constexpr double TOL = 0.02;

struct TrackFit {
    std::string name;
    JValue role;  // string or null
    long long notes = 0;
    std::optional<double> chordToneTime;
    std::optional<double> strongBeatChordTones;
    std::optional<double> inScaleTime;
    long long lo = 127;
    long long hi = 0;
};

std::string readText(const std::string& path) {
    std::ifstream f(path, std::ios::binary);
    if (!f) throw InputError("cannot read " + path);
    std::ostringstream ss;
    ss << f.rdbuf();
    return ss.str();
}

std::vector<std::string> labSongs(const Options& o) {
    if (o.lab.empty()) throw InputError("song-fit needs --lab <dir>");
    std::vector<std::string> names;
    if (!o.only.empty()) {
        if (!fs::exists(fs::path(o.lab) / (o.only + ".mgl"))) throw InputError("no lab song " + o.only + ".mgl in " + o.lab);
        names.push_back(o.only);
        return names;
    }
    std::vector<std::string> files;
    for (const auto& e : fs::directory_iterator(o.lab)) {
        if (e.is_regular_file() && e.path().extension() == ".mgl") files.push_back(e.path().generic_string());
    }
    std::sort(files.begin(), files.end());
    if (files.size() < 8)
        throw InputError("expected the eight lab songs in " + o.lab + ", found " + std::to_string(files.size()));
    for (const std::string& f : files) names.push_back(fs::path(f).stem().string());
    return names;
}

std::string songPath(const Options& o, const std::string& name) { return (fs::path(o.lab) / (name + ".mgl")).generic_string(); }
std::string workPath(const Options& o, const std::string& file) { return (fs::path(o.work) / file).generic_string(); }

// The lab reference fit of one compiled project (the .mgproj body after its header line).
std::vector<TrackFit> referenceFit(const std::string& projPath) {
    std::string text = readText(projPath);
    const auto nl = text.find('\n');
    if (nl == std::string::npos) throw InputError("project without header line: " + projPath);
    JValue p;
    try {
        p = parseJson(text.substr(nl + 1));
    } catch (const std::exception& e) {
        throw InputError("cannot parse " + projPath + ": " + e.what());
    }
    const JValue& time = p["time"];
    const long long ppq = time["ppq"].i();
    long long num = 4;
    long long den = 4;
    if (time.has("meters") && time["meters"].kind == JValue::Kind::Array && !time["meters"].arr.empty()) {
        const JValue& meter = time["meters"].arr[0];
        if (meter.kind == JValue::Kind::Object) {
            num = meter.has("numerator") ? meter["numerator"].i() : 4;
            den = meter.has("denominator") ? meter["denominator"].i() : 4;
        }
    }
    const long long bar = ppq * 4 * num / den;
    struct Chord {
        long long start;
        long long duration;
        std::set<long long> pcs;
    };
    std::vector<Chord> chords;
    for (const JValue& c : p["chords"].arr) {
        Chord ch{c["start"].i(), c["duration"].i(), {}};
        for (const JValue& x : c["pitchClasses"].arr) ch.pcs.insert(x.i());
        chords.push_back(ch);
    }
    std::stable_sort(chords.begin(), chords.end(), [](const Chord& a, const Chord& b) { return a.start < b.start; });
    long long tonic = 0;
    std::string mode = "major";
    if (p.has("key") && p["key"].kind == JValue::Kind::Object) {
        const JValue& key = p["key"];
        if (key.has("tonic")) tonic = key["tonic"].i();
        if (key.has("mode")) mode = key["mode"].kind == JValue::Kind::String ? key["mode"].s() : show(key["mode"]);
        else if (key.has("scale")) mode = key["scale"].kind == JValue::Kind::String ? key["scale"].s() : show(key["scale"]);
    }
    std::transform(mode.begin(), mode.end(), mode.begin(), [](unsigned char c) { return static_cast<char>(std::tolower(c)); });
    static const std::map<std::string, std::vector<int>> MODES = {
        {"major", {0, 2, 4, 5, 7, 9, 11}},  {"minor", {0, 2, 3, 5, 7, 8, 10}},    {"dorian", {0, 2, 3, 5, 7, 9, 10}},
        {"mixolydian", {0, 2, 4, 5, 7, 9, 10}}, {"phrygian", {0, 1, 3, 5, 7, 8, 10}}, {"lydian", {0, 2, 4, 6, 7, 9, 11}}};
    const auto it = MODES.find(mode);
    std::set<long long> scale;
    for (int i : (it == MODES.end() ? MODES.at("major") : it->second)) scale.insert(((tonic + i) % 12 + 12) % 12);
    auto chordAt = [&](long long t) -> const Chord* {
        const Chord* cur = nullptr;
        for (const Chord& c : chords) {
            if (c.start <= t && t < c.start + c.duration) cur = &c;
        }
        return cur;
    };
    std::vector<TrackFit> out;
    for (const JValue& t : p["tracks"].arr) {
        const bool drum = t.has("role") && t["role"].kind == JValue::Kind::String && (t["role"].s() == "drums" || t["role"].s() == "percussion");
        const bool ch9 = t.has("channel") && t["channel"].kind == JValue::Kind::Number && t["channel"].d() == 9.0;
        if (drum || ch9 || t["notes"].arr.empty()) continue;
        TrackFit f;
        f.name = t["name"].s();
        f.role = t.has("role") ? t["role"] : JValue{};
        f.notes = static_cast<long long>(t["notes"].arr.size());
        double tot = 0.0;
        double on = 0.0;
        double sc = 0.0;
        long long strong = 0;
        long long strongOn = 0;
        for (const JValue& n : t["notes"].arr) {
            const long long start = n[1].i();
            const long long dur = n[2].i();
            const long long pitch = n[3].i();
            f.lo = std::min(f.lo, pitch);
            f.hi = std::max(f.hi, pitch);
            const Chord* c = chordAt(start);
            const bool ct = c != nullptr && c->pcs.count(((pitch % 12) + 12) % 12) > 0;
            tot += static_cast<double>(dur);
            on += ct ? static_cast<double>(dur) : 0.0;
            sc += scale.count(((pitch % 12) + 12) % 12) ? static_cast<double>(dur) : 0.0;
            const long long pos = ((start % bar) + bar) % bar;
            if (pos == 0 || (num == 4 && pos == 2 * ppq)) {
                ++strong;
                strongOn += ct ? 1 : 0;
            }
        }
        f.chordToneTime = pyRound(on / tot, 3);
        if (strong) f.strongBeatChordTones = pyRound(static_cast<double>(strongOn) / static_cast<double>(strong), 3);
        f.inScaleTime = pyRound(sc / tot, 3);
        auto same = std::find_if(out.begin(), out.end(), [&](const TrackFit& x) { return x.name == f.name; });
        if (same != out.end()) *same = f;  // a later track of the same name replaces the earlier one (dict semantics)
        else out.push_back(f);
    }
    return out;
}

std::optional<double> fitValue(const TrackFit& f, const std::string& key) {
    if (key == "chord_tone_time") return f.chordToneTime;
    if (key == "strong_beat_chord_tones") return f.strongBeatChordTones;
    return f.inScaleTime;
}

std::string pyBool(bool b) { return b ? "True" : "False"; }

std::string jsonText(const JValue& v) { return v.kind == JValue::Kind::String ? v.s() : show(v); }

}  // namespace

std::vector<Step> planSongFit(const Options& o) {
    std::vector<Step> steps;
    for (const std::string& name : labSongs(o)) {
        steps.push_back({"-", {"mgl", "compile", songPath(o, name), "--seed", "1", "--out", workPath(o, name + ".mid"), "--project",
                               workPath(o, name + ".mgproj")}});
        steps.push_back({name + ".analyze.json", {"analyze", workPath(o, name + ".mgproj")}});
    }
    if (o.only.empty()) {
        steps.push_back({"probe.generate.txt", {"generate", "--prompt", "lofi hip hop", "--seed", "1", "--out", workPath(o, "probe.mid"),
                                                "--project", workPath(o, "probe.mgproj")}});
        steps.push_back({"probe.mid.analyze.json", {"analyze", workPath(o, "probe.mid")}});
        steps.push_back({"probe.mgproj.analyze.json", {"analyze", workPath(o, "probe.mgproj")}});
    }
    return steps;
}

int checkSongFit(const Options& o) {
    std::vector<std::string> failures;
    double worst = 0.0;
    long long compared = 0;
    char line[1024];
    for (const std::string& name : labSongs(o)) {
        const std::vector<TrackFit> ref = referenceFit(workPath(o, name + ".mgproj"));
        JValue got = readOutput(o.work, name + ".analyze.json");
        JValue* fitList = member(got, "melodyChordFit");
        if (!fitList) throw InputError(name + ".analyze.json has no melodyChordFit");
        std::map<std::string, JValue*> per;
        for (JValue& t : fitList->arr) {
            const std::string track = t["track"].s();
            applyPerturbs(o, name + "/" + track, t);
            per[track] = &t;
        }
        std::set<std::string> refNames;
        for (const TrackFit& f : ref) refNames.insert(f.name);
        std::set<std::string> perNames;
        for (const auto& kv : per) perNames.insert(kv.first);
        if (refNames != perNames) {
            std::string a;
            std::string b;
            for (const auto& s : perNames) a += (a.empty() ? "'" : ", '") + s + "'";
            for (const auto& s : refNames) b += (b.empty() ? "'" : ", '") + s + "'";
            failures.push_back(name + ": track sets differ product=[" + a + "] fit.py=[" + b + "]");
            continue;
        }
        std::map<std::string, const TrackFit*> refBy;
        for (const TrackFit& r : ref) {
            refBy[r.name] = &r;
            const JValue& p = *per[r.name];
            for (const char* key : {"chord_tone_time", "strong_beat_chord_tones", "in_scale_time"}) {
                const std::optional<double> rv = fitValue(r, key);
                const JValue& pj = p[key];
                if (!rv.has_value() != pj.isNull()) {
                    failures.push_back(name + "/" + r.name + "/" + key + ": fit.py=" + pyReprOpt(rv) + " product=" + show(pj));
                    continue;
                }
                if (!rv) continue;
                const double pv = pj.d();
                const double d = std::fabs(*rv - pv);
                worst = std::max(worst, d);
                ++compared;
                std::snprintf(line, sizeof line, "%s %s %s fit.py=%.3f product=%.6f delta=%.4f", padRight(name, 26).c_str(),
                              padRight(r.name, 12).c_str(), padRight(key, 24).c_str(), *rv, pv, d);
                std::cout << line << "\n";
                if (d > TOL) {
                    std::snprintf(line, sizeof line, "%s/%s/%s: |%.6f - %s| = %.4f > %s", name.c_str(), r.name.c_str(), key, pv,
                                  pyRepr(*rv).c_str(), d, pyRepr(TOL).c_str());
                    failures.push_back(line);
                }
            }
            const JValue& pr = p["range"];
            const bool rangeOk = pr.kind == JValue::Kind::Array && pr.arr.size() == 2 && pr.arr[0].d() == static_cast<double>(r.lo) &&
                                 pr.arr[1].d() == static_cast<double>(r.hi);
            const bool roleOk = (r.role.isNull() && p["role"].isNull()) ||
                                (r.role.kind == JValue::Kind::String && p["role"].kind == JValue::Kind::String && r.role.s() == p["role"].s());
            if (!rangeOk || p["notes"].d() != static_cast<double>(r.notes) || !roleOk) {
                failures.push_back(name + "/" + r.name + ": range/notes/role fit.py=[" + std::to_string(r.lo) + ", " + std::to_string(r.hi) +
                                   "]," + std::to_string(r.notes) + "," + jsonText(r.role) + " product=" + show(pr) + "," + show(p["notes"]) +
                                   "," + jsonText(p["role"]));
            }
        }
        std::vector<std::string> melody;
        for (const JValue& t : got["melodySource"]["tracks"].arr) melody.push_back(t.s());
        const JValue& sm = got["songMetrics"];
        const std::pair<const char*, const char*> pairs[] = {{"song.melody_chord_tone_time", "chord_tone_time"},
                                                             {"song.melody_strong_beat_chord_tones", "strong_beat_chord_tones"},
                                                             {"song.melody_in_scale_time", "in_scale_time"}};
        for (const auto& [midId, key] : pairs) {
            const JValue& m = sm[midId];
            if (melody.size() == 1) {
                if (!refBy.count(melody[0])) throw InputError(name + ": melody track " + melody[0] + " has no fit reference");
                const std::optional<double> rv = fitValue(*refBy[melody[0]], key);
                if (!rv) {
                    if (!m["unknown"].truthy()) failures.push_back(name + "/" + midId + ": fit.py has no value but the product reports " + show(m["value"]));
                } else {
                    const double d = std::fabs(*rv - m["value"].d());
                    worst = std::max(worst, d);
                    ++compared;
                    std::snprintf(line, sizeof line, "%s %s %s fit.py[%s]=%.3f product=%.6f delta=%.4f", padRight(name, 26).c_str(),
                                  padRight("(song)", 12).c_str(), padRight(midId, 36).c_str(), melody[0].c_str(), *rv, m["value"].d(), d);
                    std::cout << line << "\n";
                    if (m["unknown"].truthy() || d > TOL)
                        failures.push_back(name + "/" + midId + ": product=" + show(m["value"]) + " unknown=" + pyBool(m["unknown"].truthy()) +
                                           " fit.py=" + pyRepr(*rv));
                }
            } else {
                double num = 0.0;
                long long den = 0;
                for (const std::string& t : melody) {
                    if (!refBy.count(t)) continue;
                    const std::optional<double> v = fitValue(*refBy[t], key);
                    if (!v) continue;
                    num += *v * static_cast<double>(refBy[t]->notes);
                    den += refBy[t]->notes;
                }
                const double w = num / static_cast<double>(std::max<long long>(1, den));
                std::snprintf(line, sizeof line,
                              "%s %s %s product=%.6f fit.py note-weighted mean=%.3f delta=%.4f (logged only: %zu melody tracks)",
                              padRight(name, 26).c_str(), padRight("(song)", 12).c_str(), padRight(midId, 36).c_str(), m["value"].d(), w,
                              std::fabs(w - m["value"].d()), melody.size());
                std::cout << line << "\n";
            }
        }
        for (const char* sid : {"song.hook_recurrence", "song.hook_distinctiveness", "song.melody_fit_section_min", "song.section_contrast",
                                "song.energy_curve_fit"}) {
            const JValue& m = sm[sid];
            std::snprintf(line, sizeof line, "%s %s %s value=%.4f confidence=%.3f unknown=%s ", padRight(name, 26).c_str(),
                          padRight("(song)", 12).c_str(), padRight(sid, 36).c_str(), m["value"].d(), m["confidence"].d(),
                          pyBool(m["unknown"].truthy()).c_str());
            std::cout << line << jsonText(m["explanation"]) << "\n";
        }
    }
    if (o.only.empty()) {
        std::string gen = readText(workPath(o, "probe.generate.txt"));
        while (!gen.empty() && std::isspace(static_cast<unsigned char>(gen.back()))) gen.pop_back();
        std::size_t b = 0;
        while (b < gen.size() && std::isspace(static_cast<unsigned char>(gen[b]))) ++b;
        std::cout << gen.substr(b) << "\n";
        for (const char* file : {"probe.mid", "probe.mgproj"}) {
            const JValue got = readOutput(o.work, std::string(file) + ".analyze.json");
            const JValue& base = got["metrics"]["arrangement.section_contrast"];
            const JValue& m = got["songMetrics"]["song.section_contrast"];
            std::snprintf(line, sizeof line,
                          "probe %s arrangement.section_contrast confidence=%.3f unknown=%s | song.section_contrast value=%.4f "
                          "confidence=%.3f unknown=%s (",
                          padRight(file, 14).c_str(), base["confidence"].d(), pyBool(base["unknown"].truthy()).c_str(), m["value"].d(),
                          m["confidence"].d(), pyBool(m["unknown"].truthy()).c_str());
            std::cout << line << jsonText(m["explanation"]) << ")\n";
            if (m["unknown"].truthy() || !(m["confidence"].d() > 0.0))
                failures.push_back("probe " + workPath(o, file) + ": song.section_contrast confidence " + show(m["confidence"]) +
                                   " unknown=" + pyBool(m["unknown"].truthy()));
        }
    }
    std::snprintf(line, sizeof line, "compared values: %lld, worst delta: %.4f, tolerance: %s", compared, worst, pyRepr(TOL).c_str());
    std::cout << line << "\n";
    if (!failures.empty()) {
        for (const std::string& f : failures) std::cout << f << "\n";
        std::cout << failures.size() << " failures" << std::endl;
        return 1;
    }
    std::cout << "song_fit_oracle: OK" << std::endl;
    return 0;
}

}  // namespace oracle
