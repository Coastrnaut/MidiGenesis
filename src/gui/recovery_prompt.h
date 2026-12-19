#pragma once
// MG-1632: the two recovery questions of the studio. The legacy recovery offer (an .mgproj session that closed without
// saving left a recovery journal) asks Restore, Keep for later or Discard...; Escape and the close button keep the
// journal, and Discard asks a second question whose default, Escape and close button keep it too, so only a confirmed
// discard deletes it. The song workspace question (MG-346) offers Recover, Open read-only and Export...; Escape and the
// close button open read-only, which writes nothing. Contract:
// specs/1632-mg-1632-song-workspace-musician-persist-part-1-of-2-part-3/contracts/recovery-offer.md.
#include "document.h"

class QWidget;

namespace mg::gui {

enum class JournalOffer { Restore, Keep, Discard };

// The legacy offer. Enter restores; Escape, the close button and a declined confirmation keep the journal.
JournalOffer askJournalOffer(QWidget* parent);
// The second question of Discard: true only when the person chose Discard there.
bool confirmJournalDiscard(QWidget* parent);
// The song workspace startup question (MG-346).
StudioDocument::RecoveryChoice askWorkspaceRecovery(QWidget* parent, const ws::RecoveryScan& scan);

}  // namespace mg::gui
