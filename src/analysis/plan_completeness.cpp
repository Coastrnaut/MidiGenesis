#include "midigenesis/analysis/plan_completeness.h"

#include <algorithm>

#include "midigenesis/mgl/arrangement.h"
#include "midigenesis/mgl/timeline.h"

namespace mg::analysis {

namespace {

Result<mgl::Arrangement> planned(const mgl::Document& plan) {
    const auto timeline = mgl::buildTimeline(plan);
    if (!timeline.ok()) return Result<mgl::Arrangement>::fail("completeness.plan", "the plan of this song has errors, so it cannot be compared");
    auto arrangement = mgl::compileArrangement(plan, *timeline.timeline);
    if (!arrangement.ok()) return Result<mgl::Arrangement>::fail("completeness.plan", "the plan of this song has errors, so it cannot be compared");
    return std::move(*arrangement.arrangement);
}

// The song's section for plan section `index`: the same name, the first for the first, the second for the second.
const Section* songSection(const mgl::Arrangement& plan, std::size_t index, const Composition& song) {
    int nth = 0;
    for (std::size_t i = 0; i < index; ++i) nth += plan.sections[i].name == plan.sections[index].name;
    for (const Section& s : song.sections)
        if (s.label == plan.sections[index].name && nth-- == 0) return &s;
    return nullptr;
}

const Track* songPart(const std::string& name, const Composition& song) {
    for (const Track& t : song.tracks)
        if (t.name == name) return &t;
    return nullptr;
}

bool plays(const mgl::Arrangement& plan, std::size_t track, std::size_t section) {
    for (const auto& c : plan.cells)
        if (c.track == track && c.section == section) return !c.muted;
    return false;  // the part is not named for this section
}

int notesIn(const Track& part, const Section& s, const TimeMap& time) {
    if (part.muted) return 0;
    const Tick from = time.barToTick(s.startBar), to = time.barToTick(s.startBar + s.bars);
    return static_cast<int>(std::count_if(part.notes.begin(), part.notes.end(), [&](const Note& n) { return n.velocity > 0 && n.start < to && n.end() > from; }));
}

std::string where(const std::string& part, const std::string& section) { return "'" + part + "' in section '" + section + "'"; }

}  // namespace

int CompletenessReport::count(const std::string& state) const {
    return static_cast<int>(std::count_if(places.begin(), places.end(), [&](const PlannedPlace& p) { return p.state == state; }));
}

Result<CompletenessReport> checkCompleteness(const std::optional<mgl::Document>& plan, const Composition& song) {
    CompletenessReport out;
    out.outcome = "no_plan";
    if (!plan) return out;
    const auto arrangement = planned(*plan);
    if (!arrangement.ok()) return Result<CompletenessReport>(arrangement.error());
    const mgl::Arrangement& a = arrangement.value();
    for (std::size_t s = 0; s < a.sections.size(); ++s) {
        const Section* found = songSection(a, s, song);
        out.sections.push_back({a.sections[s].name, found ? found->startBar + 1 : 0, found ? found->bars : a.sections[s].bars, found != nullptr});
    }
    for (std::size_t t = 0; t < a.tracks.size(); ++t) {
        const Track* part = songPart(a.tracks[t].name, song);
        for (std::size_t s = 0; s < a.sections.size(); ++s) {
            const Section* section = songSection(a, s, song);
            PlannedPlace p;
            p.part = a.tracks[t].name;
            p.role = roleName(a.tracks[t].role);
            p.section = a.sections[s].name;
            p.sectionIndex = static_cast<int>(s);
            p.notes = part && section ? notesIn(*part, *section, song.timeMap) : 0;
            if (!plays(a, t, s)) p.state = "planned_rest";
            else if (p.notes > 0) p.state = "sounding";
            else {
                p.state = "gap";
                p.reason = !section ? "section_missing" : !part ? "part_missing" : part->muted ? "part_muted" : "no_notes";
            }
            out.places.push_back(std::move(p));
        }
    }
    for (const Track& t : song.tracks)
        if (std::none_of(a.tracks.begin(), a.tracks.end(), [&](const auto& p) { return p.name == t.name; })) out.extraParts.push_back(t.name);
    out.outcome = out.count("gap") > 0 ? "gaps" : "complete";
    return out;
}

// Starts from the plan and asks for every place alone. Nothing of the report is taken as given.
Status verifyCompleteness(const CompletenessReport& report, const std::optional<mgl::Document>& plan, const Composition& song) {
    if (!plan) {
        if (!report.places.empty()) return Status::fail("completeness.places", "the song has no plan, but the report lists " + where(report.places[0].part, report.places[0].section));
        return report.outcome == "no_plan" ? okStatus() : Status::fail("completeness.outcome", "the song has no plan, but the report says '" + report.outcome + "'");
    }
    const auto arrangement = planned(*plan);
    if (!arrangement.ok()) return Status(arrangement.error());
    const mgl::Arrangement& a = arrangement.value();
    bool gap = false;
    for (std::size_t t = 0; t < a.tracks.size(); ++t)
        for (std::size_t s = 0; s < a.sections.size(); ++s) {
            const std::string place = where(a.tracks[t].name, a.sections[s].name);
            const PlannedPlace* line = nullptr;
            int lines = 0;
            for (const PlannedPlace& p : report.places)
                if (p.part == a.tracks[t].name && p.sectionIndex == static_cast<int>(s) && p.section == a.sections[s].name) {
                    line = &p;
                    ++lines;
                }
            if (lines != 1) return Status::fail("completeness.places", place + " is listed " + std::to_string(lines) + " times instead of once");
            const Section* section = songSection(a, s, song);
            const Track* part = songPart(a.tracks[t].name, song);
            int sounding = 0;
            if (section && part && !part->muted)
                for (const Note& n : part->notes) {
                    const Tick from = song.timeMap.barToTick(section->startBar), to = song.timeMap.barToTick(section->startBar + section->bars);
                    if (n.velocity > 0 && std::max(from, n.start) < std::min(to, n.start + n.duration)) ++sounding;
                }
            const std::string state = !plays(a, t, s) ? "planned_rest" : sounding > 0 ? "sounding" : "gap";
            if (line->state != state) return Status::fail("completeness.state", place + " is '" + state + "', not '" + line->state + "'");
            std::string reason;
            if (state == "gap") {
                reason = "no_notes";
                if (part && part->muted) reason = "part_muted";
                if (!part) reason = "part_missing";
                if (!section) reason = "section_missing";
                gap = true;
            }
            if (line->reason != reason) return Status::fail("completeness.reason", place + ": the reason is '" + reason + "', not '" + line->reason + "'");
            if (line->notes != sounding)
                return Status::fail("completeness.count", place + " has " + std::to_string(sounding) + " sounding notes, not " + std::to_string(line->notes));
        }
    if (report.places.size() != a.tracks.size() * a.sections.size())
        for (const PlannedPlace& p : report.places)
            if (p.sectionIndex < 0 || p.sectionIndex >= static_cast<int>(a.sections.size()) || a.sections[static_cast<std::size_t>(p.sectionIndex)].name != p.section ||
                std::none_of(a.tracks.begin(), a.tracks.end(), [&](const auto& t) { return t.name == p.part; }))
                return Status::fail("completeness.places", where(p.part, p.section) + " is not in the plan");
    const std::string outcome = gap ? "gaps" : "complete";
    if (report.outcome != outcome) return Status::fail("completeness.outcome", "the outcome is '" + outcome + "', not '" + report.outcome + "'");
    return okStatus();
}

Json completenessJson(const CompletenessReport& report) {
    Json sections = Json::array(), places = Json::array(), extra = Json::array();
    for (const auto& s : report.sections) {
        Json j = Json::object();
        j["name"] = Json(s.name);
        j["start_bar"] = Json(s.startBar);
        j["bars"] = Json(s.bars);
        j["present"] = Json(s.present);
        sections.push(j);
    }
    for (const auto& p : report.places) {
        Json j = Json::object();
        j["part"] = Json(p.part);
        j["role"] = Json(p.role);
        j["section"] = Json(p.section);
        j["section_index"] = Json(p.sectionIndex);
        j["state"] = Json(p.state);
        j["reason"] = Json(p.reason);
        j["notes"] = Json(p.notes);
        places.push(j);
    }
    for (const auto& name : report.extraParts) extra.push(Json(name));
    Json counts = Json::object();
    counts["sounding"] = Json(report.count("sounding"));
    counts["gaps"] = Json(report.count("gap"));
    counts["planned_rests"] = Json(report.count("planned_rest"));
    Json out = Json::object();
    out["schema"] = Json("mg.studio.song_completeness/1");
    out["outcome"] = Json(report.outcome);
    out["sections"] = sections;
    out["places"] = places;
    out["counts"] = counts;
    out["extra_parts"] = extra;
    out["note"] = Json(report.outcome == "no_plan" ? "This song has no plan, so there is nothing to compare it with."
                                                   : "Counts the notes in the song for every planned part and section. It does not listen to audio and does not judge quality.");
    return out;
}

}  // namespace mg::analysis
