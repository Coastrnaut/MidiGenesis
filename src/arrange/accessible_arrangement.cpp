// MG-531 accessible arrangement (see include/midigenesis/arrange/accessible_arrangement.h). Qt-free; reads only.
#include "midigenesis/arrange/accessible_arrangement.h"

#include <algorithm>
#include <sstream>
#include "midigenesis/timeline/status_words.h"

namespace mg::arrange {

const std::vector<KeyEquivalent>& timelineKeyEquivalents() {
    static const std::vector<KeyEquivalent> table = {
        {"marker.click", "Click a section marker", "Left or Right to the section, then Enter or Space",
         "Focused section; its range over all tracks; section and range notices"},
        {"lane.click", "Click a lane header", "Up or Down", "Active track and track selection; track notice"},
        {"lane.ctrl_click", "Ctrl+click a lane header", "Ctrl+Up or Ctrl+Down", "Lane added to the track selection and made active"},
        {"bar.click", "Click a bar on a lane", "Ctrl+Left or Ctrl+Right (bar cursor)", "One-bar range on the lane's tracks"},
        {"bar.shift_click", "Shift+click a bar on a lane", "Shift+Left or Shift+Right", "Bar range from the anchor bar"},
        {"overview.click", "Click the overview strip", "Home, End, Page Up or Page Down", "Target position visible; follow suspended"},
        {"wheel", "Mouse wheel", "Page Up or Page Down", "View scrolled; follow suspended"},
        {"ctrl_wheel", "Ctrl+mouse wheel", "+ or -", "One zoom step"},
        {"tooltip", "Hover a section marker", "Left or Right (spoken description)", "Section description in the spoken text"},
        {"escape", "None (keyboard only)", "Esc", "Range cleared"},
        {"fit", "None (keyboard only)", "F or Shift+F", "Song, range or focused section fits the view"},
        {"listing", "None (keyboard only)", "Ctrl+L", "Whole arrangement as spoken text until the next key"},
    };
    return table;
}

namespace {

std::string trackName(const Track& t) { return t.name.empty() ? roleName(t.role) : t.name; }

std::string sectionHead(const Section& s) {
    std::ostringstream os;
    os << (s.label.empty() ? std::string("section") : s.label) << " bars " << (s.startBar + 1) << "-" << (s.startBar + s.bars);
    return os.str();
}

std::string workText(const AgentOverlay& o, const OverlayCell& cell) {
    std::string out = o.cellText(cell);
    std::string stale;
    for (auto i : cell.items)
        if (o.items[i].stale) stale += (stale.empty() ? "" : ", ") + o.items[i].id;
    if (!stale.empty()) out += " stale: " + stale + std::string(tl::kOlderVersionWords);
    return out;
}

std::size_t notesIn(const Composition& song, const Track& t, const Section& s) {
    const Tick b = song.timeMap.barToTick(std::max(0, s.startBar));
    const Tick e = song.timeMap.barToTick(std::max(0, s.startBar + s.bars));
    return std::size_t(std::count_if(t.notes.begin(), t.notes.end(), [&](const Note& n) { return n.start >= b && n.start < e; }));
}

}  // namespace

std::string cellStatusText(const Composition& song, const tl::Timeline&, StableId track, std::size_t section, const AgentOverlay* overlay) {
    std::size_t ti = song.tracks.size();
    for (std::size_t i = 0; i < song.tracks.size(); ++i)
        if (song.tracks[i].id == track) ti = i;
    if (ti == song.tracks.size()) return std::to_string(track) + ": not a track of this song";
    std::ostringstream os;
    os << trackName(song.tracks[ti]) << " (track " << (ti + 1) << " of " << song.tracks.size() << "), ";
    if (section == tl::kNoSection || section >= song.sections.size()) {
        os << "whole song: ";
        if (!overlay) {
            os << kNoOverlayText;
        } else {
            std::size_t k = 0;
            for (const auto& c : overlay->cells)
                if (c.track == int(ti)) ++k;
            if (k == 0) os << kNoWorkText;
            else os << k << (k == 1 ? " section with AI work" : " sections with AI work");
        }
        return os.str();
    }
    os << sectionHead(song.sections[section]) << ": ";
    if (!overlay) {
        os << kNoOverlayText;
    } else if (const OverlayCell* cell = overlay->cellAt(int(ti), int(section))) {
        os << workText(*overlay, *cell);
    } else {
        os << kNoWorkText;
    }
    return os.str();
}

std::string arrangementListing(const Composition& song, const tl::Timeline&, const AgentOverlay* overlay) {
    std::ostringstream os;
    os << "Arrangement: " << song.tracks.size() << (song.tracks.size() == 1 ? " track, " : " tracks, ") << song.sections.size()
       << (song.sections.size() == 1 ? " section." : " sections.");
    if (overlay) os << " AI work over version " << overlay->baseToken << "; statuses are stored states, not progress estimates.";
    else os << " " << kNoOverlayText << ".";
    for (std::size_t ti = 0; ti < song.tracks.size(); ++ti) {
        const Track& t = song.tracks[ti];
        os << "\nTrack " << (ti + 1) << " of " << song.tracks.size() << ": " << trackName(t) << ", " << t.notes.size()
           << (t.notes.size() == 1 ? " note" : " notes");
        for (std::size_t s = 0; s < song.sections.size(); ++s) {
            const std::size_t n = notesIn(song, t, song.sections[s]);
            os << "\n  " << sectionHead(song.sections[s]) << ": " << n << (n == 1 ? " note" : " notes");
            if (overlay) {
                const OverlayCell* cell = overlay->cellAt(int(ti), int(s));
                os << "; " << (cell ? workText(*overlay, *cell) : std::string(kNoWorkText));
            }
        }
    }
    if (overlay) {
        bool harmonyHeader = false;
        for (std::size_t s = 0; s < song.sections.size(); ++s)
            if (const OverlayCell* cell = overlay->cellAt(-1, int(s))) {
                if (!harmonyHeader) os << "\nHarmony:";
                harmonyHeader = true;
                os << "\n  " << sectionHead(song.sections[s]) << ": " << workText(*overlay, *cell);
            }
        os << "\nNot tied to a track or section:";
        if (overlay->unscoped.empty()) os << " none";
        for (auto i : overlay->unscoped) {
            const auto& it = overlay->items[i];
            os << "\n  " << overlayItemKindName(it.kind) << " " << it.id << " (role " << it.role << ", status " << it.status;
            if (!it.note.empty()) os << ", " << it.note;
            os << ")";
        }
    }
    return os.str();
}

int keyboardStartBar(const tl::Timeline& tl, std::optional<std::size_t> section, int firstVisibleBar) {
    const int last = std::max(0, tl.endBar() - 1);
    int bar = firstVisibleBar;
    if (section)
        for (const auto& s : tl.sections())
            if (s.index == *section) bar = s.startBar;
    return std::clamp(bar, 0, last);
}

}  // namespace mg::arrange
