// MG-3713: the translation fidelity comparator (research.md R1-R8). See fidelity.h.
#include "fidelity.h"

#include "files.h"

#include "midigenesis/midi/smf.h"

#include <algorithm>
#include <cctype>
#include <iterator>
#include <cmath>
#include <cstdio>
#include <deque>
#include <map>
#include <set>
#include <tuple>

namespace mgevidence::fidelity {

namespace {

struct Note {
    std::int64_t onset = 0, dur = 0;
    int pitch = 0, vel = 0;
    bool operator<(const Note& o) const { return std::tie(onset, pitch, dur, vel) < std::tie(o.onset, o.pitch, o.dur, o.vel); }
    bool operator==(const Note& o) const { return std::tie(onset, pitch, dur, vel) == std::tie(o.onset, o.pitch, o.dur, o.vel); }
};
using PartKey = std::tuple<int, int, bool>;  // channel, program at the first note, drum flag (R3)

struct Parsed {
    bool ok = false;
    std::map<PartKey, std::vector<Note>> parts;  // notes sorted
    std::set<std::pair<std::int64_t, std::int64_t>> tempo;
    std::set<std::tuple<std::int64_t, int, int>> timeSig, keySig;
    std::multiset<std::string> perf, text, other;
};

std::string hex(const std::vector<std::uint8_t>& b) {
    static const char* d = "0123456789abcdef";
    std::string s;
    for (auto c : b) { s += d[c >> 4]; s += d[c & 15]; }
    return s;
}

// R2: a target tick at the source PPQ; a time off the source grid becomes a negative value no source tick can equal.
struct Scale {
    std::int64_t src = 1, dst = 1;
    std::int64_t operator()(std::int64_t t) const {
        const std::int64_t num = t * src;
        return num % dst == 0 ? num / dst : -(t + 1);
    }
};

Parsed parse(const std::string& bytes, std::int64_t sourcePpq, bool isSource, std::int64_t* ppqOut) {
    Parsed p;
    auto smf = mg::midi::readSmf(std::vector<std::uint8_t>(bytes.begin(), bytes.end()));
    if (!smf) return p;
    const auto& f = smf.value();
    if (ppqOut) *ppqOut = f.division;
    const Scale sc{isSource ? f.division : sourcePpq, f.division};
    struct Raw { std::int64_t onset, end; int ch, pitch, vel; };
    std::vector<Raw> raws;
    std::vector<std::tuple<std::int64_t, int, int>> programs;  // tick, channel, program
    std::vector<std::tuple<std::int64_t, int, int, int, int>> channelData;  // tick, kind, channel, d0, d1
    for (const auto& track : f.tracks) {
        // Within one tick, note-offs before note-ons (in-tick order is a normalisation); file order otherwise.
        std::vector<std::size_t> order(track.events.size());
        for (std::size_t i = 0; i < order.size(); ++i) order[i] = i;
        auto isOn = [&](const mg::midi::RawEvent& e) { return e.kind() == 0x90 && e.data.size() > 1 && e.data[1] > 0; };
        std::stable_sort(order.begin(), order.end(), [&](std::size_t a, std::size_t b) {
            const auto& x = track.events[a];
            const auto& y = track.events[b];
            if (x.tick != y.tick) return x.tick < y.tick;
            return !isOn(x) && isOn(y);
        });
        std::map<std::pair<int, int>, std::deque<std::pair<std::int64_t, int>>> open;
        std::int64_t last = 0;
        for (const auto i : order) {
            const auto& e = track.events[i];
            const std::int64_t t = static_cast<std::int64_t>(e.tick);
            last = std::max(last, t);
            if (e.isMeta()) {
                const int m = e.metaType;
                if (m == 0x51 && e.data.size() == 3) {
                    p.tempo.insert({sc(t), (e.data[0] << 16) | (e.data[1] << 8) | e.data[2]});
                } else if (m == 0x58 && e.data.size() >= 2) {
                    p.timeSig.insert({sc(t), e.data[0], e.data[1]});
                } else if (m == 0x59 && e.data.size() >= 2) {
                    p.keySig.insert({sc(t), static_cast<std::int8_t>(e.data[0]), e.data[1]});
                } else if (m >= 0x01 && m <= 0x07) {
                    p.text.insert(std::to_string(sc(t)) + ":meta" + std::to_string(m) + ":" + hex(e.data));
                } else if (m != 0x00 && m != 0x20 && m != 0x21 && m != 0x2F) {
                    p.other.insert(std::to_string(sc(t)) + ":meta" + std::to_string(m) + ":" + hex(e.data));
                }
                continue;
            }
            if (e.isSysEx()) {
                p.other.insert(std::to_string(sc(t)) + ":sysex:" + hex(e.data));
                continue;
            }
            const int kind = e.kind(), ch = e.channel();
            const int d0 = e.data.empty() ? 0 : e.data[0], d1 = e.data.size() > 1 ? e.data[1] : 0;
            if (kind == 0x90 && d1 > 0) {
                open[{ch, d0}].push_back({t, d1});
            } else if (kind == 0x80 || kind == 0x90) {
                auto& q = open[{ch, d0}];
                if (!q.empty()) {  // same-pitch overlaps pair first-in, first-out, as written in the file (R3)
                    raws.push_back({q.front().first, t, ch, d0, q.front().second});
                    q.pop_front();
                }
            } else if (kind == 0xC0) {
                programs.push_back({t, ch, d0});
            } else {
                channelData.push_back({t, kind, ch, d0, d1});
            }
        }
        for (auto& [key, q] : open)
            for (const auto& [on, vel] : q) raws.push_back({on, last, key.first, key.second, vel});  // never closed
    }
    // R3: the program in force at each channel's first note keys the part; later program changes are performance data.
    std::map<int, std::int64_t> firstNote;
    for (const auto& r : raws) {
        auto it = firstNote.find(r.ch);
        if (it == firstNote.end() || r.onset < it->second) firstNote[r.ch] = r.onset;
    }
    std::stable_sort(programs.begin(), programs.end(), [](const auto& a, const auto& b) { return std::get<0>(a) < std::get<0>(b); });
    std::map<int, int> programAt;
    for (const auto& [t, ch, prog] : programs) {
        auto it = firstNote.find(ch);
        if (it == firstNote.end() || t <= it->second) programAt[ch] = prog;
        else p.perf.insert(std::to_string(sc(t)) + ":program:" + std::to_string(ch) + ":" + std::to_string(prog));
    }
    for (const auto& [t, kind, ch, d0, d1] : channelData)
        p.perf.insert(std::to_string(sc(t)) + ":" + std::to_string(kind) + ":" + std::to_string(ch) + ":" + std::to_string(d0) + ":" + std::to_string(d1));
    for (const auto& r : raws) {
        const PartKey k{r.ch, programAt.count(r.ch) ? programAt[r.ch] : 0, r.ch == 9};
        const std::int64_t on = sc(r.onset);
        const std::int64_t d = r.end - r.onset;
        const std::int64_t dur = sc(d);
        p.parts[k].push_back({on, dur, r.pitch, r.vel});
    }
    for (auto& [k, v] : p.parts) std::sort(v.begin(), v.end());
    // SMF defaults (R5): 500,000 us per quarter and 4/4 at tick 0 when the file states none there.
    if (std::none_of(p.tempo.begin(), p.tempo.end(), [](const auto& x) { return x.first == 0; })) p.tempo.insert({0, 500000});
    if (std::none_of(p.timeSig.begin(), p.timeSig.end(), [](const auto& x) { return std::get<0>(x) == 0; })) p.timeSig.insert({0, 4, 2});
    p.ok = true;
    return p;
}

std::string noteText(const Note& n) {
    return std::to_string(n.onset) + ":p" + std::to_string(n.pitch) + ":d" + std::to_string(n.dur) + ":v" + std::to_string(n.vel);
}

// Removes the notes common to both sides; returns the remainders.
void difference(const std::vector<Note>& a, const std::vector<Note>& b, std::vector<Note>& aOnly, std::vector<Note>& bOnly) {
    std::set_difference(a.begin(), a.end(), b.begin(), b.end(), std::back_inserter(aOnly));
    std::set_difference(b.begin(), b.end(), a.begin(), a.end(), std::back_inserter(bOnly));
}

// One R4 pairing pass: pairs a source and a target note with the same key and counts each pair in `category`.
template <class Key>
void pairPass(std::vector<Note>& src, std::vector<Note>& dst, Key key, int category, Diff& d) {
    std::vector<bool> used(dst.size(), false);
    std::vector<Note> keepSrc;
    for (const auto& s : src) {
        bool paired = false;
        for (std::size_t j = 0; j < dst.size(); ++j) {
            if (used[j] || !(key(s) == key(dst[j]))) continue;
            used[j] = paired = true;
            d.add(category, 1, noteText(s) + ">" + noteText(dst[j]));
            break;
        }
        if (!paired) keepSrc.push_back(s);
    }
    std::vector<Note> keepDst;
    for (std::size_t j = 0; j < dst.size(); ++j)
        if (!used[j]) keepDst.push_back(dst[j]);
    src.swap(keepSrc);
    dst.swap(keepDst);
}

std::int64_t span(std::vector<Note> v) {  // the sounding length of the union of the notes' intervals
    std::sort(v.begin(), v.end());
    std::int64_t total = 0, curS = 0, curE = -1;
    for (const auto& n : v) {
        const std::int64_t s = n.onset, e = n.onset + n.dur;
        if (s > curE) { if (curE >= curS) total += curE - curS; curS = s; curE = e; }
        else curE = std::max(curE, e);
    }
    if (curE >= curS) total += curE - curS;
    return total;
}

void compareNotes(std::vector<Note> src, std::vector<Note> dst, Diff& d) {
    // Category 5 is checked first (frozen order): a pitch whose remaining notes differ in number on the two sides but
    // sound for the same total time was merged or split.
    std::set<int> pitches;
    for (const auto& n : src) pitches.insert(n.pitch);
    for (const int pitch : pitches) {
        std::vector<Note> a, b;
        for (const auto& n : src) if (n.pitch == pitch) a.push_back(n);
        for (const auto& n : dst) if (n.pitch == pitch) b.push_back(n);
        if (b.empty() || a.size() == b.size() || span(a) != span(b)) continue;
        d.add(kMergedSplit, 1, "p" + std::to_string(pitch) + ":" + std::to_string(a.size()) + ">" + std::to_string(b.size()));
        src.erase(std::remove_if(src.begin(), src.end(), [&](const Note& n) { return n.pitch == pitch; }), src.end());
        dst.erase(std::remove_if(dst.begin(), dst.end(), [&](const Note& n) { return n.pitch == pitch; }), dst.end());
    }
    pairPass(src, dst, [](const Note& n) { return std::tie(n.onset, n.dur, n.vel); }, kPitch, d);
    pairPass(src, dst, [](const Note& n) { return std::tie(n.pitch, n.dur, n.vel); }, kOnset, d);
    pairPass(src, dst, [](const Note& n) { return std::tie(n.pitch, n.onset, n.vel); }, kDuration, d);
    pairPass(src, dst, [](const Note& n) { return std::tie(n.pitch, n.onset, n.dur); }, kVelocity, d);
    // What no category explains is a dropped (3) or an added (4) note.
    for (const auto& n : src) d.add(kNoteDropped, 1, noteText(n));
    for (const auto& n : dst) d.add(kNoteAdded, 1, noteText(n));
}

std::string partText(const PartKey& k) {
    return "ch" + std::to_string(std::get<0>(k)) + ":prog" + std::to_string(std::get<1>(k)) + (std::get<2>(k) ? ":drum" : "");
}

template <class Set>
void setDiff(const Set& a, const Set& b, int category, Diff& d, std::string (*text)(const typename Set::value_type&)) {
    std::vector<typename Set::value_type> x, y;
    std::set_difference(a.begin(), a.end(), b.begin(), b.end(), std::back_inserter(x));
    std::set_difference(b.begin(), b.end(), a.begin(), a.end(), std::back_inserter(y));
    for (const auto& v : x) d.add(category, 1, "-" + text(v));
    for (const auto& v : y) d.add(category, 1, "+" + text(v));
}

std::string tempoText(const std::pair<std::int64_t, std::int64_t>& v) { return std::to_string(v.first) + ":" + std::to_string(v.second); }
std::string tripleText(const std::tuple<std::int64_t, int, int>& v) {
    return std::to_string(std::get<0>(v)) + ":" + std::to_string(std::get<1>(v)) + "/" + std::to_string(std::get<2>(v));
}
std::string itemText(const std::string& v) { return v.substr(0, v.find(':')) + ":item"; }  // position only, never content

}  // namespace

const char* categoryName(int c) {
    static const char* names[] = {"",
        "input_parse_failure", "export_or_import_refusal", "note_dropped", "note_added", "notes_merged_or_split",
        "pitch_changed", "onset_changed", "duration_changed", "velocity_changed", "part_merged_split_or_reassigned",
        "tempo_map_changed", "time_signature_changed", "key_signature_lost", "controller_bend_aftertouch_lost",
        "text_lyric_marker_lost", "other"};
    return c >= 1 && c <= kCategories ? names[c] : "";
}

void Diff::add(int category, std::int64_t n, const std::string& example) {
    count[category] += n;
    if (examples.size() < 3) {
        char head[8];
        std::snprintf(head, sizeof head, "c%02d@", category);
        examples.push_back(head + example);
    }
}
bool Diff::noteOk() const {
    for (int c = kNoteDropped; c <= kVelocity; ++c) if (count[c]) return false;
    return true;
}
bool Diff::trackOk() const { return count[kPart] == 0; }
bool Diff::metaOk() const { return count[kTempo] == 0 && count[kTimeSig] == 0; }
bool Diff::lossless() const { return count[kParse] == 0 && count[kRefusal] == 0 && noteOk() && trackOk() && metaOk(); }

Diff compareSmf(const std::string& source, const std::string& target) {
    Diff d;
    std::int64_t ppq = 0;
    const Parsed a = parse(source, 0, true, &ppq);
    if (!a.ok) { d.add(kParse, 1, "source"); return d; }
    const Parsed b = parse(target, ppq, false, nullptr);
    if (!b.ok) { d.add(kParse, 1, "target"); return d; }
    std::vector<PartKey> srcOnlyParts, dstOnlyParts;
    for (const auto& [k, notes] : a.parts) {
        auto it = b.parts.find(k);
        if (it == b.parts.end()) { srcOnlyParts.push_back(k); continue; }
        std::vector<Note> x, y;
        difference(notes, it->second, x, y);
        compareNotes(std::move(x), std::move(y), d);
    }
    for (const auto& [k, notes] : b.parts)
        if (!a.parts.count(k)) dstOnlyParts.push_back(k);
    // A part whose notes reappear unchanged under another (channel, program, drum flag) is reassigned (category 10).
    std::vector<bool> taken(dstOnlyParts.size(), false);
    for (const auto& k : srcOnlyParts) {
        bool moved = false;
        for (std::size_t j = 0; j < dstOnlyParts.size(); ++j) {
            if (taken[j] || b.parts.at(dstOnlyParts[j]) != a.parts.at(k)) continue;
            taken[j] = moved = true;
            d.add(kPart, 1, partText(k) + ">" + partText(dstOnlyParts[j]));
            break;
        }
        if (!moved) for (const auto& n : a.parts.at(k)) d.add(kNoteDropped, 1, partText(k) + ":" + noteText(n));
    }
    for (std::size_t j = 0; j < dstOnlyParts.size(); ++j)
        if (!taken[j]) for (const auto& n : b.parts.at(dstOnlyParts[j])) d.add(kNoteAdded, 1, partText(dstOnlyParts[j]) + ":" + noteText(n));
    setDiff(a.tempo, b.tempo, kTempo, d, tempoText);
    setDiff(a.timeSig, b.timeSig, kTimeSig, d, tripleText);
    setDiff(a.keySig, b.keySig, kKeySig, d, tripleText);
    setDiff(a.perf, b.perf, kPerformance, d, itemText);
    setDiff(a.text, b.text, kText, d, itemText);
    setDiff(a.other, b.other, kOther, d, itemText);
    return d;
}

double wilsonLower(std::int64_t k, std::int64_t n) {
    if (n <= 0) return 0.0;
    const double z = 1.959963984540054, nn = static_cast<double>(n), ph = static_cast<double>(k) / nn;
    const double z2 = z * z;
    return (ph + z2 / (2 * nn) - z * std::sqrt(ph * (1 - ph) / nn + z2 / (4 * nn * nn))) / (1 + z2 / nn);
}

std::string fixed6(double v) {
    char b[32];
    std::snprintf(b, sizeof b, "%.6f", v);
    return b;
}

std::string drawKey(const std::string& fileSha256) {
    std::string s = fileSha256;
    std::transform(s.begin(), s.end(), s.begin(), [](unsigned char c) { return static_cast<char>(std::tolower(c)); });
    return sha256("fidelity-v1:" + s);
}

}  // namespace mgevidence::fidelity
