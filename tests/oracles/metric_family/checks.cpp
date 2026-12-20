// Plan and check commands of the independent metric-family oracle (MG-843, R6-267; ported from the former Python
// oracle, MG-258..MG-272). The product's metric_tool runs in a CMake driver (MetricFamilyOracle.cmake); this program
// only writes analytic clips and the step list, then reads the product outputs and recomputes. Standard C++20 only.
#include "checks.h"

#include <algorithm>
#include <charconv>
#include <cmath>
#include <cstdio>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <map>
#include <set>
#include <sstream>
#include <stdexcept>
#include <tuple>

#include "families.h"
#include "json.h"
#include "wav.h"

namespace fs = std::filesystem;

namespace oracle {

namespace {

const std::vector<std::string> kDefaultFixtures = {"empty", "single_note", "drums_only", "c_major_song",
                                                   "dissonant_cluster", "syncopated_expressive", "reference_trance"};
const std::vector<std::string> kDiversityBatch = kDefaultFixtures;
const std::vector<std::string> kDiversityRefs = {"c_major_song", "syncopated_expressive", "dissonant_cluster", "reference_trance"};
const std::vector<std::string> kAdherenceFixtures = {"c_major_song", "reference_trance", "drums_only"};
const std::vector<std::string> kLocalizeFixtures = {"c_major_song", "syncopated_expressive"};
const std::vector<std::string> kLocalizeMetrics = {"pitch.range_semitones", "pitch.unique_count", "pitch.class_entropy_weighted"};

bool contains(const std::vector<std::string>& v, const std::string& s) { return std::find(v.begin(), v.end(), s) != v.end(); }

// ---------------------------------------------------------------- Python-style text for defect lines
std::string pyFloat(double v) {
    if (std::isnan(v)) return "nan";
    if (std::isinf(v)) return v > 0 ? "inf" : "-inf";
    if (v == 0.0) return std::signbit(v) ? "-0.0" : "0.0";
    char buf[64];
    auto res = std::to_chars(buf, buf + sizeof buf, v, std::chars_format::scientific);
    std::string sci(buf, res.ptr);
    bool neg = sci[0] == '-';
    if (neg) sci.erase(0, 1);
    auto e = sci.find('e');
    std::string mant = sci.substr(0, e);
    int exp = std::stoi(sci.substr(e + 1));
    std::string digits;
    for (char c : mant) if (c != '.') digits += c;
    std::string out;
    if (exp < -4 || exp >= 16) {
        out = digits.substr(0, 1);
        if (digits.size() > 1) out += "." + digits.substr(1);
        char eb[16];
        std::snprintf(eb, sizeof eb, "e%c%02d", exp < 0 ? '-' : '+', std::abs(exp));
        out += eb;
    } else if (exp < 0) {
        out = "0." + std::string(static_cast<std::size_t>(-exp - 1), '0') + digits;
    } else {
        auto intLen = static_cast<std::size_t>(exp + 1);
        if (digits.size() <= intLen) out = digits + std::string(intLen - digits.size(), '0') + ".0";
        else out = digits.substr(0, intLen) + "." + digits.substr(intLen);
    }
    return (neg ? "-" : "") + out;
}

std::string pyOpt(const std::optional<double>& v) { return v ? pyFloat(*v) : "None"; }

std::string pyRepr(const JValue& v) {
    switch (v.kind) {
        case JValue::Kind::Null: return "None";
        case JValue::Kind::Bool: return v.b ? "True" : "False";
        case JValue::Kind::Number: {
            if (v.isInt) {
                std::ostringstream o;
                o << static_cast<long long>(v.num);
                return o.str();
            }
            return pyFloat(v.num);
        }
        case JValue::Kind::String: return "'" + v.str + "'";
        case JValue::Kind::Array: {
            std::string s = "[";
            for (std::size_t k = 0; k < v.arr.size(); ++k) s += (k ? ", " : "") + pyRepr(v.arr[k]);
            return s + "]";
        }
        case JValue::Kind::Object: {
            std::string s = "{";
            for (std::size_t k = 0; k < v.obj.size(); ++k) s += (k ? ", " : "") + ("'" + v.obj[k].first + "': ") + pyRepr(v.obj[k].second);
            return s + "}";
        }
    }
    return "?";
}

std::string readText(const fs::path& p) {
    std::ifstream in(p, std::ios::binary);
    if (!in) throw std::runtime_error("cannot read " + p.string());
    std::stringstream ss;
    ss << in.rdbuf();
    return ss.str();
}

std::vector<std::string> readLines(const fs::path& p) {
    std::vector<std::string> out;
    std::istringstream in(readText(p));
    std::string line;
    while (std::getline(in, line)) {
        if (!line.empty() && line.back() == '\r') line.pop_back();
        if (!line.empty()) out.push_back(line);
    }
    return out;
}

// ---------------------------------------------------------------- analytic PCM clips (MG-269)
struct Closed { std::string id; std::optional<double> value; double tol; };
struct Clip { std::string name; Pcm16 pcm; std::vector<Closed> closed; };

int q16(double x) { return static_cast<int>(std::floor(std::max(-1.0, std::min(1.0, x)) * 32767 + 0.5)); }

template <class F>
std::vector<int> gen(double seconds, int channels, F f, int rate = 22050) {
    std::vector<int> out;
    auto count = static_cast<long long>(pyRound(seconds * rate));
    for (long long i = 0; i < count; ++i) {
        int s = q16(f(static_cast<double>(i) / rate));
        for (int c = 0; c < channels; ++c) out.push_back(s);
    }
    return out;
}

std::vector<Clip> analyticClips() {
    const double pi = 3.14159265358979323846;
    auto sine = [pi](double t) { return 0.5 * std::sin(2 * pi * 1000 * t); };
    std::vector<int> clicks(44100, 0);
    for (int k = 0; k < 8; ++k) clicks[static_cast<std::size_t>(std::floor(k * 0.25 * 22050 + 0.5))] = 32767;
    auto db = [](double x) { return 20 * std::log10(x); };
    std::vector<Clip> c;
    c.push_back({"sine_stereo", {22050, 2, gen(1.0, 2, sine)},
                 {{"audio.rms_dbfs", db(0.5 / std::sqrt(2.0)), 0.01}, {"audio.peak_dbfs", db(0.5), 0.01},
                  {"audio.crest_factor_db", 10 * std::log10(2.0), 0.01}, {"audio.silence_fraction", 0.0, 0.0},
                  {"audio.clipping_ratio", 0.0, 0.0}, {"audio.spectral_centroid_hz", 1000.0, 20.0}}});
    c.push_back({"sine_44k_mono", {44100, 1, gen(0.5, 1, sine, 44100)},
                 {{"audio.spectral_centroid_hz", 1000.0, 20.0}, {"audio.rms_dbfs", db(0.5 / std::sqrt(2.0)), 0.01}}});
    c.push_back({"half_silence", {22050, 1, gen(1.0, 1, [&](double t) { return t < 0.5 ? sine(t) : 0.0; })},
                 {{"audio.silence_fraction", 0.5, 0.0101}, {"audio.rms_dbfs", db(0.5 / std::sqrt(2.0)) - 10 * std::log10(2.0), 0.01}}});
    c.push_back({"square_full_scale", {22050, 2, gen(0.5, 2, [](double t) { return std::fmod(t * 100, 1.0) < 0.5 ? 1.0 : -1.0; })},
                 {{"audio.clipping_ratio", 1.0, 0.0}, {"audio.crest_factor_db", 0.0, 1e-9}}});
    c.push_back({"click_train", {22050, 1, clicks}, {{"audio.transient_density", 4.0, 0.0}}});
    c.push_back({"short", {22050, 1, gen(1000.0 / 22050, 1, sine)}, {{"audio.spectral_centroid_hz", std::nullopt, 0.0}}});
    c.push_back({"digital_silence", {22050, 2, std::vector<int>(44100, 0)},
                 {{"audio.silence_fraction", 1.0, 0.0}, {"audio.rms_dbfs", std::nullopt, 0.0}, {"audio.peak_dbfs", -120.0, 0.0}}});
    return c;
}

// ---------------------------------------------------------------- planted defects (parity test support)
struct Plant {
    std::string fixture, metric;
    bool flip = false;
    double delta = 0.0;
    bool used = false;
};

using MetricMap = std::map<std::string, JValue>;

MetricMap metricMap(const JValue& doc, const std::string& fx, std::vector<Plant>& plants) {
    MetricMap m;
    for (const auto& jm : doc["metrics"].arr) m[jm["id"].s()] = jm;
    for (auto& p : plants) {
        if (p.fixture != fx) continue;
        auto it = m.find(p.metric);
        if (it == m.end()) continue;
        p.used = true;
        auto& obj = it->second.obj;
        for (auto& [k, v] : obj) {
            if (p.flip && k == "unknown") { v.kind = JValue::Kind::Bool; v.b = !v.truthy(); }
            if (!p.flip && k == "raw") { v.num += p.delta; v.isInt = false; }
        }
    }
    return m;
}

struct Tally {
    long long bad = 0, checked = 0;
};

void compareNotes(const std::string& name, const Values& expected, const MetricMap& actual, Tally& t) {
    for (const auto& [mid, ev] : expected) {
        auto it = actual.find(mid);
        if (it == actual.end()) {
            std::cout << name << ": " << mid << " missing from C++ output\n";
            ++t.bad;
            continue;
        }
        const JValue& av = it->second;
        bool unknown = av["unknown"].truthy();
        if (!ev) {
            if (!unknown) {
                std::cout << name << ": " << mid << " expected unknown, C++ raw=" << pyRepr(av["raw"]) << "\n";
                ++t.bad;
            }
        } else if (unknown || std::fabs(av["raw"].d() - *ev) > 1e-9) {
            std::cout << name << ": " << mid << " oracle=" << pyFloat(*ev) << " C++=" << pyRepr(av) << "\n";
            ++t.bad;
        }
    }
}

void compareAudio(const std::string& name, const Values& expected, const MetricMap& actual, Tally& t) {
    for (const auto& [mid, ev] : expected) {
        auto it = actual.find(mid);
        if (it == actual.end()) {
            std::cout << name << ": " << mid << " missing from C++ output\n";
            ++t.bad;
            continue;
        }
        const JValue& av = it->second;
        bool unknown = av["unknown"].truthy();
        if (!ev) {
            if (!unknown) {
                std::cout << name << ": " << mid << " expected unknown, C++ raw=" << pyRepr(av["raw"]) << "\n";
                ++t.bad;
            }
        } else if (unknown || std::fabs(av["raw"].d() - *ev) > 1e-9 * std::max(1.0, std::fabs(*ev))) {
            std::cout << name << ": " << mid << " oracle=" << pyFloat(*ev) << " C++=" << pyRepr(av) << "\n";
            ++t.bad;
        }
    }
}

// ---------------------------------------------------------------- MG-270 diversity
using Unit = std::vector<std::pair<int, int>>;
using Fingerprint = std::set<Unit>;

Fingerprint fingerprint(const std::vector<Track>& tracks, std::size_t k = 4) {
    Fingerprint units;
    for (const auto& t : tracks) {
        if (isDrumRole(t.role)) continue;
        std::vector<Note> live;
        for (const auto& n : t.notes)
            if (n.duration > 0) live.push_back(n);
        auto line = skyline(live);
        if (line.size() < k + 2) continue;
        std::vector<std::pair<int, int>> steps;
        for (std::size_t i = 2; i < line.size(); ++i) {
            double ratio = static_cast<double>(line[i].start - line[i - 1].start) / static_cast<double>(line[i - 1].start - line[i - 2].start);
            int rhythm = static_cast<int>(std::max(-6.0, std::min(6.0, pyRound(2 * std::log2(ratio)))));
            steps.emplace_back(std::clamp(line[i].pitch - line[i - 1].pitch, -12, 12), rhythm);
        }
        for (std::size_t j = 0; j + k <= steps.size(); ++j)
            units.insert(Unit(steps.begin() + static_cast<std::ptrdiff_t>(j), steps.begin() + static_cast<std::ptrdiff_t>(j + k)));
    }
    return units;
}

double jaccard(const Fingerprint& a, const Fingerprint& b) {
    std::size_t inter = 0;
    for (const auto& u : a) if (b.count(u)) ++inter;
    return static_cast<double>(inter) / static_cast<double>(a.size() + b.size() - inter);
}

void diversityChecks(const JValue& out, const std::map<std::string, Doc>& docs, Tally& t) {
    auto check = [&](const std::string& label, bool ok) {
        ++t.checked;
        if (!ok) {
            std::cout << "diversity: " << label << " mismatch\n";
            ++t.bad;
        }
    };
    const auto& cms = docs.at("c_major_song").tracks;
    std::vector<Track> t3 = cms, x2 = cms;
    for (auto& tr : t3)
        if (!isDrumRole(tr.role)) for (auto& n : tr.notes) n.pitch += 3;
    for (auto& tr : x2) for (auto& n : tr.notes) { n.start *= 2; n.duration *= 2; }
    std::vector<std::pair<std::string, std::vector<Track>>> batch;
    for (const auto& name : kDiversityBatch) batch.emplace_back(name, docs.at(name).tracks);
    batch.emplace_back("c_major_song_t3", t3);
    batch.emplace_back("c_major_song_x2", x2);
    std::vector<Fingerprint> fps;
    for (const auto& [n, tr] : batch) fps.push_back(fingerprint(tr));
    std::vector<std::pair<std::string, Fingerprint>> refs;
    for (const auto& name : kDiversityRefs) {
        auto f = fingerprint(docs.at(name).tracks);
        if (!f.empty()) refs.emplace_back(name, std::move(f));
    }
    std::size_t n = batch.size();
    const auto& items = out["items"].arr;
    check("item count", items.size() == n);
    for (std::size_t i = 0; i < items.size() && i < n; ++i) {
        Fingerprint cpp;
        for (const auto& u : items[i]["units"].arr) {
            Unit unit;
            for (std::size_t s = 0; s + 1 < u.arr.size(); s += 2)
                unit.emplace_back(static_cast<int>(u.arr[s].i()), static_cast<int>(u.arr[s + 1].i()));
            cpp.insert(unit);
        }
        check(batch[i].first + " units", cpp == fps[i]);
    }
    std::vector<std::vector<double>> sim(n, std::vector<double>(n));
    for (std::size_t i = 0; i < n; ++i)
        for (std::size_t j = 0; j < n; ++j) sim[i][j] = (!fps[i].empty() && !fps[j].empty()) ? jaccard(fps[i], fps[j]) : -1.0;
    for (std::size_t i = 0; i < n; ++i)
        for (std::size_t j = 0; j < n; ++j)
            check("similarity[" + std::to_string(i) + "][" + std::to_string(j) + "]", std::fabs(out["similarity"][i][j].d() - sim[i][j]) < 1e-12);
    std::size_t dups = 0, withFp = 0;
    std::vector<double> nearest;
    for (std::size_t i = 0; i < n; ++i) {
        const JValue& item = out["items"][i];
        if (fps[i].empty()) {
            check(batch[i].first + " no fingerprint", !item["hasFingerprint"].truthy() && item["nearest"].d() == -1);
            continue;
        }
        ++withFp;
        long long dup = -1;
        for (std::size_t j = 0; j < i; ++j)
            if (sim[i][j] >= 0.8) { dup = static_cast<long long>(j); break; }
        if (dup >= 0) ++dups;
        check(batch[i].first + " duplicateOf", item["duplicateOf"].d() == static_cast<double>(dup));
        std::optional<double> dmin;
        for (std::size_t j = 0; j < n; ++j)
            if (j != i && sim[i][j] >= 0) dmin = dmin ? std::min(*dmin, 1 - sim[i][j]) : 1 - sim[i][j];
        if (dmin) {
            nearest.push_back(*dmin);
            check(batch[i].first + " nearestDistance", std::fabs(item["nearestDistance"].d() - *dmin) < 1e-12);
        }
        if (!refs.empty()) {
            double rmin = 1e300;
            for (const auto& [rn, f] : refs) rmin = std::min(rmin, 1 - jaccard(fps[i], f));
            check(batch[i].first + " nearestReferenceDistance", std::fabs(item["nearestReferenceDistance"].d() - rmin) < 1e-12);
        }
    }
    bool known = out["duplicateRateKnown"].truthy();
    check("duplicateRate", known == (withFp >= 2) &&
                               (withFp < 2 || std::fabs(out["duplicateRate"].d() - static_cast<double>(dups) / static_cast<double>(withFp)) < 1e-12));
    double meanNearest = 0;
    for (double x : nearest) meanNearest += x;
    check("meanNearest", nearest.empty() || std::fabs(out["meanNearestDistance"].d() - meanNearest / static_cast<double>(nearest.size())) < 1e-12);
    std::vector<std::string> covered;
    for (std::size_t r = 0; r < refs.size(); ++r) {
        std::optional<double> radius;
        for (std::size_t q = 0; q < refs.size(); ++q)
            if (q != r) {
                double v = 1 - jaccard(refs[r].second, refs[q].second);
                radius = radius ? std::min(*radius, v) : v;
            }
        if (!radius) throw std::runtime_error("diversity: fewer than two references with a fingerprint");
        bool any = false;
        for (const auto& fp : fps)
            if (!fp.empty() && ((1 - jaccard(fp, refs[r].second)) < *radius || jaccard(fp, refs[r].second) == 1.0)) any = true;
        if (any) covered.push_back(refs[r].first);
    }
    check("coverageKnown", out["coverageKnown"].truthy() == (refs.size() >= 2 && withFp >= 1));
    check("coverage", std::fabs(out["coverage"].d() - static_cast<double>(covered.size()) / static_cast<double>(refs.size())) < 1e-12);
    std::vector<std::string> got;
    for (const auto& c : out["coveredReferences"].arr) got.push_back(c.s());
    check("coveredReferences", got == covered);
    check("disclaimer", out["disclaimer"].s().find("not a legal determination") != std::string::npos);
}

// ---------------------------------------------------------------- MG-271 adherence
struct Region { long long sectionIndex, startBar, endBar, startTick, endTick, track, notes; };
struct Item { std::string constraint; bool hard, satisfied; Region region; };

std::string regionText(const Region& r) {
    std::ostringstream o;
    o << "{'sectionIndex': " << r.sectionIndex << ", 'startBar': " << r.startBar << ", 'endBar': " << r.endBar
      << ", 'startTick': " << r.startTick << ", 'endTick': " << r.endTick << ", 'track': " << r.track << ", 'notes': " << r.notes << "}";
    return o.str();
}
std::string itemText(const Item& i) {
    return "('" + i.constraint + "', " + (i.hard ? "True" : "False") + ", " + (i.satisfied ? "True" : "False") + ", " + regionText(i.region) + ")";
}

std::vector<Item> adherenceExpected(const Doc& d) {
    const auto& tracks = d.tracks;
    std::vector<Section> secs = d.sections;
    std::stable_sort(secs.begin(), secs.end(), [](const Section& a, const Section& b) { return a.startBar < b.startBar; });
    std::int64_t lastTick = 1, maxEnd0 = 0;
    for (const auto& t : tracks)
        for (const auto& n : t.notes) { lastTick = std::max(lastTick, n.start + n.duration); maxEnd0 = std::max(maxEnd0, n.start + n.duration); }
    std::int64_t secEnd0 = 0;
    for (const auto& s : secs) { lastTick = std::max(lastTick, s.endTick); secEnd0 = std::max(secEnd0, s.endTick); }
    auto bars = meterBars(d, 2 * lastTick + 100000);
    auto barOf = [&](std::int64_t tick) {
        std::optional<std::size_t> f;
        for (std::size_t i = 0; i < bars.size(); ++i)
            if (bars[i].start <= tick) f = i;
        if (!f) throw std::runtime_error("adherence: no bar for tick");
        return static_cast<long long>(*f);
    };
    auto live = [](const Note& n, std::int64_t a, std::int64_t b) { return n.duration > 0 && a <= n.start && n.start < b; };
    std::vector<double> dens;
    for (const auto& s : secs) {
        std::size_t cnt = 0;
        for (const auto& t : tracks)
            for (const auto& n : t.notes)
                if (live(n, s.startTick, s.endTick)) ++cnt;
        dens.push_back(s.bars > 0 ? static_cast<double>(cnt) / s.bars : 0.0);
    }
    double mx = dens.empty() ? 0.0 : *std::max_element(dens.begin(), dens.end());
    std::vector<Item> items;
    auto noteRegion = [&](const std::vector<Note>& notes, long long track, long long si) {
        std::int64_t mn = notes[0].start, mxs = notes[0].start, end = notes[0].start + notes[0].duration;
        for (const auto& n : notes) { mn = std::min(mn, n.start); mxs = std::max(mxs, n.start); end = std::max(end, n.start + n.duration); }
        return Region{si, barOf(mn), barOf(mxs) + 1, mn, end, track, static_cast<long long>(notes.size())};
    };
    for (std::size_t i = 0; i < secs.size(); ++i) {
        const auto& s = secs[i];
        Region reg{static_cast<long long>(i), s.startBar, static_cast<long long>(s.startBar) + s.bars, s.startTick, s.endTick, -1, 0};
        items.push_back({"section.bars", true, true, reg});
        if (mx <= 0) items.push_back({"section.energy", false, false, reg});
        else items.push_back({"section.energy", false, std::fabs(dens[i] / mx - 0.5) <= 0.25 + 1e-12, reg});
        bool bass = false;
        for (const auto& t : tracks)
            if (t.role == "bass")
                for (const auto& n : t.notes)
                    if (live(n, s.startTick, s.endTick)) bass = true;
        items.push_back({"section.required_role", true, bass, reg});
        bool found = false;
        for (std::size_t ti = 0; ti < tracks.size(); ++ti) {
            if (tracks[ti].role != "pad") continue;
            std::vector<Note> off;
            for (const auto& n : tracks[ti].notes)
                if (live(n, s.startTick, s.endTick)) off.push_back(n);
            if (!off.empty()) {
                found = true;
                items.push_back({"section.excluded_role", true, false, noteRegion(off, static_cast<long long>(ti), static_cast<long long>(i))});
            }
        }
        if (!found) items.push_back({"section.excluded_role", true, true, reg});
    }
    long long totalBars = std::max<long long>(barOf(std::max<std::int64_t>(0, maxEnd0 - 1)) + 1, 1);
    for (const auto& s : secs) totalBars = std::max<long long>(totalBars, static_cast<long long>(s.startBar) + s.bars);
    std::int64_t wholeEnd = std::max<std::int64_t>(std::max(maxEnd0, secEnd0), bars.at(static_cast<std::size_t>(totalBars)).start);
    Region whole{-1, 0, totalBars, 0, wholeEnd, -1, 0};
    bool lead = false;
    for (const auto& t : tracks)
        if (t.role == "lead")
            for (const auto& n : t.notes)
                if (n.duration > 0) lead = true;
    items.push_back({"song.required_role", true, lead, whole});
    bool found = false;
    for (std::size_t ti = 0; ti < tracks.size(); ++ti) {
        if (isDrumRole(tracks[ti].role)) continue;
        std::vector<Note> off;
        for (const auto& n : tracks[ti].notes)
            if (n.duration > 0 && ((n.pitch % 12) + 12) % 12 == 1) off.push_back(n);
        if (!off.empty()) {
            found = true;
            items.push_back({"song.excluded_pitch_class", true, false, noteRegion(off, static_cast<long long>(ti), -1)});
        }
    }
    if (!found) items.push_back({"song.excluded_pitch_class", true, true, whole});
    return items;
}

void adherenceChecks(const fs::path& work, const std::map<std::string, Doc>& docs, Tally& t) {
    for (const auto& fx : kAdherenceFixtures) {
        if (!docs.count(fx)) continue;
        JValue out = readJsonFile((work / "adherence" / (fx + ".json")).string());
        auto exp = adherenceExpected(docs.at(fx));
        const auto& got = out["items"].arr;
        ++t.checked;
        if (got.size() != exp.size()) {
            std::cout << "adherence:" << fx << ": " << got.size() << " items, oracle " << exp.size() << "\n";
            ++t.bad;
            continue;
        }
        for (std::size_t k = 0; k < exp.size(); ++k) {
            const JValue& g = got[k];
            const JValue& reg = g["region"];
            Item actual{g["constraint"].s(), g["hard"].truthy(), g["satisfied"].truthy(),
                        Region{reg["sectionIndex"].i(), reg["startBar"].i(), reg["endBar"].i(), reg["startTick"].i(),
                               reg["endTick"].i(), reg["track"].i(), static_cast<long long>(reg["noteIds"].size())}};
            bool numbersOk = g["hard"].d() == (exp[k].hard ? 1.0 : 0.0) && g["satisfied"].d() == (exp[k].satisfied ? 1.0 : 0.0) &&
                             reg["sectionIndex"].d() == static_cast<double>(exp[k].region.sectionIndex) &&
                             reg["startBar"].d() == static_cast<double>(exp[k].region.startBar) &&
                             reg["endBar"].d() == static_cast<double>(exp[k].region.endBar) &&
                             reg["startTick"].d() == static_cast<double>(exp[k].region.startTick) &&
                             reg["endTick"].d() == static_cast<double>(exp[k].region.endTick) &&
                             reg["track"].d() == static_cast<double>(exp[k].region.track) &&
                             actual.region.notes == exp[k].region.notes;
            ++t.checked;
            if (actual.constraint != exp[k].constraint || !numbersOk) {
                std::cout << "adherence:" << fx << " item " << k << ": C++ " << itemText(actual) << " oracle " << itemText(exp[k]) << "\n";
                ++t.bad;
            }
        }
        long long hard = 0, soft = 0;
        for (const auto& e : exp) {
            if (e.hard && !e.satisfied) ++hard;
            if (!e.hard && !e.satisfied) ++soft;
        }
        ++t.checked;
        if (out["hardViolations"].d() != static_cast<double>(hard) || out["softViolations"].d() != static_cast<double>(soft)) {
            std::cout << "adherence:" << fx << ": violations " << pyRepr(out["hardViolations"]) << "/" << pyRepr(out["softViolations"])
                      << " oracle " << hard << "/" << soft << "\n";
            ++t.bad;
        }
    }
}

// ---------------------------------------------------------------- MG-272 localization
std::string sliceFile(const std::string& fx, const std::string& mid) { return fx + "__" + mid + ".json"; }

void localizationChecks(const fs::path& work, const std::map<std::string, Doc>& docs, Tally& t) {
    for (const auto& fx : kLocalizeFixtures) {
        if (!docs.count(fx)) continue;
        const Doc& doc = docs.at(fx);
        std::int64_t last = -1;
        for (const auto& tr : doc.tracks)
            for (const auto& n : tr.notes) last = std::max(last, n.start);
        auto bars = last >= 0 ? meterBars(doc, last + 1) : std::vector<MeterBar>{};
        struct Expect { std::string kind; long long idx; Values vals; };
        std::vector<Expect> expected;
        auto sliced = [&](auto keep) {
            Doc s = doc;
            for (std::size_t ti = 0; ti < s.tracks.size(); ++ti) {
                std::vector<Note> ns;
                for (const auto& n : doc.tracks[ti].notes)
                    if (keep(ti, n)) ns.push_back(n);
                s.tracks[ti].notes = std::move(ns);
            }
            return s;
        };
        for (std::size_t b = 0; b < bars.size(); ++b) {
            std::int64_t a = bars[b].start, e = bars[b].start + bars[b].ticksPerBeat * bars[b].beats;
            expected.push_back({"bar", static_cast<long long>(b), pitchFamily(sliced([&](std::size_t, const Note& n) { return a <= n.start && n.start < e; }))});
        }
        for (std::size_t ti = 0; ti < doc.tracks.size(); ++ti)
            if (!doc.tracks[ti].notes.empty())
                expected.push_back({"track", static_cast<long long>(ti), pitchFamily(sliced([&](std::size_t k, const Note&) { return k == ti; }))});
        for (const auto& mid : kLocalizeMetrics) {
            JValue out = readJsonFile((work / "localize" / sliceFile(fx, mid)).string());
            std::vector<const JValue*> got;
            for (const auto& s : out["slices"].arr)
                if (s["kind"].s() == "bar" || s["kind"].s() == "track") got.push_back(&s);
            ++t.checked;
            if (got.size() != expected.size()) {
                std::cout << "localize:" << fx << ":" << mid << ": " << got.size() << " bar/track slices, oracle " << expected.size() << "\n";
                ++t.bad;
                continue;
            }
            for (std::size_t k = 0; k < expected.size(); ++k) {
                const JValue& s = *got[k];
                auto ev = lookup(expected[k].vals, mid);
                ++t.checked;
                bool unknown = s["unknown"].truthy();
                if (expected[k].kind != s["kind"].s() || static_cast<double>(expected[k].idx) != s["index"].d() || (!ev) != unknown ||
                    (ev && std::fabs(*ev - s["raw"].d()) > 1e-9)) {
                    std::cout << "localize:" << fx << ":" << mid << ": slice " << expected[k].kind << " " << expected[k].idx
                              << " oracle=" << pyOpt(ev) << " C++=" << pyRepr(s) << "\n";
                    ++t.bad;
                }
            }
            std::vector<double> known;
            for (const auto* s : got)
                if ((*s)["kind"].s() == "bar" && !(*s)["unknown"].truthy()) known.push_back((*s)["value"].d());
            std::sort(known.begin(), known.end());
            if (known.size() >= 2) {
                std::size_t m = known.size();
                double med = (m % 2) ? known[m / 2] : (known[m / 2 - 1] + known[m / 2]) / 2;
                for (const auto* s : got)
                    if ((*s)["kind"].s() == "bar" && !(*s)["unknown"].truthy()) {
                        ++t.checked;
                        double want = (*s)["value"].d() - med;
                        if (std::fabs((*s)["deviation"].d() - want) > 1e-12) {
                            std::cout << "localize:" << fx << ":" << mid << ": bar " << pyRepr((*s)["index"]) << " deviation "
                                      << pyRepr((*s)["deviation"]) << " oracle " << pyFloat(want) << "\n";
                            ++t.bad;
                        }
                    }
            }
        }
    }
}

bool parsePlant(const std::string& spec, bool flip, Plant& p) {
    auto a = spec.find(':');
    if (a == std::string::npos) return false;
    p.fixture = spec.substr(0, a);
    p.flip = flip;
    if (flip) {
        p.metric = spec.substr(a + 1);
        return !p.metric.empty();
    }
    auto b = spec.rfind(':');
    if (b == a) return false;
    p.metric = spec.substr(a + 1, b - a - 1);
    char* end = nullptr;
    std::string num = spec.substr(b + 1);
    p.delta = std::strtod(num.c_str(), &end);
    return !p.metric.empty() && end != num.c_str() && *end == '\0';
}

}  // namespace

int runPlan(const std::string& workDir, const std::vector<std::string>& fixtureArgs) {
    fs::path work = fs::absolute(fs::path(workDir));
    std::vector<std::string> fixtures = fixtureArgs.empty() ? kDefaultFixtures : fixtureArgs;
    for (const char* sub : {"pcm", "dump", "audio", "preview", "adherence", "localize"}) fs::create_directories(work / sub);
    std::ostringstream plan;
    for (const auto& fx : fixtures) plan << "dump/" << fx << ".json\tdump\t" << fx << "\n";
    for (const auto& c : analyticClips()) {
        fs::path wav = work / "pcm" / (c.name + ".wav");
        writeWav16(wav.string(), c.pcm);
        plan << "audio/pcm_" << c.name << ".json\taudio-describe\t" << wav.generic_string() << "\n";
    }
    for (const auto& fx : fixtures) plan << "-\taudio-render\t" << fx << "\t" << (work / "preview" / (fx + ".wav")).generic_string() << "\n";
    if (std::all_of(kDiversityBatch.begin(), kDiversityBatch.end(), [&](const std::string& n) { return contains(fixtures, n); }))
        plan << "diversity.json\tdiversity\n";
    for (const auto& fx : kAdherenceFixtures)
        if (contains(fixtures, fx)) plan << "adherence/" << fx << ".json\tadherence\t" << fx << "\n";
    for (const auto& fx : kLocalizeFixtures)
        if (contains(fixtures, fx))
            for (const auto& mid : kLocalizeMetrics) plan << "localize/" << sliceFile(fx, mid) << "\tlocalize\t" << fx << "\t" << mid << "\n";
    std::ofstream(work / "plan.txt", std::ios::binary) << plan.str();
    std::ostringstream fl;
    for (const auto& fx : fixtures) fl << fx << "\n";
    std::ofstream(work / "fixtures.txt", std::ios::binary) << fl.str();
    std::cout << "metric_family_oracle plan: " << fixtures.size() << " fixtures, " << analyticClips().size() << " clips, "
              << (work / "plan.txt").generic_string() << "\n";
    return 0;
}

int runCheck(const std::string& workDir, const std::vector<std::string>& options) {
    fs::path work = fs::path(workDir);
    std::vector<Plant> plants;
    for (std::size_t k = 0; k < options.size(); ++k) {
        Plant p;
        if ((options[k] == "--perturb" || options[k] == "--flip-unknown") && k + 1 < options.size() &&
            parsePlant(options[k + 1], options[k] == "--flip-unknown", p)) {
            plants.push_back(p);
            ++k;
            continue;
        }
        std::cerr << "metric_family_oracle: bad option " << options[k] << "\n";
        return 2;
    }
    auto fixtures = readLines(work / "fixtures.txt");
    Tally t;
    std::map<std::string, Doc> docs;
    std::vector<std::pair<std::string, MetricMap>> previews;
    for (const auto& fx : fixtures) {
        JValue jd = readJsonFile((work / "dump" / (fx + ".json")).string());
        MetricMap actual = metricMap(jd, fx, plants);
        MetricMap audio;
        for (const auto& [k, v] : actual)
            if (k.rfind("audio.", 0) == 0) audio.emplace(k, v);
        previews.emplace_back(fx, std::move(audio));
        Doc doc = docFromJson(jd);
        Values expected;
        for (auto fam : {pitchFamily, intervalFamily, harmonicFamily, voiceFamily, tensionFamily, rhythmFamily,
                         grooveFamily, textureFamily, formFamily, developmentFamily, expressiveFamily}) {
            Values v = fam(doc);
            expected.insert(expected.end(), v.begin(), v.end());
        }
        compareNotes(fx, expected, actual, t);
        t.checked += static_cast<long long>(expected.size());
        docs.emplace(fx, std::move(doc));
    }
    for (const auto& p : plants)
        if (!p.used) {
            std::cerr << "metric_family_oracle: planted defect " << p.fixture << ":" << p.metric << " matches no dumped metric\n";
            return 2;
        }
    // MG-269: analytic clips described by the product and recomputed here; fixture previews rendered by the product.
    for (const auto& c : analyticClips()) {
        JValue jd = readJsonFile((work / "audio" / ("pcm_" + c.name + ".json")).string());
        MetricMap actual;
        for (const auto& jm : jd["metrics"].arr) actual[jm["id"].s()] = jm;
        Values expected = audioFamily(c.pcm.rate, c.pcm.channels, c.pcm.samples);
        compareAudio("pcm:" + c.name, expected, actual, t);
        t.checked += static_cast<long long>(expected.size());
        for (const auto& cf : c.closed) {
            auto got = lookup(expected, cf.id);
            if (cf.value.has_value() != got.has_value() || (cf.value && std::fabs(*got - *cf.value) > cf.tol)) {
                std::cout << "pcm:" << c.name << ": " << cf.id << " closed form " << pyOpt(cf.value) << " +/- " << pyFloat(cf.tol)
                          << ", oracle " << pyOpt(got) << "\n";
                ++t.bad;
            }
            ++t.checked;
        }
    }
    for (const auto& [fx, actual] : previews) {
        Pcm16 pcm = readWav16((work / "preview" / (fx + ".wav")).string());
        Values expected = audioFamily(pcm.rate, pcm.channels, pcm.samples);
        compareAudio("preview:" + fx, expected, actual, t);
        t.checked += static_cast<long long>(expected.size());
    }
    if (std::all_of(kDiversityBatch.begin(), kDiversityBatch.end(), [&](const std::string& n) { return docs.count(n) > 0; }))
        diversityChecks(readJsonFile((work / "diversity.json").string()), docs, t);  // MG-270
    adherenceChecks(work, docs, t);                                                    // MG-271
    localizationChecks(work, docs, t);                                                 // MG-272
    std::cout << "metric_family_oracle: " << t.checked << " values checked over " << fixtures.size() << " fixtures, " << t.bad
              << " mismatches\n";
    return t.bad ? 1 : 0;
}

// ---------------------------------------------------------------- MG-1926 hand-checked planted value
int runHand(const std::string& songFile) {
    const JValue file = readJsonFile(songFile);
    if (!file.has("song")) throw std::runtime_error(songFile + ": no \"song\" object");
    const Doc doc = docFromJson(file["song"]);
    Values all;
    for (auto fam : {pitchFamily, intervalFamily, harmonicFamily, voiceFamily, tensionFamily, rhythmFamily, grooveFamily,
                     textureFamily, formFamily, developmentFamily, expressiveFamily}) {
        Values v = fam(doc);
        all.insert(all.end(), v.begin(), v.end());
    }
    for (const auto& [id, v] : all) std::cout << id << "\t" << (v ? pyFloat(*v) : std::string("unknown")) << "\n";
    // The file's `expect` entries hold values worked out by hand: {id, value, tol ("exact" or an absolute number)}.
    int ok = 0, total = 0;
    if (file.has("expect"))
        for (const auto& e : file["expect"].arr) {
            ++total;
            const std::string id = e["id"].s();
            const double want = e["value"].d();
            const double tol = e["tol"].kind == JValue::Kind::Number ? e["tol"].d() : 0.0;
            const auto got = lookup(all, id);
            const bool good = got.has_value() && std::fabs(*got - want) <= tol;
            std::cout << "hand " << id << ": oracle " << pyOpt(got) << ", hand " << pyFloat(want) << ": "
                      << (good ? "ok" : "MISMATCH") << "\n";
            ok += good ? 1 : 0;
        }
    std::cout << "hand-checked planted value: " << ok << "/" << total << "\n";
    return ok == total ? 0 : 1;
}

}  // namespace oracle
