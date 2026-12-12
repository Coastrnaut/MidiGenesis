// MG-1089 (Round 8 F22-2): pack and clip placement check, an independent oracle-family program (standard C++ only, the
// oracle SMF reader and the oracle JSON reader; no product code).
//
//   mg_oracle_daw_pack PACKDIR REPORT
//
// PACKDIR holds a producer pack (stems.json version 3, the song file, stems/*.mid, clips/<folder>/*.mid). REPORT is a
// host pack-import report: the MG-1088 report schema 2 plus "pack": true and, per item, "source" (the file's path
// relative to the pack). Checks, in output order:
//   roles             every non-excluded stem file and every clip file is the source of exactly one item; a stem's item
//                     sits on a track named after the stem; an unknown source or the song file is a difference
//   one_origin        each stem item starts at the pack origin (quarter note 0) and holds exactly the song track's notes
//   clip_intervals    each clip item starts at the clip's start_tick, does not end after start_tick + length_ticks, and
//                     holds exactly the clip file's notes shifted by start_tick
//   clip_trim         a clip item that ends at least one tick early is reported as info (host trim), never agreement
//   single_conductor  each tempo and meter change of stems.json is a host marker exactly once; no marker elsewhere
// Host quarter notes count as tick t only within 1e-6 of t/ppq (MG-1088), else "off grid". Notes compare as sorted
// multisets of (channel, pitch, velocity, start, end). Exit 0 without DIFFER (info allowed), 1 with DIFFER or an
// unreadable input, 2 on usage. The program writes nothing.
#include <algorithm>
#include <charconv>
#include <cmath>
#include <cstdint>
#include <deque>
#include <exception>
#include <iostream>
#include <map>
#include <string>
#include <tuple>
#include <utility>
#include <vector>

#include "../oracles/fileformat/smf.h"
#include "../oracles/metric_family/json.h"

