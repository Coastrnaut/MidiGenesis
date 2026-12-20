// MG-1967: the section-activity guard. Contract:
// specs/1967-mg-1967-mgl-plan-and-diagnostics-system-guard-part-2-of-2/contracts/section-activity.md.
#include "midigenesis/mgl/section_activity.h"

#include <cstdio>
#include <set>

#include "midigenesis/mgl/arrangement.h"
#include "midigenesis/mgl/compiler.h"
#include "midigenesis/mgl/timeline.h"

namespace mg::mgl {

namespace {

std::string fixed(double v) {
    char buf[32];
    std::snprintf(buf, sizeof buf, "%.2f", v);
    return buf;
}

// The MG-3756 entry of an ENGINE cell under ARRANGE ENERGY: its energy_entry parameter, else 0.4 for the support roles.
std::optional<double> energyEntry(const ArrangementCell& cell, TrackRole role) {
    if (auto ee = cell.params.find(kEnergyEntryParam); ee != cell.params.end()) return ee->second;
    if (role == TrackRole::Pad || role == TrackRole::Strings || role == TrackRole::Arpeggio || role == TrackRole::Winds ||
        role == TrackRole::Brass || role == TrackRole::Percussion)
        return 0.4;
    return std::nullopt;
}

const Track* findTrack(const Composition& c, const std::string& name) {
    for (const auto& t : c.tracks)
        if (t.name == name) return &t;
    return nullptr;
}

}  // namespace

std::size_t ActivityReport::violations() const {
    std::size_t n = 0;
    for (const auto& c : cells)
        if (!c.violation.empty()) ++n;
    return n;
}

void checkSectionActivity(ActivityReport& r) {
    for (auto& c : r.cells) {
        c.violation.clear();
        if (c.planned == kActivitySilent) {
            if (c.notes > 0) c.violation = kActivitySilentSounds;
        } else if (c.engine && c.density <= 0.0) {
            if (c.notes > 0) c.violation = kActivityDensityZeroSounds;
        } else if (c.engine && c.density < 1.0 && c.unthinnedNotes) {
            const std::size_t full = *c.unthinnedNotes;
            if (c.notes > full || (full >= 2 && c.notes == full)) c.violation = kActivityDensityNotThinned;
        }
    }
}

ActivityReport sectionActivity(const Document& doc, std::uint64_t seed) {
    ActivityReport r;
    r.seed = seed;
    auto tl = buildTimeline(doc);
    if (!tl.ok()) {
        r.diagnostics = tl.diagnostics;
        return r;
    }
    auto ar = compileArrangement(doc, *tl.timeline);
    if (!ar.ok()) {
        r.diagnostics = ar.diagnostics;
        return r;
    }
    CompileOptions o;
    o.seed = seed;
    auto compiled = compile(doc, o);
    if (!compiled.ok()) {
        r.diagnostics = compiled.diagnostics;
        return r;
    }
    const Arrangement& a = *ar.arrangement;
    bool thinned = false;
    for (std::size_t ti = 0; ti < a.tracks.size(); ++ti) {
        for (std::size_t si = 0; si < a.sections.size(); ++si) {
            ActivityCell cell;
            cell.track = a.tracks[ti].name;
            cell.section = a.sections[si].name;
            cell.sectionIndex = si;
            const ArrangementCell* ac = nullptr;
            for (const auto& x : a.cells)
                if (x.track == ti && x.section == si) {
                    ac = &x;
                    break;
                }
            if (!ac) {
                cell.planned = kActivitySilent;
                cell.reason = kActivityNotInSections;
            } else {
                cell.engine = !ac->engine.empty();
                cell.density = ac->density.value_or(1.0);
                if (ac->muted) {
                    cell.planned = kActivitySilent;
                    cell.reason = kActivityMuted;
                } else if (cell.engine && doc.arrangeEnergy && ac->energyStart) {
                    const auto entry = energyEntry(*ac, a.tracks[ti].role);
                    if (entry && *ac->energyStart < *entry) {
                        cell.planned = kActivitySilent;
                        cell.reason = kActivityBelowEnergyEntry;
                    }
                }
                if (cell.planned == kActivityPlaying && cell.engine && cell.density < 1.0 && cell.density > 0.0) thinned = true;
            }
            r.cells.push_back(std::move(cell));
        }
    }
    const auto count = [&](const Composition& c, const ActivityCell& cell, std::size_t& notes, std::size_t* onsets, std::size_t* carried) {
        notes = 0;
        const Track* t = findTrack(c, cell.track);
        if (!t) return;
        const auto& sec = a.sections[cell.sectionIndex];
        std::set<Tick> starts;
        for (const auto& n : t->notes) {
            if (n.start >= sec.startTick && n.start < sec.endTick) {
                ++notes;
                starts.insert(n.start);
            } else if (carried && n.start < sec.startTick && n.end() > sec.startTick) {
                ++*carried;
            }
        }
        if (onsets) *onsets = starts.size();
    };
    for (auto& cell : r.cells) count(*compiled.composition, cell, cell.notes, &cell.onsets, &cell.carried);
    if (thinned) {
        Document plain = doc;
        for (auto& t : plain.tracks) {
            t.density.reset();
            for (auto& ov : t.overrides) ov.density.reset();
        }
        auto full = compile(plain, o);
        if (!full.ok()) {
            r.diagnostics = full.diagnostics;
            return r;
        }
        for (auto& cell : r.cells)
            if (cell.planned == kActivityPlaying && cell.engine && cell.density < 1.0 && cell.density > 0.0) {
                std::size_t n = 0;
                count(*full.composition, cell, n, nullptr, nullptr);
                cell.unthinnedNotes = n;
            }
    }
    checkSectionActivity(r);
    r.ok = true;
    return r;
}

std::string sectionActivityText(const ActivityReport& r) {
    if (!r.ok) {
        std::string s = "section activity: the plan does not compile";
        for (const auto& d : r.diagnostics)
            if (d.severity == Severity::Error) {
                s += ": " + d.code;
                break;
            }
        return s + "\n";
    }
    std::string s = "section activity (seed " + std::to_string(r.seed) + "): " + std::to_string(r.cells.size()) + " cells, " +
                    std::to_string(r.violations()) + " violations\n";
    if (r.violations() == 0) return s + "no violations\n";
    for (const auto& c : r.cells) {
        if (c.violation.empty()) continue;
        s += c.track + " in " + c.section + "#" + std::to_string(c.sectionIndex + 1) + ": " + c.violation + " (planned " + c.planned +
             (c.reason.empty() ? std::string() : " reason " + c.reason) + (c.density < 1.0 ? " density " + fixed(c.density) : std::string()) +
             ", notes " + std::to_string(c.notes) + (c.unthinnedNotes ? ", unthinned " + std::to_string(*c.unthinnedNotes) : std::string()) + ")\n";
    }
    return s;
}

Json sectionActivityJson(const ActivityReport& r) {
    Json j = Json::object();
    j["schema"] = Json(kSectionActivitySchema);
    j["seed"] = Json(static_cast<std::int64_t>(r.seed));
    j["ok"] = Json(r.ok);
    Json cells = Json::array();
    for (const auto& c : r.cells) {
        Json o = Json::object();
        o["track"] = Json(c.track);
        o["section"] = Json(c.section);
        o["section_index"] = Json(static_cast<std::int64_t>(c.sectionIndex));
        o["planned"] = Json(c.planned);
        o["reason"] = Json(c.reason);
        o["density"] = Json(c.density);
        o["engine"] = Json(c.engine);
        o["notes"] = Json(static_cast<std::int64_t>(c.notes));
        o["onsets"] = Json(static_cast<std::int64_t>(c.onsets));
        o["carried"] = Json(static_cast<std::int64_t>(c.carried));
        if (c.unthinnedNotes) o["unthinned_notes"] = Json(static_cast<std::int64_t>(*c.unthinnedNotes));
        o["violation"] = Json(c.violation);
        cells.push(o);
    }
    j["cells"] = cells;
    j["violations"] = Json(static_cast<std::int64_t>(r.violations()));
    return j;
}

}  // namespace mg::mgl
