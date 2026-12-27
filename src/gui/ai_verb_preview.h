#pragma once
// MG-3589 T008: the preview of one checked verb reply. It shows the changed bars, added, removed and changed notes per
// lane, the boundary state at the scope's start and end, boundary conflicts (Apply needs the person's acceptance first),
// unmet and not-checked clauses, affected ranges of a global change, and the reader's diagnostics (Apply disabled). It
// never writes; the panel applies through the MG-3590 candidate flow.
#include <QString>
#include <QWidget>

#include "midigenesis/ai/verbs.h"

class QCheckBox;
class QLabel;
class QPlainTextEdit;
class QPushButton;

namespace mg::gui {

class AiVerbPreview : public QWidget {
    Q_OBJECT
public:
    explicit AiVerbPreview(QWidget* parent = nullptr);
    // MG-4133: keptOk false shows a reply the candidate store could not keep: readable, Apply off, Cancel on.
    void show(const ai::verbs::VerbCheck& check, const QString& note = {}, bool keptOk = true);
    // MG-4260: a refusal without a checked reply (a rule, a failed call, a refused Apply): the reason, Apply off, Cancel on.
    void showRefused(const QString& reason);
    void clear();
    QString text() const;
    bool applyEnabled() const;
    void acceptConflicts(bool on);  // the person ticks "I accept the boundary conflicts"
    QPushButton* applyButton() const { return apply_; }
    QPushButton* cancelButton() const { return cancel_; }

signals:
    void applyRequested();
    void cancelRequested();

private:
    void updateApply();
    QPlainTextEdit* body_ = nullptr;
    QCheckBox* accept_ = nullptr;
    QPushButton* apply_ = nullptr;
    QPushButton* cancel_ = nullptr;
    bool hasResult_ = false, hasConflicts_ = false, hasDiagnostics_ = false, keptOk_ = true;
};

// The preview text of a check (shared by the widget and tests).
QString verbPreviewText(const ai::verbs::VerbCheck& check);
// MG-3781: what an applied edit changed, kept after Apply while a clause of the request is not met or not checked: the
// section and bars, the counts per lane and the open clauses. Empty for a verified edit and for a new song. `base` is
// the song before the edit.
QString appliedDifferenceText(const ai::verbs::VerbCheck& check, const Composition& base);

}  // namespace mg::gui
