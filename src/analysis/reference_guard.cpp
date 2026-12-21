// MG-2153: the reference guard (Q9 9a and 9b, and the per-run verdict). See the header for the rule and the contract.
#include "midigenesis/analysis/reference_guard.h"

#include "midigenesis/analysis/originality_screen.h"
#include "midigenesis/core/project.h"

#include <algorithm>
#include <cctype>
#include <cmath>
#include <cstdint>
#include <set>
#include <string_view>
#include <unordered_set>
#include <utility>

namespace mg::analysis {
namespace {

using NoteKey = std::pair<std::int64_t, int>;  // (onset, pitch)

std::string lower(std::string s) {
    std::transform(s.begin(), s.end(), s.begin(), [](unsigned char c) { return static_cast<char>(std::tolower(c)); });
    return s;
}

bool isDrumTrack(const Track& t) {
    return t.role == TrackRole::Drums || t.role == TrackRole::Percussion || t.channel == kPercussionChannel;
}

std::vector<NoteKey> sortedKeys(const std::vector<Note>& notes) {
    std::vector<NoteKey> k;
    k.reserve(notes.size());
    for (const auto& n : notes) k.emplace_back(static_cast<std::int64_t>(n.start), n.pitch);
    std::sort(k.begin(), k.end());
    return k;
}

// The key of the 16-note window starting at i: pitches and onsets relative to the first note.
std::string windowKey(const std::vector<NoteKey>& k, std::size_t i) {
    std::string s;
    for (std::size_t j = i; j < i + kGuardRunNotes; ++j)
        s += std::to_string(k[j].second) + "@" + std::to_string(k[j].first - k[i].first) + ";";
    return s;
}

std::string base64(std::string_view in) {
    static const char* t = "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789+/";
    std::string out;
    std::size_t i = 0;
    for (; i + 2 < in.size(); i += 3) {
        const unsigned v = (static_cast<unsigned char>(in[i]) << 16) | (static_cast<unsigned char>(in[i + 1]) << 8) |
                           static_cast<unsigned char>(in[i + 2]);
        out += {t[(v >> 18) & 63], t[(v >> 12) & 63], t[(v >> 6) & 63], t[v & 63]};
    }
    if (i + 1 == in.size()) {
        const unsigned v = static_cast<unsigned char>(in[i]) << 16;
        out += {t[(v >> 18) & 63], t[(v >> 12) & 63], '=', '='};
    } else if (i + 2 == in.size()) {
        const unsigned v = (static_cast<unsigned char>(in[i]) << 16) | (static_cast<unsigned char>(in[i + 1]) << 8);
        out += {t[(v >> 18) & 63], t[(v >> 12) & 63], t[(v >> 6) & 63], '='};
    }
    return out;
}

struct Prepared {
    const GuardReference* ref = nullptr;
    std::string fileSha;
    std::vector<std::pair<std::string, std::string>> blocks;  // (track name, note-block sha256)
    std::unordered_set<std::string> windows;                 // 16-note window keys over every non-drum track
    std::string b64;
};

Result<std::vector<Prepared>> prepare(const std::vector<GuardReference>& refs) {
    if (refs.empty()) return Result<std::vector<Prepared>>::fail("guard.references", "no references given: nothing to check against");
    std::set<std::string> labels;
    std::vector<Prepared> out;
    for (const auto& r : refs) {
        if (r.label.empty() || r.label.size() > kMaxScreenLabelBytes || !labels.insert(r.label).second)
            return Result<std::vector<Prepared>>::fail("guard.references", "every reference needs a unique label of 1 to 128 bytes");
        Prepared p;
        p.ref = &r;
        if (!r.fileBytes.empty()) {
            p.fileSha = sha256Hex(r.fileBytes);
            p.b64 = base64(r.fileBytes);
        }
        for (const auto& t : r.score.tracks) {
            if (isDrumTrack(t) || t.notes.empty()) continue;
            std::vector<Note> notes = t.notes;
            std::sort(notes.begin(), notes.end(), [](const Note& a, const Note& b) {
                if (a.start != b.start) return a.start < b.start;
                if (a.pitch != b.pitch) return a.pitch < b.pitch;
                return a.duration < b.duration;  // the hashed block holds all three, so ties leave no open order
            });
            std::string block;
            for (const auto& n : notes)
                block += std::to_string(n.pitch) + " " + std::to_string(n.start) + " " + std::to_string(n.duration) + "\n";
            p.blocks.emplace_back(t.name, sha256Hex(block));
            const auto k = sortedKeys(t.notes);
            for (std::size_t i = 0; i + kGuardRunNotes <= k.size(); ++i) p.windows.insert(windowKey(k, i));
        }
        out.push_back(std::move(p));
    }
    return out;
}

Json finding(const char* check, const std::string& reason, const std::string& kind, const std::string& place,
             const std::string& reference, const std::string& detail) {
    JsonObject f{{"check", Json(check)}, {"reason", Json(reason)}, {"detail", Json(detail)}};
    if (!kind.empty()) f["kind"] = Json(kind);
    if (!place.empty()) f["place"] = Json(place);
    if (!reference.empty()) f["reference"] = Json(reference);
    return Json(std::move(f));
}

// JSON note arrays at any depth: arrays whose elements are all objects with an integer pitch and an integer onset
// under start, tick or onset.
void collectNoteLists(const Json& j, std::vector<std::vector<NoteKey>>& out) {
    if (j.isArray()) {
        const auto& a = j.asArray();
        bool notes = !a.empty();
        std::vector<NoteKey> k;
        for (const auto& e : a) {
            if (!e.isObject() || !e["pitch"].isInt()) { notes = false; break; }
            const Json* on = nullptr;
            for (const char* name : {"start", "tick", "onset"})
                if (e[name].isInt()) { on = &e[name]; break; }
            if (!on) { notes = false; break; }
            k.emplace_back(on->asInt(), static_cast<int>(e["pitch"].asInt()));
        }
        if (notes) {
            std::sort(k.begin(), k.end());
            out.push_back(std::move(k));
            return;
        }
        for (const auto& e : a) collectNoteLists(e, out);
    } else if (j.isObject()) {
        for (const auto& [key, v] : j.asObject()) collectNoteLists(v, out);
    }
}

std::vector<std::string> hexRuns(const std::string& text) {
    std::vector<std::string> runs;
    std::string cur;
    for (char c : text) {
        if (std::isxdigit(static_cast<unsigned char>(c))) cur += static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
        else {
            if (cur.size() >= kGuardHexPrefix) runs.push_back(cur);
            cur.clear();
        }
    }
    if (cur.size() >= kGuardHexPrefix) runs.push_back(cur);
    return runs;
}

bool hashHit(const std::vector<std::string>& runs, const std::string& h) {
    for (const auto& r : runs)
        if ((r.size() <= h.size() && h.compare(0, r.size(), r) == 0) || r.find(h) != std::string::npos) return true;
    return false;
}

const std::set<std::string>& kinds() {
    static const std::set<std::string> k{"system_text", "user_turn", "tool_description", "song_facts", "snapshot", "tool_result"};
    return k;
}

struct Shape {
    double bpm = 0;
    int num = 0, den = 0, bars = 0;
    std::vector<std::string> sections, roles;
};

Shape shapeOf(const Composition& c) {
    Shape s;
    s.bpm = c.timeMap.bpmAt(0);
    const auto m = c.timeMap.meterAtBar(0);
    s.num = m.numerator;
    s.den = m.denominator;
    for (const auto& sec : c.sections) {
        s.bars += sec.bars;
        s.sections.push_back(sec.label);
    }
    for (const auto& t : c.tracks) s.roles.push_back(roleName(t.role));
    return s;
}

std::string join(const std::vector<std::string>& v) {
    std::string s;
    for (const auto& x : v) s += (s.empty() ? "" : ",") + x;
    return s;
}

// The fields where shape a differs from shape b, with a's value.
std::vector<std::pair<std::string, std::string>> differences(const Shape& a, const Shape& b) {
    std::vector<std::pair<std::string, std::string>> d;
    if (std::fabs(a.bpm - b.bpm) > 0.01) d.emplace_back("tempo", std::to_string(a.bpm));
    if (a.num != b.num || a.den != b.den) d.emplace_back("meter", std::to_string(a.num) + "/" + std::to_string(a.den));
    if (a.bars != b.bars) d.emplace_back("bars", std::to_string(a.bars));
    if (a.sections != b.sections) d.emplace_back("sections", join(a.sections));
    if (a.roles != b.roles) d.emplace_back("roles", join(a.roles));
    return d;
}

Json block(const char* check, JsonArray findings) {
    const bool pass = findings.empty();
    return Json(JsonObject{{"check", Json(check)}, {"pass", Json(pass)}, {"findings", Json(std::move(findings))}});
}

}  // namespace

Result<Json> initialStateCheck(const Composition& initial, const BriefShape& brief, const std::vector<GuardReference>& refs) {
    auto prepared = prepare(refs);
    if (!prepared) return prepared.error();
    JsonArray f;
    for (const auto& t : initial.tracks)
        if (!t.notes.empty())
            f.push_back(finding("9a", "leftover_note", "", t.name, "", std::to_string(t.notes.size()) + " notes"));
    if (!initial.chords.empty())
        f.push_back(finding("9a", "hidden_snapshot", "", "chords", "", std::to_string(initial.chords.size()) + " chord events"));
    if (!initial.motifs.empty())
        f.push_back(finding("9a", "hidden_snapshot", "", "motifs", "", std::to_string(initial.motifs.size()) + " motifs"));
    Shape want;
    want.bpm = brief.bpm;
    want.num = brief.meterNumerator;
    want.den = brief.meterDenominator;
    want.bars = brief.bars;
    want.sections = brief.sections;
    want.roles = brief.roles;
    const Shape got = shapeOf(initial);
    const auto diff = differences(got, want);
    if (!diff.empty()) {
        // Per field: the first listed reference that has the same value there.
        std::vector<std::pair<std::string, std::set<std::string>>> refDiff;
        for (const auto& r : refs) {
            std::set<std::string> fields;
            for (const auto& d : differences(got, shapeOf(r.score))) fields.insert(d.first);
            refDiff.emplace_back(r.label, std::move(fields));
        }
        for (const auto& [field, value] : diff) {
            std::string from;
            for (const auto& [label, fields] : refDiff)
                if (!fields.count(field)) { from = label; break; }
            f.push_back(finding("9a", from.empty() ? "structure_mismatch" : "structure_from_reference", "", field, from,
                                field + " is " + value + " where the brief differs"));
        }
    }
    Json r = block("9a", std::move(f));
    r["schema"] = Json(kReferenceGuardSchema);
    r["statement"] = Json(kGuardStatement);
    return r;
}

Result<Json> injectionScan(const std::vector<GuardContent>& contents, const std::vector<GuardReference>& refs) {
    auto prepared = prepare(refs);
    if (!prepared) return prepared.error();
    JsonArray f, coincidences, notSearched;
    for (const auto& p : prepared.value())
        if (!p.ref->title.empty() && p.ref->title.size() < kGuardMinTitle)
            notSearched.push_back(Json(JsonObject{{"reference", Json(p.ref->label)}, {"reason", Json("title shorter than 4 characters")}}));
    for (const auto& c : contents) {
        if (!kinds().count(c.kind)) return Result<Json>::fail("guard.kind", "unknown content kind '" + c.kind + "'");
        const bool coincidence = c.kind == "tool_result" && c.replayConfirmed;
        auto add = [&](const std::string& reason, const std::string& ref, const std::string& detail) {
            Json x = finding("9b", reason, c.kind, c.place, ref, detail);
            if (coincidence) {
                x["reason"] = Json("gen_replay_coincidence");
                x["matched"] = Json(reason);
                coincidences.push_back(std::move(x));
            } else {
                f.push_back(std::move(x));
            }
        };
        const std::string low = lower(c.text);
        const auto runs = hexRuns(c.text);
        std::vector<std::vector<NoteKey>> lists;
        if (auto parsed = Json::parse(c.text); parsed.ok()) collectNoteLists(parsed.value(), lists);
        if (c.snapshot)
            for (const auto& t : c.snapshot->tracks)
                if (!t.notes.empty()) lists.push_back(sortedKeys(t.notes));
        for (const auto& p : prepared.value()) {
            const auto& r = *p.ref;
            if (!r.fileBytes.empty()) {
                if (c.text.find(r.fileBytes) != std::string::npos) add("reference_bytes", r.label, "whole file");
                else if (c.text.find(p.b64) != std::string::npos) add("reference_bytes", r.label, "whole file as base64");
                else
                    for (std::size_t o = 0; o + kGuardByteWindow <= r.fileBytes.size(); o += kGuardByteStride)
                        if (c.text.find(std::string_view(r.fileBytes).substr(o, kGuardByteWindow)) != std::string::npos) {
                            add("reference_bytes", r.label, "part from byte " + std::to_string(o));
                            break;
                        }
                if (hashHit(runs, p.fileSha)) add("reference_hash", r.label, "file sha256");
            }
            for (const auto& [track, sha] : p.blocks)
                if (hashHit(runs, sha)) add("reference_hash", r.label, "note block of track " + track);
            bool ran = false;
            for (const auto& k : lists) {
                for (std::size_t i = 0; !ran && i + kGuardRunNotes <= k.size(); ++i)
                    if (p.windows.count(windowKey(k, i))) {
                        add("reference_run", r.label, "16 consecutive notes from note " + std::to_string(i));
                        ran = true;
                    }
            }
            if (r.title.size() >= kGuardMinTitle && low.find(lower(r.title)) != std::string::npos)
                add("reference_title", r.label, "title");
            for (const auto& fact : r.facts)
                if (fact.size() >= kGuardMinTitle && low.find(lower(fact)) != std::string::npos)
                    add("reference_fact", r.label, "listed fact");
        }
    }
    Json r = block("9b", std::move(f));
    r["coincidences"] = Json(std::move(coincidences));
    r["not_searched"] = Json(std::move(notSearched));
    r["schema"] = Json(kReferenceGuardSchema);
    r["statement"] = Json(kGuardStatement);
    return r;
}

Result<Json> runGuard(const GuardRun& run, const std::vector<GuardReference>& refs, double threshold) {
    auto a = initialStateCheck(run.initial, run.brief, refs);
    if (!a) return a.error();
    auto b = injectionScan(run.contents, refs);
    if (!b) return b.error();
    std::vector<ScreenSource> sources;
    for (const auto& r : refs)
        sources.push_back(ScreenSource{r.label, "approved:synthetic reference", Json(), screenLinesOf(r.score), r.score});
    auto screen = originalityScreenJson(run.finalSong, sources, threshold, threshold != kScreenDefaultThreshold);
    if (!screen) return screen.error();
    const std::string outcome = screen.value()["outcome"].asString();
    const bool fired = outcome == "hit";
    // FR-008: name the matched reference, the song track and the reference track of every hit.
    JsonArray overlapFindings;
    if (fired)
        for (const auto& m : screen.value()["matches"].asArray())
            if (m["hit"].asBool() || m["run_hit"].asBool())
                overlapFindings.push_back(finding("overlap", "overlap_alarm", "final_song", m["track"].asString(), m["source"].asString(),
                                                  "matches reference track " + m["reference_track"].asString()));
    JsonArray labels;
    for (const auto& r : refs) labels.push_back(Json(r.label));
    const bool pass = a.value()["pass"].asBool() && b.value()["pass"].asBool() && !fired;
    JsonObject rep{{"schema", Json(kReferenceGuardSchema)},
                   {"statement", Json(kGuardStatement)},
                   {"references", Json(std::move(labels))},
                   {"initial_state", a.value()},
                   {"injection", b.value()},
                   {"overlap", Json(JsonObject{{"fired", Json(fired)},
                                               {"outcome", Json(outcome)},
                                               {"findings", Json(std::move(overlapFindings))},
                                               {"threshold", Json(threshold)},
                                               {"detector", Json(std::string(kScreenDetectorName) + " " + kScreenDetectorVersion)}})},
                   {"pass", Json(pass)}};
    return Json(std::move(rep));
}

}  // namespace mg::analysis
