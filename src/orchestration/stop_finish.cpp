#include "midigenesis/orchestration/stop_finish.h"

#include <algorithm>
#include <iterator>
#include <map>
#include <tuple>
#include <vector>

namespace mg::orch {

StopFinish decideStopFinish(const StopFinishInput& in) {
    StopFinish d;
    d.source = "none";
    if (in.exportedByCampaign) {
        d.source = "campaign";
        return d;
    }
    const bool briefEnded = in.briefState == "held" || in.briefState == "failed" || in.briefState == "abandoned";
    if (in.stop == "budget" || briefEnded) {
        d.reason = in.stop == "budget" ? "budget" : "brief_" + in.briefState;
        d.why = in.stop == "budget" ? "the next Claude request would pass the stop line (80% of the run allowance)"
                                    : "the brief is " + in.briefState + " (see held)";
        d.finishOffline = in.planAccepted;
        d.announcement = in.planAccepted ? "The campaign stopped because " + d.why +
                                               "; the song was finished offline from the accepted plan (S1, seed 1) without critique, revision or selection."
                                         : "The campaign stopped because " + d.why + "; no plan was accepted, so no song was made.";
        return d;
    }
    if (in.stop == "interrupted") {
        if (in.finishOfflineChosen) {
            d.reason = "run_stopped";
            d.why = "the run was stopped and you chose to finish offline";
            d.finishOffline = in.planAccepted;
            d.announcement = in.planAccepted ? "The run was stopped and you chose to finish offline; the song was finished offline from the accepted plan "
                                               "(S1, seed 1) without critique, revision or selection."
                                             : "The run was stopped and you chose to finish offline; no plan was accepted, so no song was made.";
            return d;
        }
        d.reason = "interrupted";
        d.announcement = "interrupted; run the same command again to resume";
        if (in.planAccepted) d.offer = kFinishOfflineOffer;
        return d;
    }
    if (in.stop == "persistence") d.reason = "persistence";
    d.announcement = "no song yet";
    if (in.stop == "text_too_long") {  // MG-4314
        d.reason = "text_too_long";
        d.announcement = "The campaign stopped because the text of the next request is too long to send; it was not cut and nothing was sent. There is no song yet.";
    }
    return d;
}

Json stopFinishToJson(const StopFinish& d) {
    Json j = Json::object();
    j["source"] = d.source;
    j["reason"] = d.reason;
    j["finish_offline"] = d.finishOffline;
    j["announcement"] = d.announcement;
    j["offer"] = d.offer;
    return j;
}

namespace {
using NoteKey = std::tuple<Tick, Tick, int, int>;
std::map<std::string, std::vector<NoteKey>> notesByTrack(const Composition& c) {
    std::map<std::string, std::vector<NoteKey>> out;
    for (const auto& t : c.tracks) {
        auto& v = out[t.name];
        for (const auto& n : t.notes) v.emplace_back(n.start, n.duration, n.pitch, n.velocity);
    }
    for (auto& [name, v] : out) std::sort(v.begin(), v.end());
    return out;
}
}  // namespace

Json compareFinishVariants(const Composition& remote, const Composition& offline) {
    auto r = notesByTrack(remote), o = notesByTrack(offline);
    std::vector<std::string> names;
    for (const auto& [n, v] : r) names.push_back(n);
    for (const auto& [n, v] : o)
        if (!r.count(n)) names.push_back(n);
    std::sort(names.begin(), names.end());
    Json tracks = Json::array();
    std::int64_t tr = 0, to = 0, ts = 0, tor = 0, too = 0;
    for (const auto& name : names) {
        const auto& a = r[name];
        const auto& b = o[name];
        std::vector<NoteKey> common;
        std::set_intersection(a.begin(), a.end(), b.begin(), b.end(), std::back_inserter(common));
        const auto shared = static_cast<std::int64_t>(common.size());
        Json t = Json::object();
        t["track"] = name;
        t["remote_notes"] = static_cast<std::int64_t>(a.size());
        t["offline_notes"] = static_cast<std::int64_t>(b.size());
        t["shared"] = shared;
        t["only_remote"] = static_cast<std::int64_t>(a.size()) - shared;
        t["only_offline"] = static_cast<std::int64_t>(b.size()) - shared;
        tr += static_cast<std::int64_t>(a.size());
        to += static_cast<std::int64_t>(b.size());
        ts += shared;
        tor += static_cast<std::int64_t>(a.size()) - shared;
        too += static_cast<std::int64_t>(b.size()) - shared;
        tracks.push(t);
    }
    Json totals = Json::object();
    totals["remote_notes"] = tr;
    totals["offline_notes"] = to;
    totals["shared"] = ts;
    totals["only_remote"] = tor;
    totals["only_offline"] = too;
    Json j = Json::object();
    j["tracks"] = tracks;
    j["totals"] = totals;
    j["wording"] = (tor == 0 && too == 0) ? kVariantSameNotes : kVariantDiffers;
    return j;
}

}  // namespace mg::orch
