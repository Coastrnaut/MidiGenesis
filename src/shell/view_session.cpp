#include "midigenesis/shell/view_session.h"

#include <algorithm>

#include "midigenesis/core/json.h"
#include "midigenesis/pianoroll/viewport.h"

namespace mg::shell {

namespace {
Error err(const char* code, std::string msg) { return Error{code, std::move(msg)}; }

Status checkRanges(const ViewSession& v) {
    roll::Viewport vp;
    vp.width = 800;
    vp.height = 400;
    vp.rowHeight = v.rowHeight;
    vp.zoom = roll::Zoom{v.zoomNum, v.zoomDen};
    vp.scrollX = v.scrollX;
    vp.scrollY = v.scrollY;
    if (!vp.validate().ok()) return Status::fail("shell.view.out_of_range", "zoom, row height or scroll outside the roll's bounds");
    if (v.hiddenTracks.size() > kViewSessionMaxTracks) return Status::fail("shell.view.too_large", "too many hidden tracks");
    for (StableId id : v.hiddenTracks)
        if (id == 0) return Status::fail("shell.view.out_of_range", "track id 0");
    return okStatus();
}
}  // namespace

Result<std::string> encodeViewSession(const ViewSession& in) {
    ViewSession v = in;
    std::sort(v.hiddenTracks.begin(), v.hiddenTracks.end());
    v.hiddenTracks.erase(std::unique(v.hiddenTracks.begin(), v.hiddenTracks.end()), v.hiddenTracks.end());
    if (auto st = checkRanges(v); !st.ok()) return st.error();
    Json j = Json::object();
    j["v"] = Json(kViewSessionVersion);
    j["workspace"] = Json(std::string(workspaceId(v.workspace)));
    j["level"] = Json(std::string(levelId(v.level)));
    j["zoomNum"] = Json(v.zoomNum);
    j["zoomDen"] = Json(v.zoomDen);
    j["rowHeight"] = Json(v.rowHeight);
    j["scrollX"] = Json(v.scrollX);
    j["scrollY"] = Json(v.scrollY);
    j["inspector"] = Json(v.inspectorVisible);
    Json hidden = Json::array();
    for (StableId id : v.hiddenTracks) hidden.push(Json(static_cast<std::int64_t>(id)));
    j["hidden"] = hidden;
    j["active"] = Json(static_cast<std::int64_t>(v.activeTrack));
    std::string out = j.dump();
    if (out.size() > kViewSessionMaxBytes) return err("shell.view.too_large", "view session longer than 4096 bytes");
    return out;
}

Result<ViewSession> decodeViewSession(std::string_view text) {
    if (text.size() > kViewSessionMaxBytes) return err("shell.view.too_large", "view session longer than 4096 bytes");
    Json::Limits lim;
    lim.maxBytes = kViewSessionMaxBytes;
    lim.maxDepth = 4;
    lim.maxElements = kViewSessionMaxTracks + 32;
    const auto parsed = Json::parse(text, lim);
    if (!parsed.ok() || !parsed->isObject()) return err("shell.view.malformed", "view session is not a JSON object");
    const Json& j = parsed.value();
    if (!j["v"].isInt()) return err("shell.view.malformed", "missing version");
    if (j["v"].asInt() != kViewSessionVersion) return err("shell.view.version", "view session of another version");
    ViewSession v;
    const auto ws = parseWorkspace(j["workspace"].asString());
    const auto lv = parseLevel(j["level"].asString());
    if (!ws || !lv) return err("shell.view.malformed", "unknown workspace or level");
    v.workspace = *ws;
    v.level = *lv;
    for (const char* k : {"zoomNum", "zoomDen", "rowHeight", "scrollX", "scrollY", "active"})
        if (!j[k].isInt()) return err("shell.view.malformed", std::string("missing or non-integer ") + k);
    if (!j["inspector"].isBool() || !j["hidden"].isArray()) return err("shell.view.malformed", "inspector or hidden has the wrong type");
    v.zoomNum = j["zoomNum"].asInt();
    v.zoomDen = j["zoomDen"].asInt();
    const std::int64_t rh = j["rowHeight"].asInt();
    if (rh < 0 || rh > 1000) return err("shell.view.out_of_range", "row height");
    v.rowHeight = static_cast<int>(rh);
    v.scrollX = j["scrollX"].asInt();
    v.scrollY = j["scrollY"].asInt();
    v.inspectorVisible = j["inspector"].asBool();
    if (j["active"].asInt() < 0) return err("shell.view.out_of_range", "active track");
    v.activeTrack = static_cast<StableId>(j["active"].asInt());
    for (const Json& h : j["hidden"].asArray()) {
        if (!h.isInt() || h.asInt() <= 0) return err("shell.view.out_of_range", "hidden track id");
        v.hiddenTracks.push_back(static_cast<StableId>(h.asInt()));
    }
    std::sort(v.hiddenTracks.begin(), v.hiddenTracks.end());
    v.hiddenTracks.erase(std::unique(v.hiddenTracks.begin(), v.hiddenTracks.end()), v.hiddenTracks.end());
    if (auto st = checkRanges(v); !st.ok()) return st.error();
    return v;
}

std::string viewScopeForBranch(std::string_view branchId) {
    std::string s = "branch:" + std::string(branchId);
    if (s.size() > 64) s.resize(64);
    return s;
}

std::size_t reconcileViewSession(ViewSession& v, const std::vector<StableId>& trackIds) {
    std::size_t dropped = 0;
    auto known = [&](StableId id) { return std::find(trackIds.begin(), trackIds.end(), id) != trackIds.end(); };
    const auto before = v.hiddenTracks.size();
    v.hiddenTracks.erase(std::remove_if(v.hiddenTracks.begin(), v.hiddenTracks.end(), [&](StableId id) { return !known(id); }),
                         v.hiddenTracks.end());
    dropped += before - v.hiddenTracks.size();
    if (v.activeTrack != 0 && !known(v.activeTrack)) {
        v.activeTrack = 0;
        ++dropped;
    }
    // A view never hides every remaining track (nothing would be shown): the hidden list is dropped then.
    if (!trackIds.empty() && v.hiddenTracks.size() >= trackIds.size()) {
        dropped += v.hiddenTracks.size();
        v.hiddenTracks.clear();
    }
    return dropped;
}

std::string viewNotSavedMessage(std::string_view code) {
    return "The view of this song was not saved (" + std::string(code) + "); the song itself is not affected.";
}

}  // namespace mg::shell
