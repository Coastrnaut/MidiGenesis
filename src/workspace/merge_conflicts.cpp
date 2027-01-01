// Three-way conflict contract (MG-385). See include/midigenesis/workspace/merge_conflicts.h.
#include "midigenesis/workspace/merge_conflicts.h"

#include <algorithm>
#include <cmath>
#include <map>
#include <set>
#include <sstream>

#include "midigenesis/analysis/metric_registry.h"
#include "midigenesis/core/provenance_rights.h"
#include "midigenesis/orchestration/lock_check.h"
#include "midigenesis/theory/checkers.h"
#include "midigenesis/workspace/document_bridge.h"
#include "midigenesis/workspace/plan_bridge.h"
#include "midigenesis/orchestration/state.h"

namespace mg::ws {

std::string_view conflictChoiceName(ConflictChoice c) {
    switch (c) {
        case ConflictChoice::KeepCurrent: return "keep_current";
        case ConflictChoice::TakeIncoming: return "take_incoming";
        case ConflictChoice::TakeBase: return "take_base";
        case ConflictChoice::Manual: return "manual";
    }
    return "keep_current";
}

std::string conflictReasonText(const std::string& r) {
    if (r == "both_changed") return "Changed differently on both branches since they split.";
    if (r == "delete_modify") return "Removed on one branch and changed on the other.";
    if (r == "add_add") return "Added differently on both branches.";
    if (r == "locked") return "Locked on the target branch; unlock it there first to take the incoming change.";
    if (r == "plan_not_merged") return "Plans are never merged; the target keeps its plan.";
    if (r == "missing_track") return "Its track is not part of the merged result.";
    if (r == "left_behind_earlier") return "An earlier merge left this behind; keep current leaves it out for good.";
    return r;
}

namespace {

std::string conflictKey(const MergeConflict& c) { return std::string(mergeItemKindName(c.kind)) + ":" + c.identity; }

bool keepOnly(MergeItemKind k) { return k == MergeItemKind::Plan; }

}  // namespace

std::string describeMergeValue(MergeItemKind kind, const MergeValue& v) {
    std::ostringstream s;
    switch (kind) {
        case MergeItemKind::Note:
            if (!v.note) return "(absent)";
            s << "pitch " << v.note->pitch << ", start " << v.note->start << ", length " << v.note->duration << ", velocity "
              << v.note->velocity << ", track " << v.noteTrack << (v.note->locked ? ", locked" : "");
            return s.str();
        case MergeItemKind::Track:
            if (!v.track) return "(absent)";
            s << "'" << v.track->name << "', channel " << v.track->channel + 1 << ", program " << v.track->program
              << (v.track->muted ? ", muted" : "") << (v.track->locked ? ", locked" : "");
            return s.str();
        case MergeItemKind::Chord:
            if (!v.chord) return "(absent)";
            s << v.chord->symbol << " for " << v.chord->duration << " ticks" << (v.chord->locked ? ", locked" : "");
            return s.str();
        case MergeItemKind::Section:
            if (!v.section) return "(absent)";
            s << v.section->label << " (" << v.section->type << "), " << v.section->bars << " bars" << (v.section->locked ? ", locked" : "");
            return s.str();
        case MergeItemKind::Constraint:
            if (!v.constraint) return "(absent)";
            s << (v.constraint->hard ? "hard: " : "soft: ") << v.constraint->value;
            return s.str();
        case MergeItemKind::Plan:
            if (!v.planHash) return "(absent)";
            return "plan " + v.planHash->substr(0, std::min<std::size_t>(v.planHash->size(), 24));
    }
    return "(absent)";
}

namespace {
// MG-3557: the value of a whole track ends with the number of its notes, so the person sees what is kept or lost.
std::string withNoteCount(std::string text, const Composition& version, const std::string& identity) {
    for (const Track& t : version.tracks)
        if (std::to_string(t.id) == identity) text += ", " + std::to_string(t.notes.size()) + (t.notes.size() == 1 ? " note" : " notes");
    return text;
}
}  // namespace

std::vector<ConflictRow> conflictRows(const StagedMerge& staged) {
    std::vector<ConflictRow> rows;
    for (const auto& c : staged.conflicts) {
        ConflictRow r;
        r.key = conflictKey(c);
        r.kind = c.kind;
        switch (c.kind) {
            case MergeItemKind::Note: {
                StableId track = c.current.note ? c.current.noteTrack : c.incoming.note ? c.incoming.noteTrack : c.base.noteTrack;
                r.title = "Note " + c.identity + " (track " + std::to_string(track) + ")";
                break;
            }
            case MergeItemKind::Track: r.title = "Track " + c.identity; break;
            case MergeItemKind::Chord: r.title = "Chord at tick " + c.identity; break;
            case MergeItemKind::Section: r.title = "Section at bar " + std::to_string(std::stoi(c.identity) + 1); break;
            case MergeItemKind::Constraint: r.title = "Constraint " + c.identity; break;
            case MergeItemKind::Plan: r.title = "Plan"; break;
        }
        r.reason = c.reason;
        r.reasonText = conflictReasonText(c.reason);
        r.baseText = describeMergeValue(c.kind, c.base);
        r.currentText = describeMergeValue(c.kind, c.current);
        r.incomingText = describeMergeValue(c.kind, c.incoming);
        if (isWholeTrackConflict(c)) {
            r.baseText = withNoteCount(r.baseText, staged.base.score, c.identity);
            r.currentText = withNoteCount(r.currentText, staged.current.score, c.identity);
            r.incomingText = withNoteCount(r.incomingText, staged.incoming.score, c.identity);
        }
        r.options = {ConflictChoice::KeepCurrent};
        if (isWholeTrackConflict(c) || (!keepOnly(c.kind) && c.reason != "locked")) {
            // MG-3557 amendment 001: only the answers that leave locked music as it is
            if (c.incomingFits) r.options.push_back(ConflictChoice::TakeIncoming);
            if (c.baseFits) r.options.push_back(ConflictChoice::TakeBase);
            if (c.incomingFits) r.options.push_back(ConflictChoice::Manual);  // what was typed is checked when it is applied
        }
        rows.push_back(std::move(r));
    }
    return rows;
}

namespace {
bool valueKindMatches(MergeItemKind k, const MergeValue& v) {
    const int set = (v.note ? 1 : 0) + (v.track ? 1 : 0) + (v.chord ? 1 : 0) + (v.section ? 1 : 0) + (v.constraint ? 1 : 0) +
                    (v.planHash ? 1 : 0);
    if (set == 0) return true;  // absent = remove the item
    if (set > 1) return false;
    switch (k) {
        case MergeItemKind::Note: return v.note.has_value();
        case MergeItemKind::Track: return v.track.has_value();
        case MergeItemKind::Chord: return v.chord.has_value();
        case MergeItemKind::Section: return v.section.has_value();
        case MergeItemKind::Constraint: return v.constraint.has_value();
        case MergeItemKind::Plan: return false;
    }
    return false;
}
}  // namespace

namespace {
// MG-3559: a note of the other version that came with its whole track and got one more new number is remembered with that one.
void rememberCopies(StagedMerge& merge, const std::vector<WholeTrackAnswer>& answers, const std::vector<std::pair<StableId, StableId>>& copies) {
    std::set<StableId> fromIncoming;
    for (const WholeTrackAnswer& answer : answers)
        if (answer.value && answer.side == MergeSide::Incoming)
            for (const Note& n : answer.value->notes) fromIncoming.insert(n.id);
    for (const auto& [number, copy] : copies) {
        if (!fromIncoming.count(number)) continue;
        StableId there = number;  // its number in the other version
        for (const auto& [from, to] : merge.numbers)
            if (to == number) there = from;
        merge.numbers[there] = copy;
    }
}

// MG-4155 (FR-002): an answer never sets or clears a lock. Every track, note, chord and section of the result takes the lock flag it
// has in the current version, and an item the current version does not have comes unlocked; so "take base" cannot bring back the
// common version's lock, and a typed value cannot add one (tracks and notes by number, chords by start, sections by start bar).
void keepSongLockFlags(Composition& result, const Composition& current) {
    std::map<StableId, bool> tracks, notes;
    std::map<Tick, bool> chords;
    std::map<int, bool> sections;
    for (const Track& t : current.tracks) {
        tracks[t.id] = t.locked;
        for (const Note& n : t.notes) notes[n.id] = n.locked;
    }
    for (const ChordEvent& c : current.chords) chords[c.start] = c.locked;
    for (const Section& s : current.sections) sections[s.startBar] = s.locked;
    auto flag = [](const auto& known, const auto& key) {
        const auto it = known.find(key);
        return it != known.end() && it->second;
    };
    for (Track& t : result.tracks) {
        t.locked = flag(tracks, t.id);
        for (Note& n : t.notes) n.locked = flag(notes, n.id);
    }
    for (ChordEvent& c : result.chords) c.locked = flag(chords, c.start);
    for (Section& s : result.sections) s.locked = flag(sections, s.startBar);
}
}  // namespace

Result<StagedMerge> resolveConflicts(const StagedMerge& staged, const std::vector<ConflictResolution>& resolutions) {
    auto bad = [](std::string m) { return Error{"ws.merge.resolution", std::move(m)}; };
    std::map<std::string, const ConflictResolution*> byKey;
    for (const auto& r : resolutions) {
        if (byKey.count(r.key)) return bad("conflict " + r.key + " is resolved twice");
        byKey[r.key] = &r;
    }
    const auto rows = conflictRows(staged);
    for (const auto& r : resolutions) {
        bool known = false;
        for (const auto& row : rows) known = known || row.key == r.key;
        if (!known) return bad("there is no conflict " + r.key);
    }
    RevisionEnvelope result = staged.proposed;
    std::map<StableId, MergeSide> trackAnswers;
    StagedMerge out = staged;
    // MG-3557 amendment 001: first the answers about single items, then the whole tracks. A note that belongs into a whole track is only
    // taken out of where it is; the track brings it.
    std::vector<WholeTrackAnswer> wholeTracks;
    std::set<StableId> wholeIds;
    for (const MergeConflict& c : staged.conflicts)
        if (isWholeTrackConflict(c)) wholeIds.insert(std::stoull(c.identity));
    std::vector<MergeValue> broughtByTrack;
    for (std::size_t k = 0; k < staged.conflicts.size(); ++k) {
        const MergeConflict& c = staged.conflicts[k];
        const ConflictRow& row = rows[k];
        auto it = byKey.find(row.key);
        if (it == byKey.end()) return bad("conflict " + row.key + " has no resolution");
        const ConflictResolution& r = *it->second;
        if (std::find(row.options.begin(), row.options.end(), r.choice) == row.options.end())
            return bad(std::string(conflictChoiceName(r.choice)) + " is not allowed for " + row.key);
        const MergeValue* chosen = nullptr;
        switch (r.choice) {
            case ConflictChoice::KeepCurrent: chosen = &c.current; break;
            case ConflictChoice::TakeIncoming: chosen = &c.incoming; break;
            case ConflictChoice::TakeBase: chosen = &c.base; break;
            case ConflictChoice::Manual:
                if (!r.manual || !valueKindMatches(c.kind, *r.manual)) return bad("the manual value for " + row.key + " is not a " + std::string(mergeItemKindName(c.kind)));
                chosen = &*r.manual;
                break;
        }
        if (c.kind == MergeItemKind::Track) {
            MergeSide side = MergeSide::Current;
            if (r.choice == ConflictChoice::TakeIncoming) side = MergeSide::Incoming;
            if (r.choice == ConflictChoice::TakeBase) side = MergeSide::Base;
            // a value typed by hand starts from the current version, or from the other one when only that one has the track
            if (r.choice == ConflictChoice::Manual && !c.current.track && c.incoming.track) side = MergeSide::Incoming;
            trackAnswers[std::stoull(c.identity)] = side;
            if (isWholeTrackConflict(c)) {
                WholeTrackAnswer answer = wholeTrackAnswer(staged, std::stoull(c.identity), side);
                if (r.choice == ConflictChoice::Manual) {
                    answer.removedByHand = !chosen->track;
                    std::vector<Note> notes = answer.value ? std::move(answer.value->notes) : std::vector<Note>{};
                    answer.value = chosen->track;
                    if (answer.value) {
                        answer.value->id = answer.track;
                        answer.value->notes = std::move(notes);
                    }
                }
                wholeTracks.push_back(std::move(answer));
                continue;
            }
        }
        if (c.kind == MergeItemKind::Note && chosen->note && wholeIds.count(chosen->noteTrack)) {
            broughtByTrack.push_back(*chosen);
            (void)applyMergeValue(result, c.kind, c.identity, MergeValue{});
            continue;
        }
        if (auto s = applyMergeValue(result, c.kind, c.identity, *chosen); !s.ok()) return s.error();
    }
    // MG-4036: an answer that takes something of another version takes its origin too. A value set by hand may start from the
    // other version's track, so it counts as one.
    for (const auto& r : resolutions) {
        if (r.choice == ConflictChoice::TakeIncoming || r.choice == ConflictChoice::Manual) keepImportOrigin(result.score, staged.incoming.score);
        if (r.choice == ConflictChoice::TakeBase) keepImportOrigin(result.score, staged.base.score);
    }
    for (const MergeValue& wanted : broughtByTrack) {
        const auto answer = std::find_if(wholeTracks.begin(), wholeTracks.end(), [&](const WholeTrackAnswer& a) { return a.track == wanted.noteTrack; });
        const auto& track = answer->value;
        if (track && std::find(track->notes.begin(), track->notes.end(), *wanted.note) != track->notes.end()) continue;
        std::string name;
        for (const Composition* song : {&staged.current.score, &staged.incoming.score, &staged.base.score})
            for (const Track& t : song->tracks)
                if (t.id == wanted.noteTrack && name.empty()) name = t.name;
        return bad("the answer for note " + std::to_string(wanted.note->id) + " puts it into track '" + name +
                   "', but the answer for that track does not have this note; choose another answer for one of them");
    }
    const auto copies = placeWholeTracks(result, staged, wholeTracks);
    out.renumbered = newNumbersIn(result.score, staged);
    out.renumbered.insert(out.renumbered.end(), copies.begin(), copies.end());
    rememberCopies(out, wholeTracks, copies);
    rememberNumbers(result.score, numbersAfterMerge(staged.current.score, staged.incoming.score, out.numbers, out.numbersOf));
    setTrackFacts(result.score, staged, trackAnswers);  // MG-3552, MG-2232
    keepSongLockFlags(result.score, staged.current.score);  // MG-4155
    // MG-4112: the plan of a song from a project file is text in the song; the staged version may already have stored it as a plan
    // and taken the text out. This version starts from the current one again, so it needs the text again.
    if (const auto text = staged.current.score.metadata.find(kPlanMirrorKey);
        staged.current.planState == PlanState::None && text != staged.current.score.metadata.end())
        result.score.metadata[kPlanMirrorKey] = text->second;
    auto env = envelopeWithScore(staged.current, result.score, "merge with resolved conflicts");
    if (!env.ok()) return env.error();
    RevisionEnvelope finalEnv = std::move(env).take();
    if (result.constraints != staged.current.constraints) {
        auto with = withConstraints(finalEnv, result.constraints);
        if (!with.ok()) return with.error();
        finalEnv = std::move(with).take();
    }
    const auto violations = orch::lockViolations(staged.current.score, finalEnv.score);
    if (!violations.empty()) return Error{"ws.merge.locked", "the choices would change locked material: " + orch::lockKeyInWords(staged.current.score, finalEnv.score, violations.front())};
    if (auto st = orch::checkHeardAsBefore(staged.current.score, finalEnv.score); !st.ok()) return Error{"ws.merge.locked", st.error().message};  // MG-3561
    out.proposed = std::move(finalEnv);
    out.conflicts.clear();
    for (const auto& r : resolutions) out.resolved.push_back(r.key + "=" + std::string(conflictChoiceName(r.choice)));
    // MG-4263 (FR-006): every answered question is settled, whatever the answer. Not one that could only be answered with "keep current"
    // (a locked item): that was no choice. It stays in the other version (FR-010) and is asked again. The answer about a whole track
    // covers all its notes.
    std::set<std::string> settled(out.settled.begin(), out.settled.end()), answered, rest(out.rest.begin(), out.rest.end());
    const auto settle = [&](const std::string& item, ConflictChoice choice) {
        settled.insert(item);
        if (choice != ConflictChoice::TakeIncoming) answered.insert(item);
    };
    for (const MergeConflict& c : staged.conflicts) {
        const ConflictChoice choice = byKey.at(conflictKey(c))->choice;
        if (choice == ConflictChoice::TakeBase || choice == ConflictChoice::Manual) out.ownRecord = true;
        if (c.kind == MergeItemKind::Plan) continue;
        if (choice == ConflictChoice::KeepCurrent && (c.reason == "locked" || !c.incomingFits)) {
            const std::string item = conflictKey(c);
            rest.insert(item);
            if (std::none_of(out.leftOut.begin(), out.leftOut.end(), [&](const MergeLeftOut& l) { return l.part == item; }))
                out.leftOut.push_back({item, "locked"});
            continue;
        }
        settle(conflictKey(c), choice);
        if (!isWholeTrackConflict(c)) continue;
        for (const Composition* song : {&staged.base.score, &staged.current.score, &staged.incoming.score})
            for (const Track& t : song->tracks)
                if (std::to_string(t.id) == c.identity)
                    for (const Note& n : t.notes) settle("note:" + std::to_string(n.id), choice);
    }
    out.settled.assign(settled.begin(), settled.end());
    out.answered.assign(answered.begin(), answered.end());
    out.rest.assign(rest.begin(), rest.end());
    std::sort(out.leftOut.begin(), out.leftOut.end(),
              [](const MergeLeftOut& a, const MergeLeftOut& b) { return a.part != b.part ? a.part < b.part : a.reason < b.reason; });
    return out;
}

// ---- MG-745 semantic merge check ----

namespace {

std::string semanticKind(const std::string& rule) {
    if (rule == "metric.voice.crossing") return "register_collision";
    if (rule == "metric.voice.parallel_fifths") return "parallel_fifths";
    if (rule == "metric.voice.parallel_octaves_unisons") return "parallel_octaves";
    return {};
}

std::string semanticKey(const std::string& kind, Tick tick, const std::vector<StableId>& ids) {
    std::string k = "semantic:" + kind + ":" + std::to_string(tick) + ":";
    for (std::size_t i = 0; i < ids.size(); ++i) {
        if (i) k += "+";
        k += std::to_string(ids[i]);
    }
    return k;
}

void setParts(const Composition& c, const std::vector<int>& trackIndexes, SemanticFinding& f) {
    std::vector<std::pair<StableId, std::string>> parts;
    for (int i : trackIndexes) {
        if (i < 0 || static_cast<std::size_t>(i) >= c.tracks.size()) continue;
        const auto& t = c.tracks[static_cast<std::size_t>(i)];
        parts.emplace_back(t.id, t.name);
    }
    std::sort(parts.begin(), parts.end());
    parts.erase(std::unique(parts.begin(), parts.end()), parts.end());
    for (auto& [id, name] : parts) {
        f.tracks.push_back(id);
        f.trackNames.push_back(name);
    }
}

// Voice findings of one version, keyed (first finding per key kept).
std::map<std::string, SemanticFinding> voiceFindings(const Composition& c) {
    std::map<std::string, SemanticFinding> out;
    for (const auto& m : theory::checkVoiceLeadingMetric(c).findings) {
        const std::string kind = semanticKind(m.ruleId);
        if (kind.empty()) continue;
        if (m.witness["by_part"].asBool(false)) continue;  // MG-5031: reported by the theory check only; MG-5107 waits for the owner
        SemanticFinding f;
        f.kind = kind;
        f.rule = m.ruleId;
        f.tick = m.tick;
        f.bar = m.bar;
        f.beat = m.beat;
        setParts(c, m.tracks, f);
        f.evidence = m.witness;
        f.key = semanticKey(kind, f.tick, f.tracks);
        out.emplace(f.key, std::move(f));
    }
    return out;
}

}  // namespace

std::vector<SemanticFinding> semanticFindings(const StagedMerge& staged) {
    const Composition& target = staged.current.score;
    const Composition& candidate = staged.proposed.score;
    std::vector<SemanticFinding> out;
    const auto before = voiceFindings(target);
    for (auto& [key, f] : voiceFindings(candidate))
        if (!before.count(key)) out.push_back(f);

    // Chord fit: parts matched by name, present (pitched, non-percussion, with notes) in both versions; both need a
    // chord map.
    if (!target.chords.empty() && !candidate.chords.empty()) {
        const auto fitBefore = analysis::melodyChordFitByTrack(target, analysis::harmonicSettingsFrom(target));
        const auto fitAfter = analysis::melodyChordFitByTrack(candidate, analysis::harmonicSettingsFrom(candidate));
        std::map<std::string, double> shareBefore;
        for (const auto& t : fitBefore)
            if (t.notes > 0) shareBefore.emplace(t.track, t.chordToneTime);
        for (const auto& t : fitAfter) {
            if (t.notes == 0) continue;
            const auto it = shareBefore.find(t.track);
            if (it == shareBefore.end()) continue;
            if (!(it->second - t.chordToneTime > kChordFitDropThreshold)) continue;
            SemanticFinding f;
            f.kind = "chord_fit_drop";
            f.rule = "analysis.chord_fit";
            for (std::size_t i = 0; i < candidate.tracks.size(); ++i)
                if (candidate.tracks[i].name == t.track) {
                    setParts(candidate, {static_cast<int>(i)}, f);
                    break;
                }
            f.evidence = Json(JsonObject{{"before", Json(it->second)}, {"after", Json(t.chordToneTime)},
                                         {"threshold", Json(kChordFitDropThreshold)}});
            f.key = semanticKey(f.kind, f.tick, f.tracks);
            out.push_back(std::move(f));
        }
    }
    std::sort(out.begin(), out.end(), [](const SemanticFinding& a, const SemanticFinding& b) {
        if (a.tick != b.tick) return a.tick < b.tick;
        if (a.kind != b.kind) return a.kind < b.kind;
        return a.key < b.key;
    });
    return out;
}

std::string semanticFindingText(const SemanticFinding& f) {
    std::vector<std::string> parts;
    for (std::size_t i = 0; i < f.tracks.size(); ++i) {
        const std::string name = i < f.trackNames.size() ? f.trackNames[i] : std::string();
        parts.push_back(name.empty() ? "track " + std::to_string(f.tracks[i]) : name);
    }
    std::string joined;
    for (std::size_t i = 0; i < parts.size(); ++i) joined += (i == 0 ? "" : (i + 1 == parts.size() ? " and " : ", ")) + parts[i];
    if (joined.empty()) joined = "the parts";
    std::string head;
    if (f.kind == "chord_fit_drop") {
        const double before = f.evidence["before"].isNumber() ? f.evidence["before"].asDouble() : 0.0;
        const double after = f.evidence["after"].isNumber() ? f.evidence["after"].asDouble() : 0.0;
        const long pct = std::lround((before - after) * 100.0);
        head = "Chord fit of " + joined + " falls by " + std::to_string(pct) + "%";
    } else {
        const std::string what = f.kind == "parallel_fifths"      ? "Parallel fifths"
                                 : f.kind == "parallel_octaves"   ? "Parallel octaves"
                                 : f.kind == "register_collision" ? "Register collision"
                                                                  : "Musical clash";
        head = what + " between " + joined;
    }
    // Beat with at most two decimals, trailing zeros dropped.
    const long hundredths = std::lround(f.beat * 100.0);
    std::string beat = std::to_string(hundredths / 100);
    if (const long frac = hundredths % 100; frac != 0) {
        std::string d = (frac < 10 ? "0" : "") + std::to_string(frac);
        while (!d.empty() && d.back() == '0') d.pop_back();
        beat += "." + d;
    }
    return head + " at bar " + std::to_string(f.bar) + ", beat " + beat + ".";
}

Json semanticFindingJson(const SemanticFinding& f) {
    JsonArray ids, names;
    for (auto id : f.tracks) ids.push_back(Json(static_cast<std::uint64_t>(id)));
    for (const auto& n : f.trackNames) names.push_back(Json(n));
    return Json(JsonObject{{"kind", Json(f.kind)},
                           {"rule", Json(f.rule)},
                           {"key", Json(f.key)},
                           {"tick", Json(static_cast<std::int64_t>(f.tick))},
                           {"bar", Json(f.bar)},
                           {"beat", Json(f.beat)},
                           {"tracks", Json(std::move(ids))},
                           {"track_names", Json(std::move(names))},
                           {"evidence", f.evidence},
                           {"text", Json(semanticFindingText(f))}});
}

}  // namespace mg::ws

