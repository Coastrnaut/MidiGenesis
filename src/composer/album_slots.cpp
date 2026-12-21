#include "midigenesis/composer/album_slots.h"

#include <algorithm>
#include <charconv>
#include <cstdio>
#include <set>

#include "midigenesis/composer/album_metrics.h"
#include "midigenesis/generators/arrangement_templates.h"

namespace mg::album {
namespace {

const std::vector<std::string> kBrightness{"dark", "middle", "bright"};
const std::vector<std::string> kTransforms{"prime", "transposition", "inversion", "retrograde", "retrograde_inversion", "scaled"};

bool isOneOf(const std::vector<std::string>& list, const std::string& value) { return std::find(list.begin(), list.end(), value) != list.end(); }

std::string joined(const std::vector<std::string>& parts, const char* between) {
    std::string out;
    for (const auto& p : parts) out += (out.empty() ? "" : between) + p;
    return out;
}

// The form template with exactly this id, or nullptr.
const gen::ArrangementTemplate* templateById(const std::string& id) {
    for (const auto& t : gen::arrangementTemplates())
        if (t.id == id) return &t;
    return nullptr;
}

// "7/8": 1 to 64 without a leading zero, over a power of two up to 64.
bool validMetre(const std::string& text) {
    const auto slash = text.find('/');
    if (slash == std::string::npos) return false;
    int over = 0, under = 0;
    const char *begin = text.data(), *middle = begin + slash, *end = begin + text.size();
    if (const auto r = std::from_chars(begin, middle, over); r.ec != std::errc() || r.ptr != middle) return false;
    if (const auto r = std::from_chars(middle + 1, end, under); r.ec != std::errc() || r.ptr != end) return false;
    const bool powerOfTwo = under >= 1 && under <= 64 && (under & (under - 1)) == 0;
    return over >= 1 && over <= 64 && powerOfTwo && text == std::to_string(over) + "/" + std::to_string(under);
}

// Every different metre of the song in the order of its first use.
std::vector<std::string> metresOf(const Composition& song) {
    std::vector<std::string> out;
    for (const auto& m : song.timeMap.meters()) {
        if (m.bar > 0 && m.bar >= song.totalBars()) continue;
        const std::string name = std::to_string(m.numerator) + "/" + std::to_string(m.denominator);
        if (!isOneOf(out, name)) out.push_back(name);
    }
    return out;
}

std::set<std::string> formsOf(const std::vector<MotifHit>& hits) {
    std::set<std::string> out;
    for (const auto& h : hits) {
        if (h.form != MotifForm::Prime) out.insert(std::string(motifFormName(h.form)));
        else out.insert(h.transposition == 0 ? "prime" : "transposition");
        if (h.rhythm == RhythmMatch::Scaled) out.insert("scaled");
    }
    return out;
}

SlotFieldResult compared(std::string field, std::string wanted, std::string found, bool kept) {
    return {std::move(field), kept ? "pass" : "fail", std::move(wanted), std::move(found), ""};
}
SlotFieldResult notMeasured(std::string field, std::string wanted, std::string reason) {
    return {std::move(field), "not_measured", std::move(wanted), "", std::move(reason)};
}

Status refuse(const Track& t, const std::string& why) { return Status::fail("ws.album.slot_field", "track " + t.id + ": " + why); }

SlotFieldResult brightnessResult(const std::string& wanted, const Composition& song) {
    const auto pitch = meanPitch(song);
    if (!pitch) return notMeasured("brightness", wanted, "the song has no pitched note");
    const std::string found = *pitch < kDarkBelowPitch ? "dark" : *pitch < kBrightFromPitch ? "middle" : "bright";
    char mean[48];
    std::snprintf(mean, sizeof mean, " (mean pitch %.1f)", *pitch);
    return compared("brightness", wanted, found + mean, found == wanted);
}

SlotFieldResult formResult(const std::string& wanted, const Composition& song) {
    if (song.sections.empty()) return notMeasured("form_template", wanted, "the song has no sections");
    std::vector<std::string> want, has;
    if (const auto* form = templateById(wanted))
        for (const auto& s : form->sections) want.push_back(s.type);
    for (const auto& s : song.sections) has.push_back(s.type);
    return compared("form_template", wanted, joined(has, "-"), has == want);
}

// The results for motif and transform, which come from one search.
Status addMotifResults(SlotTrackReport& out, const Track& t, const Bible& bible, const Composition& song, std::size_t index) {
    const auto motif = std::find_if(bible.motifs.begin(), bible.motifs.end(), [&](const Motif& m) { return m.name == *t.motif; });
    if (motif == bible.motifs.end()) return refuse(t, "motif '" + *t.motif + "' is not in the album");
    const auto shape = motifShape(*motif);
    if (!shape.ok()) return shape.error();
    if (!shape->searchable()) {
        const std::string reason = "the motif has fewer than three notes";
        out.fields.push_back(notMeasured("motif", *t.motif, reason));
        if (t.transform) out.fields.push_back(notMeasured("transform", *t.transform, reason));
        return okStatus();
    }
    const auto hits = findMotif(shape.value(), song, index);
    out.fields.push_back(compared("motif", *t.motif, "found " + std::to_string(hits.size()) + " time(s)", !hits.empty()));
    if (!t.transform) return okStatus();
    const auto forms = formsOf(hits);
    const std::string found = forms.empty() ? "none" : joined({forms.begin(), forms.end()}, ", ");
    out.fields.push_back(compared("transform", *t.transform, found, forms.count(*t.transform) > 0));
    return okStatus();
}

// Every stated field of a slot without a song.
void addWithoutSong(SlotTrackReport& out, const Track& t) {
    const std::string reason = "no song version";
    if (t.brightness) out.fields.push_back(notMeasured("brightness", *t.brightness, reason));
    if (t.metre) out.fields.push_back(notMeasured("metre", *t.metre, reason));
    if (t.formTemplate) out.fields.push_back(notMeasured("form_template", *t.formTemplate, reason));
    if (t.bars) out.fields.push_back(notMeasured("bars", std::to_string(*t.bars), reason));
    if (t.motif) out.fields.push_back(notMeasured("motif", *t.motif, reason));
    if (t.transform) out.fields.push_back(notMeasured("transform", *t.transform, reason));
}

}  // namespace

std::optional<double> meanPitch(const Composition& song) {
    double weighted = 0.0, length = 0.0;
    for (const auto& track : song.tracks) {
        if (track.role == TrackRole::Drums || track.channel == kPercussionChannel) continue;
        for (const auto& n : track.notes) {
            weighted += static_cast<double>(n.pitch) * static_cast<double>(n.duration);
            length += static_cast<double>(n.duration);
        }
    }
    if (length <= 0.0) return std::nullopt;
    return weighted / length;
}

Status checkSlotValues(const Track& t, const Bible& b) {
    if (t.brightness && !isOneOf(kBrightness, *t.brightness)) return refuse(t, "brightness must be " + joined(kBrightness, ", ") + ": '" + *t.brightness + "'");
    if (t.metre && !validMetre(*t.metre)) return refuse(t, "metre must be like 4/4 or 7/8: '" + *t.metre + "'");
    if (t.formTemplate && !templateById(*t.formTemplate))
        return refuse(t, "form_template must be the main name of a form template: '" + *t.formTemplate + "'");
    if (t.bars && (*t.bars < 1 || *t.bars > 2048)) return refuse(t, "bars must be 1 to 2048");
    const bool known = !t.motif || std::any_of(b.motifs.begin(), b.motifs.end(), [&](const Motif& m) { return m.name == *t.motif; });
    if (!known) return refuse(t, "motif '" + *t.motif + "' is not in the album");
    if (t.transform && !t.motif) return refuse(t, "transform needs motif");
    if (t.transform && !isOneOf(kTransforms, *t.transform)) return refuse(t, "transform must be " + joined(kTransforms, ", ") + ": '" + *t.transform + "'");
    return okStatus();
}

Result<SlotReport> checkSlotFields(const Album& a, const std::vector<const Composition*>& scores) {
    if (scores.size() != a.tracks.size())
        return Result<SlotReport>::fail("ws.album.metrics", "song versions must be given for every album track");
    SlotReport report;
    bool failed = false, unmeasured = false;
    for (std::size_t i = 0; i < a.tracks.size(); ++i) {
        const Track& t = a.tracks[i];
        SlotTrackReport out{t.id, {}};
        if (!scores[i]) {
            addWithoutSong(out, t);
        } else {
            const Composition& song = *scores[i];
            if (t.brightness) out.fields.push_back(brightnessResult(*t.brightness, song));
            if (t.metre) {
                const std::string found = joined(metresOf(song), ", ");
                out.fields.push_back(compared("metre", *t.metre, found, found == *t.metre));
            }
            if (t.formTemplate) out.fields.push_back(formResult(*t.formTemplate, song));
            if (t.bars) out.fields.push_back(compared("bars", std::to_string(*t.bars), std::to_string(song.totalBars()), song.totalBars() == *t.bars));
            if (t.motif)
                if (auto s = addMotifResults(out, t, a.bible, song, i); !s.ok()) return s.error();
        }
        for (const auto& f : out.fields) {
            failed = failed || f.outcome == "fail";
            unmeasured = unmeasured || f.outcome == "not_measured";
        }
        if (!out.fields.empty()) report.tracks.push_back(std::move(out));
    }
    report.outcome = failed ? "fail" : unmeasured ? "not_measured" : "pass";
    return report;
}

Json slotReportToJson(const SlotReport& r) {
    Json j = Json::object();
    j["outcome"] = r.outcome;
    Json tracks = Json::array();
    for (const auto& t : r.tracks) {
        Json fields = Json::array();
        for (const auto& f : t.fields) {
            Json x = Json::object();
            x["field"] = f.field;
            x["outcome"] = f.outcome;
            x["wanted"] = f.wanted;
            x["found"] = f.found;
            x["reason"] = f.reason;
            fields.push(x);
        }
        Json x = Json::object();
        x["id"] = t.track;
        x["fields"] = fields;
        tracks.push(x);
    }
    j["tracks"] = tracks;
    j["note"] = "compares the plan of a slot with its song, no judgement of quality; brightness is the mean pitch, a stand-in";
    return j;
}

}  // namespace mg::album
