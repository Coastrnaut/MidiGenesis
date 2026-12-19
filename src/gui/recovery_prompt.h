#pragma once
// MG-1632: the legacy recovery offer (an .mgproj session that closed without saving left a recovery journal) asks Yes
// (restore), No (keep the journal for later) or Discard; Escape and the close button choose No. Discard asks a second
// question whose default, Escape and close button keep the journal, so only a confirmed discard deletes it. The offer
// itself is a standard question in MainWindow::build (src/gui/mainwindow.cpp). Contract:
// specs/1632-mg-1632-song-workspace-musician-persist-part-1-of-2-part-3/contracts/recovery-offer.md.
class QWidget;

namespace mg::gui {

enum class JournalOffer { Restore, Keep, Discard };

// The second question of Discard: true only when the person chose Discard there.
bool confirmJournalDiscard(QWidget* parent);

}  // namespace mg::gui