// ---- MG-1240 harmonic interference ----

namespace mg::ws {

namespace {

// Chord symbols whose [start, start + duration) intersects [barStart, barEnd), in start order.
std::vector<std::string> chordsInBar(const Composition& c, Tick barStart, Tick barEnd) {
    std::vector<const ChordEvent*> hits;
    for (const auto& ch : c.chords)
        if (ch.start < barEnd && ch.start + std::max<Tick>(ch.duration, 1) > barStart) hits.push_back(&ch);
    std::stable_sort(hits.begin(), hits.end(), [](const ChordEvent* a, const ChordEvent* b) { return a->start < b->start; });
    std::vector<std::string> out;
    for (const auto* h : hits) out.push_back(h->symbol);
    return out;
}

Tick lastTick(const Composition& c) {
    Tick t = c.endTick();
    for (const auto& ch : c.chords) t = std::max(t, ch.start + ch.duration);
    return t;
}

}  // namespace

std::vector<HarmonicInterference> harmonicInterference(const Composition& base, const Composition& current, const Composition& incoming) {
    std::vector<HarmonicInterference> out;
    // Bars measured on the target's meter map (the song the promotion lands on).
    const TimeMap& tm = current.timeMap;
    const Tick end = std::max({lastTick(base), lastTick(current), lastTick(incoming)});
    std::map<int, std::pair<std::vector<std::string>, std::vector<std::string>>> changed;  // 0-based bar -> (draft, main)
    for (int bar = 0;; ++bar) {
        const Tick s = tm.barToTick(bar);
        if (s >= end || bar > 100000) break;
        const Tick e = tm.barToTick(bar + 1);
        auto b = chordsInBar(base, s, e);
        auto m = chordsInBar(current, s, e);
        auto d = chordsInBar(incoming, s, e);
        if (b != m && d == b) changed.emplace(bar, std::make_pair(d, m));
    }
    if (changed.empty()) return out;
    std::map<StableId, const Note*> baseNotes;
    for (const auto& t : base.tracks)
        for (const auto& n : t.notes) baseNotes.emplace(n.id, &n);
    for (const auto& t : incoming.tracks) {
        if (t.channel == kPercussionChannel) continue;
        std::set<int> bars;
        for (const auto& n : t.notes) {
            auto it = baseNotes.find(n.id);
            const bool written = it == baseNotes.end() || it->second->pitch != n.pitch || it->second->start != n.start ||
                                 it->second->duration != n.duration;
            if (!written) continue;
            const int first = tm.tickToBar(n.start).bar;
            const int last = tm.tickToBar(n.start + std::max<Tick>(n.duration, 1) - 1).bar;
            for (int b = first; b <= last; ++b)
                if (changed.count(b)) bars.insert(b);
        }
        if (bars.empty()) continue;
        HarmonicInterference f;
        f.track = t.id;
        f.trackName = t.name;
        for (int b : bars) {
            f.bars.push_back(b + 1);
            f.draftChords.push_back(changed[b].first);
            f.mainChords.push_back(changed[b].second);
        }
        f.key = "harmonic_interference:" + std::to_string(t.id);
        out.push_back(std::move(f));
    }
    std::sort(out.begin(), out.end(), [](const HarmonicInterference& a, const HarmonicInterference& b) { return a.track < b.track; });
    return out;
}

Json harmonicInterferenceJson(const HarmonicInterference& f) {
    auto lists = [](const std::vector<std::vector<std::string>>& v) {
        JsonArray outer;
        for (const auto& bar : v) {
            JsonArray inner;
            for (const auto& s : bar) inner.push_back(Json(s));
            outer.push_back(Json(std::move(inner)));
        }
        return Json(std::move(outer));
    };
    JsonArray bars;
    for (int b : f.bars) bars.push_back(Json(b));
    return Json(JsonObject{{"kind", Json(f.kind)},
                           {"key", Json(f.key)},
                           {"track", Json(static_cast<std::uint64_t>(f.track))},
                           {"track_name", Json(f.trackName)},
                           {"bars", Json(std::move(bars))},
                           {"draft_chords", lists(f.draftChords)},
                           {"main_chords", lists(f.mainChords)}});
}

std::vector<std::string> barRanges(const std::vector<int>& bars) {
    std::vector<std::string> out;
    for (std::size_t i = 0; i < bars.size();) {
        std::size_t last = i;
        while (last + 1 < bars.size() && bars[last + 1] == bars[last] + 1) ++last;
        out.push_back(std::to_string(bars[i]) + (last > i ? "-" + std::to_string(bars[last]) : std::string()));
        i = last + 1;
    }
    return out;
}

std::string harmonicInterferencePlaces(const std::vector<HarmonicInterference>& findings) {
    std::string out;
    for (const auto& f : findings) {
        if (!out.empty()) out += "; ";
        out += f.trackName + (f.bars.size() == 1 ? " (bar " : " (bars ");
        const auto ranges = barRanges(f.bars);
        for (std::size_t i = 0; i < ranges.size(); ++i) out += (i > 0 ? ", " : "") + ranges[i];
        out += ")";
    }
    return out;
}

}  // namespace mg::ws