namespace {

using oracle::EvKind;
using oracle::JValue;

constexpr double kQnTol = 1e-6;
constexpr std::size_t kMaxLines = 20;

std::string num(double v) {
    char buf[64];
    auto r = std::to_chars(buf, buf + sizeof buf, v);
    std::string s(buf, r.ptr);
    if (s.find_first_of(".en") == std::string::npos) s += ".0";
    return s;
}

struct Note {
    std::tuple<int, int, int, std::int64_t, std::int64_t, bool> key;  // ch, pitch, vel, start, end, off grid
    std::string text;
    bool operator<(const Note& o) const { return key < o.key; }
    bool operator==(const Note& o) const { return key == o.key; }
};

std::int64_t toTick(double qn, int ppq, bool& off) {
    const auto t = static_cast<std::int64_t>(std::llround(qn * ppq));
    if (std::fabs(qn - static_cast<double>(t) / ppq) > kQnTol) off = true;
    return t;
}

std::string qnTick(std::int64_t t, int ppq) {
    return num(static_cast<double>(t) / ppq) + " (tick " + std::to_string(t) + ")";
}

// Notes of one file track, paired first in first out per (channel, key), shifted by offset ticks.
std::vector<Note> fileNotes(const std::vector<oracle::Event>& ev, int ppq, std::int64_t offset) {
    std::map<std::pair<int, int>, std::deque<std::pair<std::int64_t, int>>> open;
    std::vector<Note> out;
    for (const auto& e : ev) {
        if (e.kind == EvKind::NoteOn) {
            open[{e.ch, e.key}].emplace_back(e.tick, e.vel);
        } else if (e.kind == EvKind::NoteOff) {
            auto it = open.find({e.ch, e.key});
            if (it == open.end() || it->second.empty()) continue;
            const auto [on, vel] = it->second.front();
            it->second.pop_front();
            const std::int64_t s = on + offset, en = e.tick + offset;
            out.push_back({{e.ch, e.key, vel, s, en, false},
                           "ch " + std::to_string(e.ch) + " pitch " + std::to_string(e.key) + " vel " + std::to_string(vel) +
                               " start " + qnTick(s, ppq) + " end " + qnTick(en, ppq)});
        }
    }
    std::sort(out.begin(), out.end());
    return out;
}

std::vector<Note> hostNotes(const JValue& item, int ppq) {
    std::vector<Note> out;
    for (const JValue& x : item["midi"]["note_list"].arr) {
        bool off = false;
        const double sq = x["start_qn"].d(), eq = x["end_qn"].d();
        const auto s = toTick(sq, ppq, off), e = toTick(eq, ppq, off);
        const int ch = static_cast<int>(x["channel"].i()), p = static_cast<int>(x["pitch"].i()),
                  v = static_cast<int>(x["velocity"].i());
        const bool muted = x.has("muted") && x["muted"].truthy();
        out.push_back({{ch, p, v, s, e, off || muted},
                       "ch " + std::to_string(ch) + " pitch " + std::to_string(p) + " vel " + std::to_string(v) + " start " +
                           num(sq) + " end " + num(eq) + (muted ? " muted" : "") + (off ? " off grid" : "")});
    }
    std::sort(out.begin(), out.end());
    return out;
}

void noteDiff(const std::string& tag, const std::vector<Note>& file, const std::vector<Note>& host,
              std::vector<std::string>& lines) {
    std::vector<std::string> missing, extra;
    std::size_t i = 0, j = 0;
    while (i < file.size() || j < host.size()) {
        if (i < file.size() && j < host.size() && file[i] == host[j]) {
            ++i;
            ++j;
        } else if (j >= host.size() || (i < file.size() && file[i] < host[j])) {
            missing.push_back(tag + ": file note missing in host: " + file[i++].text);
        } else {
            extra.push_back(tag + ": host note not in file: " + host[j++].text);
        }
    }
    missing.insert(missing.end(), extra.begin(), extra.end());
    for (std::size_t k = 0; k < missing.size() && k < kMaxLines; ++k) lines.push_back(missing[k]);
    if (missing.size() > kMaxLines) lines.push_back(tag + ": ... and " + std::to_string(missing.size() - kMaxLines) + " more");
}

struct Item {
    std::string track;
    const JValue* v = nullptr;
};

struct Result {
    std::string name;
    std::vector<std::string> lines;
    bool info = false;  // lines are info, not differences
};

std::string join(const std::vector<std::string>& v) {
    std::string s;
    for (std::size_t k = 0; k < v.size(); ++k) s += (k ? "; " : "") + v[k];
    return s;
}

int run(const std::string& packDir, const std::string& reportPath) {
    const JValue pack = oracle::readJsonFile(packDir + "/stems.json");
    const JValue rep = oracle::readJsonFile(reportPath);
    if (!rep.has("schema_version") || rep["schema_version"].i() != 2 || !rep.has("pack") || !rep["pack"].truthy()) {
        std::cout << "not a schema 2 pack report: " << reportPath << "\n";
        return 1;
    }
    const int ppq = static_cast<int>(pack["ppq"].i());
    const std::string songFile = pack["song"]["file"].s();
    const auto song = oracle::parseSmf(oracle::readFileBytes(packDir + "/" + songFile));

    std::map<std::string, std::vector<Item>> bySource;
    for (const JValue& t : rep["tracks"].arr)
        for (const JValue& it : t["items"].arr)
            if (it.has("source")) bySource[it["source"].s()].push_back({t["name"].s(), &it});

    Result roles{"roles", {}}, origin{"one_origin", {}}, clips{"clip_intervals", {}}, trim{"clip_trim", {}, true},
        conductor{"single_conductor", {}};
    std::map<std::string, bool> known;
    known[songFile] = false;

    // ---- stems: roles and one origin
    for (const JValue& s : pack["stems"].arr) {
        if (s["file"].isNull()) continue;  // excluded stem: nothing expected
        const std::string f = s["file"].s(), name = s["name"].s();
        known[f] = true;
        const auto found = bySource.find(f);
        if (found == bySource.end()) {
            roles.lines.push_back("stem not imported: " + f);
            continue;
        }
        if (found->second.size() != 1) roles.lines.push_back(f + " imported " + std::to_string(found->second.size()) + " times");
        const Item& item = found->second.front();
        if (item.track != name) roles.lines.push_back(f + " on track \"" + item.track + "\", expected \"" + name + "\"");
        bool off = false;
        const double pos = (*item.v)["position_qn"].d();
        const auto pt = toTick(pos, ppq, off);
        if (pt != 0 || off) origin.lines.push_back(f + ": item starts at " + num(pos) + " (tick " + std::to_string(pt) + ")" +
                                                   (off ? " off grid" : "") + ", pack origin 0");
        // MG-1390: a pack exported without its muted tracks has a shorter song file; a kept track stands after the kept ones
        // before it. Other packs (every track in the song file) keep the project's track number.
        auto idx = static_cast<std::size_t>(s["index"].i());
        std::size_t keptAll = 0, keptBefore = 0;
        for (const JValue& k : pack["stems"].arr) {
            const bool out = std::any_of(k.obj.begin(), k.obj.end(), [](const auto& kv) {
                return kv.first == "excluded" && kv.second.kind == JValue::Kind::String && kv.second.str == "muted";
            });
            if (out) continue;
            ++keptAll;
            if (k["index"].i() < s["index"].i()) ++keptBefore;
        }
        if (keptAll < pack["stems"].arr.size() && song.tracks.size() == keptAll + 1) idx = keptBefore + 1;
        if (idx >= song.tracks.size()) {
            origin.lines.push_back(f + ": song file has no track " + std::to_string(idx));
            continue;
        }
        noteDiff(f, fileNotes(song.tracks[idx], ppq, 0), hostNotes(*item.v, ppq), origin.lines);
    }

    // ---- clips: roles, intervals, trim
    for (const JValue& c : pack["clips"].arr) {
        const std::string cname = c["name"].s();
        const std::int64_t start = c["start_tick"].i(), end = start + c["length_ticks"].i();
        for (const JValue& cf : c["files"].arr) {
            const std::string f = cf["file"].s();
            known[f] = true;
            const auto found = bySource.find(f);
            if (found == bySource.end()) {
                roles.lines.push_back("clip file not imported: " + f);
                continue;
            }
            if (found->second.size() != 1) roles.lines.push_back(f + " imported " + std::to_string(found->second.size()) + " times");
            const JValue& item = *found->second.front().v;
            bool off = false;
            const double pos = item["position_qn"].d(), endQn = item["end_qn"].d();
            const auto pt = toTick(pos, ppq, off);
            const auto et = toTick(endQn, ppq, off);
            if (pt != start || off)
                clips.lines.push_back(f + ": item starts at " + qnTick(pt, ppq) + (off ? " off grid" : "") + ", declared start " +
                                      qnTick(start, ppq));
            if (et > end) clips.lines.push_back(f + ": item ends at " + num(endQn) + ", after the declared end " + qnTick(end, ppq));
            else if (et < end)
                trim.lines.push_back("clip " + cname + " " + f + ": item ends at " + num(endQn) + ", declared end " +
                                     num(static_cast<double>(end) / ppq) + " (trimmed by " + std::to_string(end - et) + " ticks)");
            const auto clip = oracle::parseSmf(oracle::readFileBytes(packDir + "/" + f));
            std::vector<Note> fn;
            for (std::size_t k = 1; k < clip.tracks.size(); ++k) {
                auto v = fileNotes(clip.tracks[k], ppq, start);
                fn.insert(fn.end(), v.begin(), v.end());
            }
            std::sort(fn.begin(), fn.end());
            noteDiff(f, fn, hostNotes(item, ppq), clips.lines);
        }
    }
    for (const auto& [src, items] : bySource) {
        const auto k = known.find(src);
        if (k == known.end()) roles.lines.push_back("unknown source: " + src);
        else if (!k->second) roles.lines.push_back("song file imported with the stems: " + src);
    }

    // ---- one conductor
    const JValue& markers = rep["tempo_timesig_markers"];
    std::vector<std::int64_t> declared;
    for (const JValue& t : pack["tempos"].arr) {
        const std::int64_t tick = t["tick"].i();
        const double bpm = 60e6 / static_cast<double>(t["us_per_quarter"].i());
        declared.push_back(tick);
        int n = 0;
        for (const JValue& m : markers.arr) {
            bool off = false;
            if (toTick(m["qn"].d(), ppq, off) == tick && !off && std::fabs(m["bpm"].d() - bpm) <= 1e-3) ++n;
        }
        if (n != 1)
            conductor.lines.push_back("tempo " + num(std::round(bpm * 1e6) / 1e6) + " BPM at " + num(static_cast<double>(tick) / ppq) +
                                      " QN appears " + std::to_string(n) + " times");
    }
    for (const JValue& t : pack["meters"].arr) {
        const std::int64_t tick = t["tick"].i();
        const auto nu = t["numerator"].i(), de = t["denominator"].i();
        declared.push_back(tick);
        int n = 0;
        for (const JValue& m : markers.arr) {
            bool off = false;
            if (toTick(m["qn"].d(), ppq, off) == tick && !off && m["timesig_num"].i() == nu && m["timesig_den"].i() == de) ++n;
        }
        if (n != 1)
            conductor.lines.push_back("meter " + std::to_string(nu) + "/" + std::to_string(de) + " at " +
                                      num(static_cast<double>(tick) / ppq) + " QN appears " + std::to_string(n) + " times");
    }
    for (const JValue& m : markers.arr) {
        bool off = false;
        const auto t = toTick(m["qn"].d(), ppq, off);
        if (off || std::find(declared.begin(), declared.end(), t) == declared.end())
            conductor.lines.push_back("extra marker at " + num(m["qn"].d()) + " QN");
    }

    int differ = 0, info = 0;
    for (const Result* r : {&roles, &origin, &clips, &trim, &conductor}) {
        if (r->lines.empty()) {
            std::cout << r->name << " agree\n";
        } else if (r->info) {
            ++info;
            std::cout << r->name << " info - " << join(r->lines) << "\n";
        } else {
            ++differ;
            std::cout << r->name << " DIFFER - " << join(r->lines) << "\n";
        }
    }
    std::cout << "pack placement: checks=5 differ=" << differ << " info=" << info << "\n";
    return differ == 0 ? 0 : 1;
}

}  // namespace

int main(int argc, char** argv) {
    if (argc != 3) {
        std::cout << "usage: mg_oracle_daw_pack PACKDIR REPORT\n";
        return 2;
    }
    try {
        return run(argv[1], argv[2]);
    } catch (const std::exception& ex) {
        std::cout << "pack placement: cannot check: " << ex.what() << "\n";
        return 1;
    }
}
