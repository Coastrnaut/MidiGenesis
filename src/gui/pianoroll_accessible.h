#pragma once
// MG-530 custom piano accessibility: the layered roll's notes as accessible child items.
//
// The roll is one custom-painted surface. Its accessibility interface (role List) exposes the roll's own child widgets
// (the MG-415 overlap pick list) followed by one ListItem per note in view (mg::roll::accessibleNotes, ordered by
// start, pitch descending, track, note ID; capped, the note cursor always included). Item names come from the Qt-free
// describeNote; the roll's value is the summary (cursor note, selection count, active track, notes in view). Items
// are registered in Qt's accessibility cache keyed by note ID and deleted when their note leaves the list, so an item
// is never re-bound to another note (S710). Events (only while an accessibility client is active): Focus with the
// cursor item after a cursor move, SelectionWithin after a selection change, NameChanged for items whose text changed,
// ValueChanged on the roll when the summary or the item set changed. Keyboard focus is never moved. Nothing here
// edits the song or writes anything.
#include <QString>
#include <cstddef>
#include <unordered_map>
#include <vector>

#include "midigenesis/pianoroll/accessible_notes.h"

namespace mg::gui {

class LayeredRollWidget;

struct RollAccessState {
    mg::roll::AccessibleNoteList list;
    std::vector<QString> names;  // parallel to list.notes
    QString summary;
    StableId cursor = 0;
    std::vector<StableId> selected;
    bool dirty = true;
    std::unordered_map<StableId, unsigned> ids;  // note ID -> registered QAccessible::Id
    int indexOf(StableId noteId) const;
    RollAccessState() = default;
    RollAccessState(const RollAccessState&) = delete;
    RollAccessState& operator=(const RollAccessState&) = delete;
    ~RollAccessState();  // deletes the registered item interfaces
};

// Installs the accessibility factory for LayeredRollWidget (idempotent).
void installRollAccessibility();
// notify = true (the roll, after every state change): rebuilds the list and raises events for what changed; without
// an active accessibility client it only marks the state dirty. notify = false (lazy rebuild on a query): rebuilds
// without events.
void refreshRollAccessibility(LayeredRollWidget& roll, RollAccessState& state, bool notify);
// MG-2522: the words of one note of the roll (as its item would be named, without cursor and selection states), for an
// announcement; "" when the note is not in the roll's scene.
QString describeRollNote(const LayeredRollWidget& roll, StableId noteId);

}  // namespace mg::gui
