// Preference feedback (MG-504). See include/midigenesis/orchestration/preference_feedback.h.
#include "midigenesis/orchestration/preference_feedback.h"

#include <map>
#include <optional>
#include <utility>

#include "midigenesis/core/json.h"
#include "midigenesis/orchestration/candidate_annotations.h"
#include "midigenesis/orchestration/candidate_store.h"

namespace mg::orch {

namespace {

Error fail(std::string code, std::string message) { return Error{std::move(code), std::move(message)}; }

struct Scan {
    std::vector<PreferenceRecord> active;
    std::vector<PreferenceReset> resets;
    std::vector<DamagedPreference> damaged;  // MG-4175: of the open window (after the latest reset)
};

std::optional<PreferenceChoice> choiceFrom(const std::string& s) {
    if (s == "first") return PreferenceChoice::First;
    if (s == "second") return PreferenceChoice::Second;
    if (s == "no_preference") return PreferenceChoice::NoPreference;
    return std::nullopt;
}

// MG-4175: at most 64 bytes of a stored value are quoted in a reason; line breaks become spaces.
std::string quoted(const std::string& v) {
    std::string s = v.substr(0, 64);
    for (char& c : s)
        if (c == '\r' || c == '\n') c = ' ';
    return s;
}

Result<Scan> scan(ws::StoreReader& rd, const ws::TaskId& task) {
    auto evs = rd.events(kMaxCandidateEventsScanned);
    if (!evs.ok()) return evs.error();
    Scan s;
    const std::string subject = task.str();
    const auto& list = evs.value();
    for (auto it = list.rbegin(); it != list.rend(); ++it) {
        if (it->subject.value_or("") != subject) continue;
        if (it->kind == kPreferenceResetEvent) {
            PreferenceReset reset{it->id.str(), task, s.active.size(), it->createdAt};
            reset.retiredDamaged = s.damaged.size();  // MG-4175
            s.resets.push_back(std::move(reset));
            s.active.clear();
            s.damaged.clear();
            continue;
        }
        if (it->kind != kPreferenceEvent) continue;
        // MG-4175: a record this build cannot read as a choice is left out and named, never a reason to fail the read.
        auto damaged = [&](std::string reason) { s.damaged.push_back({it->id.str(), std::move(reason)}); };
        auto p = Json::parse(it->payload);
        if (!p.ok()) {
            damaged("not readable data");
            continue;
        }
        if (!p->isObject() || !p.value()["schema"].isString()) {
            damaged("not a choice record");
            continue;
        }
        const std::string schema = p.value()["schema"].asString();
        if (schema != kPreferenceEventSchema) {
            const std::string family = "mg.candidate.preference/";
            if (schema.rfind(family, 0) == 0) damaged("format " + quoted(schema) + " is not readable by this build");
            else damaged("not a choice record");
            continue;
        }
        const Json& choice = p.value()["choice"];
        auto c = choiceFrom(choice.isString() ? choice.asString() : std::string());
        if (!c) {
            damaged("unknown choice value '" + quoted(choice.isString() ? choice.asString() : choice.dump()) + "'");
            continue;
        }
        PreferenceRecord r;
        r.id = it->id.str();
        r.task = task;
        r.first = p.value()["first"].asString();
        r.second = p.value()["second"].asString();
        r.choice = *c;
        r.reason = p.value()["reason"].asString();
        r.section = p.value()["section"].asString();  // MG-2546: absent = whole take
        r.at = it->createdAt;
        s.active.push_back(std::move(r));
    }
    return s;
}

Result<Scan> scanTask(ws::WorkspaceService& song, const ws::TaskId& task) {
    auto rd = song.store().read();
    if (!rd.ok()) return rd.error();
    return scan(*rd.value(), task);
}

}  // namespace

std::string_view preferenceChoiceName(PreferenceChoice c) {
    switch (c) {
        case PreferenceChoice::First: return "first";
        case PreferenceChoice::Second: return "second";
        case PreferenceChoice::NoPreference: return "no_preference";
    }
    return "first";
}

std::string PreferenceRecord::preferred() const {
    return choice == PreferenceChoice::First ? first : choice == PreferenceChoice::Second ? second : std::string();
}

Result<PreferenceRecord> recordPreference(ws::WorkspaceService& song, ws::IdGenerator& ids, const PreferenceInput& input, const TaskActor& actor,
                                          ws::UtcTime at) {
    if (actor.kind != TaskActorKind::User) return fail("orch.preference.not_permitted", "only the person records preferences");
    if (song.readOnly()) return fail("ws.service.read_only", "the workspace is read-only; the choice was not saved");
    if (input.first == input.second) return fail("orch.preference.same", "choose two different candidates");
    if (auto s = validatePersonText(input.reason, kMaxPreferenceReasonBytes, false, "orch.preference.reason"); !s.ok()) return s.error();
    auto a = loadCandidate(song, input.first);
    if (!a.ok()) return a.error();
    auto b = loadCandidate(song, input.second);
    if (!b.ok()) return b.error();
    if (a.value().record.task != b.value().record.task)
        return fail("orch.preference.task", "both candidates must belong to the same task to be compared");
    const ws::TaskId task = a.value().record.task;
    if (!input.section.empty()) {  // MG-2546
        if (input.section.size() > kMaxPreferenceSectionBytes || input.section.find_first_of("\r\n") != std::string::npos)
            return fail("orch.preference.section", "a section label is 1 to 64 characters on one line");
        auto has = [&](const LoadedCandidate& c) {
            for (const auto& sec : c.envelope.score.sections)
                if (sec.label == input.section) return true;
            return false;
        };
        if (!has(a.value()) || !has(b.value()))
            return fail("orch.preference.section", "both takes must have the section '" + input.section + "' to compare it");
    }
    auto eid = ids.next<ws::IdKind::Event>();
    if (!eid.ok()) return eid.error();
    Json p = Json::object();
    p["schema"] = Json(kPreferenceEventSchema);
    p["first"] = Json(input.first);
    p["second"] = Json(input.second);
    p["choice"] = Json(std::string(preferenceChoiceName(input.choice)));
    p["reason"] = Json(input.reason);
    p["actor"] = Json("user");
    if (!input.section.empty()) p["section"] = Json(input.section);  // MG-2546: whole-take payloads unchanged
    auto tx = song.store().write();
    if (!tx.ok()) return tx.error();
    if (auto s = tx.value()->appendEvent(ws::EventRecord{eid.value(), kPreferenceEvent, task.str(), p.dump(), at}); !s.ok()) return s.error();
    if (auto s = tx.value()->commit(); !s.ok()) return s.error();
    PreferenceRecord r;
    r.id = eid.value().str();
    r.task = task;
    r.first = input.first;
    r.second = input.second;
    r.choice = input.choice;
    r.reason = input.reason;
    r.at = at;
    r.section = input.section;
    return r;
}

Result<PreferenceReset> resetPreferences(ws::WorkspaceService& song, ws::IdGenerator& ids, const ws::TaskId& task, const TaskActor& actor,
                                         ws::UtcTime at) {
    if (actor.kind != TaskActorKind::User) return fail("orch.preference.not_permitted", "only the person resets preferences");
    if (song.readOnly()) return fail("ws.service.read_only", "the workspace is read-only; nothing was reset");
    auto s = scanTask(song, task);
    if (!s.ok()) return s.error();
    if (s.value().active.empty() && s.value().damaged.empty())  // MG-4175: damaged entries alone still allow a reset
        return fail("orch.preference.noop", "there are no choices to reset for this task");
    auto eid = ids.next<ws::IdKind::Event>();
    if (!eid.ok()) return eid.error();
    Json p = Json::object();
    p["schema"] = Json(kPreferenceResetSchema);
    p["retired"] = Json(static_cast<std::int64_t>(s.value().active.size()));
    p["actor"] = Json("user");
    if (!s.value().damaged.empty())  // MG-4175: only then, so other resets are written as today
        p["retired_damaged"] = Json(static_cast<std::int64_t>(s.value().damaged.size()));
    auto tx = song.store().write();
    if (!tx.ok()) return tx.error();
    if (auto st = tx.value()->appendEvent(ws::EventRecord{eid.value(), kPreferenceResetEvent, task.str(), p.dump(), at}); !st.ok()) return st.error();
    if (auto st = tx.value()->commit(); !st.ok()) return st.error();
    PreferenceReset out{eid.value().str(), task, s.value().active.size(), at};
    out.retiredDamaged = s.value().damaged.size();
    return out;
}

Result<std::vector<PreferenceRecord>> activeSectionPreferences(ws::WorkspaceService& song, const ws::TaskId& task, std::string_view section) {
    auto s = scanTask(song, task);
    if (!s.ok()) return s.error();
    std::vector<PreferenceRecord> out;
    for (auto& r : s.value().active)
        if (r.section == section) out.push_back(std::move(r));
    return out;
}

Result<std::vector<PreferenceRecord>> activePreferences(ws::WorkspaceService& song, const ws::TaskId& task) {
    return activeSectionPreferences(song, task, {});  // MG-2546: whole-take choices only
}

Result<std::vector<PreferenceReset>> preferenceResets(ws::WorkspaceService& song, const ws::TaskId& task) {
    auto s = scanTask(song, task);
    if (!s.ok()) return s.error();
    return std::move(s).take().resets;
}

Result<std::vector<DamagedPreference>> damagedPreferences(ws::WorkspaceService& song, const ws::TaskId& task) {
    auto s = scanTask(song, task);
    if (!s.ok()) return s.error();
    return std::move(s).take().damaged;
}

Result<PreferenceSummary> preferenceSummary(ws::WorkspaceService& song, const ws::TaskId& task, const pref::FitOptions& options,
                                            std::string_view section) {
    auto cands = listCandidates(song, task);
    if (!cands.ok()) return cands.error();
    auto active = activeSectionPreferences(song, task, section);
    if (!active.ok()) return active.error();
    PreferenceSummary out;
    out.task = task;
    std::map<std::string, std::size_t> index;
    for (const auto& c : cands.value()) {
        index[c.recordHash] = out.tallies.size();
        out.tallies.push_back({c.recordHash, 0, 0, 0});
    }
    std::vector<pref::Comparison> comps;
    for (const auto& r : active.value()) {
        auto ia = index.find(r.first), ib = index.find(r.second);
        if (ia == index.end() || ib == index.end()) continue;  // a candidate of another task cannot be named; skipped
        auto& ta = out.tallies[ia->second];
        auto& tb = out.tallies[ib->second];
        switch (r.choice) {
            case PreferenceChoice::First: ++ta.chosen; ++tb.notChosen; break;
            case PreferenceChoice::Second: ++tb.chosen; ++ta.notChosen; break;
            case PreferenceChoice::NoPreference: ++ta.noPreference; ++tb.noPreference; break;
        }
        pref::Comparison c;
        c.a = r.first;
        c.b = r.second;
        c.outcome = r.choice == PreferenceChoice::First ? 1 : r.choice == PreferenceChoice::Second ? -1 : 0;
        c.provenance = pref::Provenance::User;
        comps.push_back(std::move(c));
    }
    out.choices = comps.size();
    auto damaged = damagedPreferences(song, task);  // MG-4175
    if (!damaged.ok()) return damaged.error();
    out.damaged = std::move(damaged).take();
    auto fit = pref::fitBradleyTerry(comps, options);
    if (!fit.ok()) return fit.error();
    out.fit = std::move(fit).take();
    out.text = std::to_string(out.choices) + " choice(s) recorded by you for this task" +
               (section.empty() ? std::string() : " for section " + std::string(section)) + " (" + out.fit.dataLabel + "); estimate " +
               out.fit.sufficiency + (out.fit.sufficiency == "sufficient" ? "" : " - treat any order as provisional") +
               ". These are your stated preferences among these candidates, not a measure of quality.";
    if (!out.damaged.empty()) {  // MG-4175: only then, so other summaries read as today
        std::string ids;
        for (const auto& d : out.damaged) ids += (ids.empty() ? "" : ", ") + d.id;
        out.text += " " + std::to_string(out.damaged.size()) + " stored choice(s) could not be read and are left out: " + ids + ".";
    }
    return out;
}

}  // namespace mg::orch
