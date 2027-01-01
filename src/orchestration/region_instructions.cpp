// Region instructions (MG-453). See include/midigenesis/orchestration/region_instructions.h.
#include "midigenesis/orchestration/region_instructions.h"

#include <algorithm>
#include <map>
#include <set>
#include <utility>

#include "midigenesis/ai/sent_names.h"
#include "midigenesis/core/region_locks.h"
#include "midigenesis/core/text.h"
#include "midigenesis/orchestration/role.h"
#include "midigenesis/workspace/content_hash.h"

namespace mg::orch {

namespace {

Error fail(std::string code, std::string message) { return Error{std::move(code), std::move(message)}; }

bool cleanText(std::string_view s, bool multiline) {
    std::size_t i = 0;
    while (i < s.size()) {
        const auto c = static_cast<unsigned char>(s[i]);
        if (c < 0x80) {
            if (c == 0x7f) return false;
            if (c < 0x20 && !(multiline && (c == '\n' || c == '\t' || c == '\r'))) return false;
            ++i;
            continue;
        }
        int n = 0;
        if ((c & 0xE0) == 0xC0 && c >= 0xC2) n = 1;
        else if ((c & 0xF0) == 0xE0) n = 2;
        else if ((c & 0xF8) == 0xF0 && c <= 0xF4) n = 3;
        else return false;
        if (i + static_cast<std::size_t>(n) >= s.size()) return false;
        for (int k = 1; k <= n; ++k)
            if ((static_cast<unsigned char>(s[i + static_cast<std::size_t>(k)]) & 0xC0) != 0x80) return false;
        i += static_cast<std::size_t>(n) + 1;
    }
    return true;
}

const char* kPitchNames[12] = {"C", "C#", "D", "Eb", "E", "F", "F#", "G", "Ab", "A", "Bb", "B"};
std::string pitchName(int p) { return std::string(kPitchNames[((p % 12) + 12) % 12]) + std::to_string(p / 12 - 1); }

int lastBarOf(const Composition& c) {
    Tick end = 0;
    for (const auto& t : c.tracks)
        for (const auto& n : t.notes) end = std::max(end, n.end());
    for (const auto& ch : c.chords) end = std::max(end, ch.start + ch.duration);
    if (end <= 0) return 0;
    return c.timeMap.tickToBar(end - 1).bar + 1;
}

std::string plural(std::size_t n, const std::string& word) { return std::to_string(n) + " " + word + (n == 1 ? "" : "s"); }

}  // namespace

InstructionScope resolveInstruction(const Composition& song, const RegionInstruction& in) {
    InstructionScope s;
    auto diag = [&](std::string code, std::string field, std::string message) {
        s.diagnostics.push_back({std::move(code), std::move(field), std::move(message)});
    };
    if (in.text.empty()) diag("instruction.text", "text", "Write what should change in the region");
    else if (in.text.size() > kMaxInstructionTextBytes) diag("instruction.text", "text", "The instruction has at most 2000 bytes");
    else if (!cleanText(in.text, true)) diag("instruction.text", "text", "The instruction contains control characters or invalid text");
    const bool barsOk = in.fromBar >= 1 && in.toBar >= in.fromBar && in.toBar <= kMaxInstructionBar;
    if (!barsOk) diag("instruction.bars", "bars", "Bars must run forward from bar 1 (first bar <= last bar <= 100000)");
    if (in.constraints.size() > kMaxInstructionConstraints) diag("instruction.constraints", "constraints", "At most 16 constraints");
    for (std::size_t i = 0; i < in.constraints.size() && i < kMaxInstructionConstraints; ++i) {
        const auto& c = in.constraints[i];
        if (c.empty() || c.size() > kMaxInstructionConstraintBytes || !cleanText(c, false))
            diag("instruction.constraints", "constraints[" + std::to_string(i) + "]", "A constraint is one line of 1 to 500 bytes");
    }
    if (!findRoleProfile(in.role)) diag("instruction.role", "role", "'" + in.role + "' is not one of the 20 role profiles");
    if (in.tracks.size() > kMaxInstructionTracks) diag("instruction.tracks", "tracks", "At most 64 tracks");
    if (in.notes.size() > kMaxInstructionNotes) diag("instruction.notes", "notes", "At most 512 chosen notes");

    // Tracks.
    std::set<std::size_t> scoped;
    for (std::size_t i = 0; i < in.tracks.size() && i < kMaxInstructionTracks; ++i) {
        bool found = false;
        for (std::size_t t = 0; t < song.tracks.size(); ++t)
            if (song.tracks[t].name == in.tracks[i]) {
                found = true;
                if (scoped.insert(t).second) s.tracks.push_back({song.tracks[t].name, t, song.tracks[t].id});
            }
        if (!found) diag("instruction.tracks", "tracks[" + std::to_string(i) + "]", "There is no track named '" + in.tracks[i] + "'");
    }
    if (in.tracks.empty())
        for (std::size_t t = 0; t < song.tracks.size(); ++t) {
            scoped.insert(t);
            s.tracks.push_back({song.tracks[t].name, t, song.tracks[t].id});
        }
    std::sort(s.tracks.begin(), s.tracks.end(), [](const ScopedTrack& a, const ScopedTrack& b) { return a.index < b.index; });

    if (barsOk) {
        s.fromTick = song.timeMap.barToTick(in.fromBar - 1);
        s.toTick = song.timeMap.barToTick(in.toBar);
        s.beyondEnd = in.toBar > lastBarOf(song);
    }
    std::set<StableId> inScopeSet;
    for (std::size_t t = 0; t < song.tracks.size(); ++t) {
        const auto& tr = song.tracks[t];
        const bool trackScoped = scoped.count(t) > 0;
        std::size_t omittedHere = 0;
        for (const auto& n : tr.notes) {
            if (trackScoped && barsOk && n.start >= s.fromTick && n.start < s.toTick) {
                s.inScope.push_back(n.id);
                inScopeSet.insert(n.id);
                if (n.locked || tr.locked)
                    s.locked.push_back("note " + std::to_string(n.id) + " (" + tr.name + ", " + pitchName(n.pitch) + ")" +
                                       (tr.locked ? " on locked track" : " locked"));
            } else if (trackScoped && barsOk && n.start < s.fromTick && n.end() > s.fromTick) {
                s.soundingInto.push_back(n.id);
            } else {
                ++omittedHere;
            }
        }
        s.omittedNotes += omittedHere;
        if (!trackScoped) s.omittedTracks.push_back({tr.name, tr.notes.size()});
    }
    for (std::size_t i = 0; i < in.notes.size() && i < kMaxInstructionNotes; ++i) {
        if (!inScopeSet.count(in.notes[i])) {
            diag("instruction.notes", "notes[" + std::to_string(i) + "]",
                 "Note " + std::to_string(in.notes[i]) + " is not a note of the chosen tracks starting in the chosen bars");
            continue;
        }
        if (std::find(s.chosen.begin(), s.chosen.end(), in.notes[i]) == s.chosen.end()) s.chosen.push_back(in.notes[i]);
    }
    if (barsOk) {
        for (const auto& sec : song.sections) {
            const Tick a = song.timeMap.barToTick(sec.startBar), b = song.timeMap.barToTick(sec.startBar + sec.bars);
            if (sec.locked && a < s.toTick && b > s.fromTick) s.locked.push_back("section '" + sec.label + "' locked");
        }
        for (const auto& ch : song.chords)
            if (ch.locked && ch.start < s.toTick && ch.start + ch.duration > s.fromTick) s.locked.push_back("chord " + ch.symbol + " locked");
        auto regions = regionLocksOf(song);
        if (!regions.ok()) s.locked.push_back("region locks unreadable: every change is refused");
        else
            for (const auto& l : regions.value()) {
                if (l.start >= s.toTick || l.end <= s.fromTick) continue;
                bool covers = l.tracks.empty();
                for (const auto& st : s.tracks) covers = covers || regionLockCovers(l, st.id);
                if (covers) s.locked.push_back("region lock " + l.id + " (" + regionKindsText(l.kinds) + "): " + l.reason);
            }
    }
    return s;
}

namespace {
InstructionPayload payloadOf(const Composition& song, const RegionInstruction& in, std::string_view versionLabel, const InstructionScope& scope) {
    std::set<StableId> keep(scope.inScope.begin(), scope.inScope.end());
    keep.insert(scope.soundingInto.begin(), scope.soundingInto.end());
    Json p = Json::object();
    p["schema"] = Json(kRegionInstructionPayloadSchema);
    p["instruction"] = Json(in.text);
    p["role"] = Json(in.role);
    Json cons = Json::array();
    for (const auto& c : in.constraints) cons.push(Json(c));
    p["constraints"] = cons;
    Json sc = Json::object();
    sc["fromBar"] = Json(in.fromBar);
    sc["toBar"] = Json(in.toBar);
    sc["fromTick"] = Json(static_cast<std::int64_t>(scope.fromTick));
    sc["toTick"] = Json(static_cast<std::int64_t>(scope.toTick));
    Json tracks = Json::array();
    for (const auto& t : scope.tracks) tracks.push(Json(t.name));
    sc["tracks"] = tracks;
    Json chosen = Json::array();
    for (auto id : scope.chosen) chosen.push(Json(static_cast<std::int64_t>(id)));
    sc["chosenNotes"] = chosen;
    p["scope"] = sc;
    Json ctx = Json::object();
    ctx["tempoBpm"] = Json(song.timeMap.bpmAt(scope.fromTick));
    const auto meter = song.timeMap.meterAtBar(in.fromBar - 1);
    ctx["meter"] = Json(std::to_string(meter.numerator) + "/" + std::to_string(meter.denominator));
    ctx["key"] = Json(std::string(kPitchNames[((song.key.tonic % 12) + 12) % 12]) + " " + song.key.scale);
    Json chords = Json::array();
    for (const auto& ch : song.chords)
        if (ch.start < scope.toTick && ch.start + ch.duration > scope.fromTick) {
            Json o = Json::object();
            o["symbol"] = Json(ch.symbol);
            o["start"] = Json(static_cast<std::int64_t>(ch.start));
            o["duration"] = Json(static_cast<std::int64_t>(ch.duration));
            if (ch.estimated) o["estimated"] = Json(true);  // MG-1602
            chords.push(o);
        }
    ctx["chords"] = chords;
    Json notes = Json::array();
    for (const auto& st : scope.tracks)
        for (const auto& n : song.tracks[st.index].notes)
            if (keep.count(n.id)) {
                Json o = Json::object();
                o["id"] = Json(static_cast<std::int64_t>(n.id));
                o["track"] = Json(st.name);
                o["pitch"] = Json(n.pitch);
                o["start"] = Json(static_cast<std::int64_t>(n.start));
                o["duration"] = Json(static_cast<std::int64_t>(n.duration));
                o["velocity"] = Json(n.velocity);
                o["locked"] = Json(n.locked || song.tracks[st.index].locked);
                o["contextOnly"] = Json(n.start < scope.fromTick);
                notes.push(o);
            }
    ctx["notes"] = notes;
    p["context"] = ctx;
    Json om = Json::object();
    om["tracks"] = Json(static_cast<std::int64_t>(scope.omittedTracks.size()));
    om["notes"] = Json(static_cast<std::int64_t>(scope.omittedNotes));
    p["omitted"] = om;

    std::string t;
    t += "Scope of this instruction (song version " + std::string(versionLabel) + "):\n";
    t += "- Bars " + std::to_string(in.fromBar) + "-" + std::to_string(in.toBar) + " (ticks " + std::to_string(scope.fromTick) + " to " +
         std::to_string(scope.toTick) + ", end excluded)" + (scope.beyondEnd ? "; reaches beyond the current end of the song" : "") + "\n";
    std::string names;
    for (const auto& st : scope.tracks) names += (names.empty() ? "" : ", ") + st.name;
    t += "- Tracks: " + (names.empty() ? std::string("none") : names) + (in.tracks.empty() ? " (every track)" : "") + "\n";
    t += "- Included: " + plural(scope.inScope.size(), "note") + " starting in the bars";
    if (!scope.soundingInto.empty()) t += ", " + plural(scope.soundingInto.size(), "note") + " sounding into the range (context only)";
    t += ", " + plural(chords.size(), "chord") + "\n";
    if (!scope.chosen.empty())
        t += "- Chosen notes: " + std::to_string(scope.chosen.size()) + " (only these may be changed or removed; notes may be added in the bars)\n";
    t += "- Left out (not sent): " + plural(scope.omittedNotes, "note");
    if (!scope.omittedTracks.empty()) {
        t += " including tracks ";
        for (std::size_t i = 0; i < scope.omittedTracks.size(); ++i)
            t += (i ? ", " : "") + scope.omittedTracks[i].name + " (" + plural(scope.omittedTracks[i].notes, "note") + ")";
    }
    t += "\n";
    if (scope.locked.empty()) t += "- Protected material inside: none\n";
    else {
        t += "- Protected material inside (any change to it is refused):\n";
        for (const auto& l : scope.locked) t += "  - " + text::oneLine(l) + "\n";
    }
    if (!in.constraints.empty()) {
        t += "- Constraints:\n";
        for (const auto& c : in.constraints) t += "  - " + c + "\n";
    }
    t += "- Role: " + in.role + "\n";
    t += "Nothing has been sent. Results for this instruction may change only the material listed above.\n";
    return InstructionPayload{std::move(p), std::move(t), scope};
}
}  // namespace

Result<InstructionPayload> instructionPayload(const Composition& song, const RegionInstruction& in, std::string_view versionLabel) {
    using R = Result<InstructionPayload>;
    auto scope = resolveInstruction(song, in);
    if (!scope.ok()) return R::fail("orch.instruction.invalid", scope.diagnostics.front().field + ": " + scope.diagnostics.front().message);
    if (ai::hasPlainNames(song)) return payloadOf(song, in, versionLabel, scope);
    // MG-3551: names that came from a file are sent as plain lines. The scope keeps the names of the song.
    const Composition shown = ai::songForProvider(song);
    const ai::SentTrackNames names(song);
    RegionInstruction sent = in;
    sent.tracks.clear();
    for (const auto& name : in.tracks)
        for (auto& n : names.sentFor(name)) sent.tracks.push_back(std::move(n));
    const auto view = resolveInstruction(shown, sent);
    if (!view.ok()) return R::fail("orch.instruction.invalid", view.diagnostics.front().field + ": " + view.diagnostics.front().message);
    auto out = payloadOf(shown, sent, versionLabel, view);
    out.scope = std::move(scope);
    return out;
}

IngestResult checkInstructionPatch(const Composition& base, const RegionInstruction& in, const NotePatch& patch) {
    auto scope = resolveInstruction(base, in);
    if (!scope.ok()) {
        IngestResult r;
        r.outcome = IngestOutcome::Quarantined;
        r.issues.push_back({"ingest.instruction", "/instruction", "the instruction itself is not valid"});
        return r;
    }
    std::vector<std::string> names;
    for (const auto& t : scope.tracks) names.push_back(t.name);
    if (in.tracks.empty()) names.clear();
    auto r = checkNotePatch(base, IngestScope::ownedBars(in.role, in.fromBar, in.toBar, names), patch);
    std::vector<IngestIssue> extra;
    const std::set<StableId> allowed = scope.chosen.empty() ? std::set<StableId>(scope.inScope.begin(), scope.inScope.end())
                                                            : std::set<StableId>(scope.chosen.begin(), scope.chosen.end());
    for (std::size_t i = 0; i < patch.modify.size(); ++i)
        if (!allowed.count(patch.modify[i].id))
            extra.push_back({"ingest.instruction", "/modify/" + std::to_string(i),
                             scope.chosen.empty() ? "the change modifies a note outside the instruction"
                                                  : "the change modifies a note that was not chosen"});
    for (std::size_t i = 0; i < patch.remove.size(); ++i)
        if (!allowed.count(patch.remove[i]))
            extra.push_back({"ingest.instruction", "/remove/" + std::to_string(i),
                             scope.chosen.empty() ? "the change removes a note outside the instruction"
                                                  : "the change removes a note that was not chosen"});
    if (!extra.empty()) {
        IngestResult q;
        q.outcome = IngestOutcome::Quarantined;
        q.issues = r.issues;
        q.issues.insert(q.issues.end(), extra.begin(), extra.end());
        return q;
    }
    return r;
}

Json regionInstructionToJson(const RegionInstruction& in) {
    Json j = Json::object();
    j["schema"] = Json(kRegionInstructionSchema);
    j["text"] = Json(in.text);
    j["fromBar"] = Json(in.fromBar);
    j["toBar"] = Json(in.toBar);
    Json tracks = Json::array();
    for (const auto& t : in.tracks) tracks.push(Json(t));
    j["tracks"] = tracks;
    Json notes = Json::array();
    for (auto n : in.notes) notes.push(Json(static_cast<std::int64_t>(n)));
    j["notes"] = notes;
    Json cons = Json::array();
    for (const auto& c : in.constraints) cons.push(Json(c));
    j["constraints"] = cons;
    j["role"] = Json(in.role);
    return j;
}

Result<RegionInstruction> regionInstructionFromJson(const Json& j) {
    using R = Result<RegionInstruction>;
    if (!j.isObject() || j["schema"].asString() != kRegionInstructionSchema) return R::fail("orch.instruction.record", "not an instruction record");
    if (!j["text"].isString() || !j["fromBar"].isInt() || !j["toBar"].isInt() || !j["tracks"].isArray() || !j["notes"].isArray() ||
        !j["constraints"].isArray() || !j["role"].isString())
        return R::fail("orch.instruction.record", "an instruction record is missing fields");
    RegionInstruction in;
    in.text = j["text"].asString();
    in.fromBar = static_cast<int>(std::clamp<std::int64_t>(j["fromBar"].asInt(), -1, kMaxInstructionBar + 1));
    in.toBar = static_cast<int>(std::clamp<std::int64_t>(j["toBar"].asInt(), -1, kMaxInstructionBar + 1));
    for (const auto& t : j["tracks"].asArray()) in.tracks.push_back(t.asString());
    for (const auto& n : j["notes"].asArray()) {
        if (!n.isInt() || n.asInt() < 0) return R::fail("orch.instruction.record", "a chosen note id is malformed");
        in.notes.push_back(static_cast<StableId>(n.asInt()));
    }
    for (const auto& c : j["constraints"].asArray()) in.constraints.push_back(c.asString());
    in.role = j["role"].asString();
    return in;
}

namespace {

std::string summaryOf(const RegionInstruction& in) {
    std::string s = "bars " + std::to_string(in.fromBar) + "-" + std::to_string(in.toBar) + ", ";
    if (in.tracks.empty()) s += "every track";
    else
        for (std::size_t i = 0; i < in.tracks.size(); ++i) s += (i ? ", " : "") + in.tracks[i];
    if (!in.notes.empty()) s += ", " + plural(in.notes.size(), "chosen note");
    std::string text = in.text.substr(0, 60);
    for (auto& c : text)
        if (c == '\n' || c == '\r' || c == '\t') c = ' ';
    return s + ": " + text + (in.text.size() > 60 ? "..." : "");
}

Result<std::vector<StoredInstruction>> readAll(ws::StoreReader& rd, const std::string& subject) {
    using L = Result<std::vector<StoredInstruction>>;
    auto evs = rd.events(100000);
    if (!evs.ok()) return evs.error();
    std::vector<StoredInstruction> out;
    const auto& list = evs.value();
    for (auto it = list.rbegin(); it != list.rend(); ++it) {
        if (it->kind != kRegionInstructionEvent || it->subject.value_or("") != subject) continue;
        auto p = Json::parse(it->payload);
        if (!p.ok() || !p->isObject()) return L::fail("orch.instruction.damaged", "an instruction event is unreadable");
        const Json& e = p.value();
        auto bytes = rd.blobs().get(e["hash"].asString(), ws::BlobKind::Brief);
        if (!bytes.ok()) return L::fail("orch.instruction.damaged", "instruction record " + e["hash"].asString() + ": " + bytes.error().message);
        auto j = Json::parse(bytes.value());
        if (!j.ok()) return L::fail("orch.instruction.damaged", "an instruction record is not JSON");
        auto in = regionInstructionFromJson(j.value());
        if (!in.ok()) return L::fail("orch.instruction.damaged", in.error().message);
        auto rev = ws::RevisionId::parse(e["revision"].asString());
        if (!rev.ok()) return L::fail("orch.instruction.damaged", "an instruction names no song version");
        out.push_back({std::move(in).take(), e["hash"].asString(), rev.value(), e["token"].asString(), e["branch"].asString(),
                       e["summary"].asString(), it->id, it->createdAt});
    }
    return out;
}

}  // namespace

Result<StoredInstruction> saveRegionInstruction(ws::WorkspaceService& song, ws::IdGenerator& ids, std::string_view branch,
                                                const RegionInstruction& in, const TaskActor& actor, ws::UtcTime at) {
    if (actor.kind != TaskActorKind::User) return fail("orch.instruction.not_permitted", "only the person writes region instructions");
    if (song.readOnly()) return fail("ws.service.read_only", "the workspace is open read-only; nothing was saved");
    auto head = song.snapshot(branch);
    if (!head.ok()) return head.error();
    auto scope = resolveInstruction(head.value().envelope.score, in);
    if (!scope.ok()) return fail("orch.instruction.invalid", scope.diagnostics.front().field + ": " + scope.diagnostics.front().message);
    const std::string bytes = regionInstructionToJson(in).dump();
    const std::string hash = ws::contentHash(ws::BlobKind::Brief, bytes);
    auto eid = ids.next<ws::IdKind::Event>();
    if (!eid.ok()) return eid.error();
    StoredInstruction out{in, hash, head.value().revision.id, head.value().token.str(), head.value().branch.name, summaryOf(in), eid.value(), at};
    Json p = Json::object();
    p["schema"] = Json(kRegionInstructionEventSchema);
    p["hash"] = Json(hash);
    p["revision"] = Json(out.revision.str());
    p["token"] = Json(out.token);
    p["branch"] = Json(out.branch);
    p["summary"] = Json(out.summary);
    p["actor"] = Json("user");
    auto tx = song.store().write();
    if (!tx.ok()) {
        if (tx.error().code == "ws.store.read_only") return fail("ws.service.read_only", tx.error().message);
        return tx.error();
    }
    if (auto put = tx.value()->writeBlobs().put(ws::BlobKind::Brief, bytes); !put.ok()) return put.error();
    if (auto st = tx.value()->appendEvent(ws::EventRecord{eid.value(), kRegionInstructionEvent, song.info().id.str(), p.dump(), at}); !st.ok())
        return st.error();
    if (auto st = tx.value()->commit(); !st.ok()) return st.error();
    return out;
}

Result<std::vector<StoredInstruction>> listRegionInstructions(ws::WorkspaceService& song) {
    auto rd = song.store().read();
    if (!rd.ok()) return rd.error();
    return readAll(*rd.value(), song.info().id.str());
}

Result<StoredInstruction> loadRegionInstruction(ws::WorkspaceService& song, std::string_view hash) {
    auto all = listRegionInstructions(song);
    if (!all.ok()) return all.error();
    for (auto& s : all.value())
        if (s.hash == hash) return s;
    return fail("orch.instruction.unknown", "no region instruction " + std::string(hash));
}

}  // namespace mg::orch
