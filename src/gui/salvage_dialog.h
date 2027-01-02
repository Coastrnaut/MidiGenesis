#pragma once
// MG-5385: the window part of salvage restore (MG-1641): the question before it and the report of what was saved and lost.
#include <QDialog>
#include <QString>

#include "midigenesis/workspace/salvage_restore.h"

namespace mg::gui {

// The song file in a song folder or in the folder of a backup or an upgrade copy; empty: there is none.
QString salvageSource(const QString& folder);
// A restore that was refused with this code failed on the copy itself, not on the place for the new song or on the version of the program.
bool damagedCopy(const QString& code);
// The report in a person's words: the counts, each lost version, the branches that start elsewhere and what isn't carried.
QString salvageReportText(const ws::SalvageReport& report);
// True: the person chose salvage. Enter and Esc say no. `refusal` is what a restore said, or empty.
bool askSalvage(QWidget* parent, const QString& refusal);

class SalvageReportDialog : public QDialog {
    Q_OBJECT
public:
    explicit SalvageReportDialog(const QString& text, QWidget* parent = nullptr);
};

}  // namespace mg::gui
