#pragma once
// Shared selection model (MG-434 tracks; MG-435 adds ranges). Qt-free view state: one instance per studio window,
// used by every view; never persisted, never part of the song or its undo history, holds no music.
// Listeners are called synchronously, once per effective change, after the serial is incremented; no-ops are silent.
#include <cstddef>
#include <cstdint>
#include <functional>
#include <map>
#include <optional>
#include <vector>

#include "midigenesis/core/result.h"
#include "midigenesis/core/score.h"
#include "midigenesis/pianoroll/layers.h"
#include "midigenesis/timeline/hierarchy.h"
#include "midigenesis/timeline/range.h"

namespace mg::tl {

// MG-4079: which part of the selection the person chose last. What an AI action, the inspector and the roll go by.
enum class SelectionPart : std::uint8_t { None, Notes, Range };
// Why a part is set: by the person (click, drag, key, section marker, ...), or derived again after a song change, a
// branch switch or a repaint. Derived never makes a part the newest one.
enum class SelectionCause : std::uint8_t { Person, Derived };

class SharedSelection {
public:
    using Listener = std::function<void(const SharedSelection&)>;
    std::size_t subscribe(Listener l);
    void unsubscribe(std::size_t token);

    const std::vector<StableId>& tracks() const { return tracks_; }  // sorted, unique
    StableId activeTrack() const { return active_; }                // 0 = none; otherwise in tracks()
    std::uint64_t serial() const { return serial_; }
    bool isSelected(StableId id) const;

    // additive=false: tracks = {id}; additive=true: tracks += id. active = id. id 0 clears everything.
    bool selectTrack(StableId id, bool additive = false);
    bool setActiveTrack(StableId id);  // 0 or a selected track; otherwise refused (false, no change)
    bool clearTracks();
    bool reconcile(const Timeline& tl);  // drop tracks that are no longer lanes

    // MG-4079: the part chosen last; never an empty one (the other part takes over). gesture() rises with every choice of
    // the person that changed something, so a view can tell a choice from a part that was derived again.
    SelectionPart newest() const { return newest_; }
    std::uint64_t gesture() const { return gesture_; }

    // MG-435: at most one range scope. Setting an equal scope is a no-op (no notification), unless the person makes it
    // the newest part by that.
    const std::optional<RangeScope>& range() const { return range_; }
    bool setRange(RangeScope r, SelectionCause cause = SelectionCause::Person);
    // MG-2888: a person chose this range in a view. A choice also when it is set and newest already, so a piano roll selects its notes again.
    void chooseRange(RangeScope r);
    bool clearRange();

    // MG-419: selected note IDs shared by every view (sorted unique; view state). Equal sets are no-ops, as above.
    const std::vector<StableId>& notes() const { return notes_; }
    bool setNotes(std::vector<StableId> ids, SelectionCause cause = SelectionCause::Person);
    bool clearNotes();

protected:
    void changed();  // increments the serial and notifies

private:
    bool choose(SelectionPart part, SelectionCause cause, bool setChanged);  // the newest part after a set; notifies

    std::vector<StableId> tracks_;
    StableId active_ = 0;
    std::optional<RangeScope> range_;
    std::vector<StableId> notes_;
    SelectionPart newest_ = SelectionPart::None;
    std::uint64_t gesture_ = 0;
    std::uint64_t serial_ = 0;
    std::size_t nextToken_ = 1;
    std::map<std::size_t, Listener> listeners_;
};

// Applies the shared active track to the piano-roll layer model. Returns the layer model's own status
// (pianoroll.layer_hidden, pianoroll.unknown_track); on failure neither model changes.
Status syncActiveLayer(const SharedSelection& sel, roll::TrackLayerModel& layers);

}  // namespace mg::tl
