// MG-3589 T008 verb reply preview.
#include "ai_verb_preview.h"

#include <QCheckBox>
#include <QHBoxLayout>
#include <QLabel>
#include <QPlainTextEdit>
#include <QPushButton>
#include <QVBoxLayout>

namespace mg::gui {

namespace {
QString q(const std::string& s) { return QString::fromStdString(s); }
QString joined(const std::vector<std::string>& xs) {
    QStringList l;
    for (const auto& x : xs) l << q(x);
    return l.isEmpty() ? QObject::tr("none") : l.join(", ");
}
QString laneLine(const ai::verbs::LaneChange& lc) {
    return QObject::tr("%1: %2 added, %3 removed, %4 changed").arg(q(lc.lane)).arg(lc.added).arg(lc.removed).arg(lc.changed);
}
}  // namespace

QString appliedDifferenceText(const ai::verbs::VerbCheck& c, const Composition& base) {
    namespace v = ai::verbs;
    if (c.unmet.empty() && c.notChecked.empty()) return {};
    QStringList t;
    if (c.kind == v::ReplyKind::Fragment) {
        const int first = base.timeMap.tickToBar(c.scope.begin).bar, last = base.timeMap.tickToBar(c.scope.end - 1).bar;
        QString section = QObject::tr("no section");
        for (std::size_t k = 0; k < base.sections.size(); ++k) {
            const auto& s = base.sections[k];
            if (first >= s.startBar && first < s.startBar + s.bars) section = QObject::tr("section s%1 \"%2\"").arg(k + 1).arg(q(s.label));
        }
        t << QObject::tr("Applied, not verified: %1, bars %2-%3.").arg(section).arg(first + 1).arg(last + 1);
    } else if (c.kind == v::ReplyKind::ChartFull) {
        t << QObject::tr("Applied, not verified: change to the whole song.");
        for (const auto& r : c.affectedRanges) t << QObject::tr("  affected: %1").arg(q(r));
    } else {
        return {};
    }
    for (const auto& lc : c.changes)
        if (lc.added || lc.removed || lc.changed) t << laneLine(lc);
    if (!c.unmet.empty()) t << QObject::tr("Not met: %1").arg(joined(c.unmet));
    if (!c.notChecked.empty()) t << QObject::tr("Not checked by the studio: %1").arg(joined(c.notChecked));
    return t.join("\n");
}

QString verbPreviewText(const ai::verbs::VerbCheck& c) {
    namespace v = ai::verbs;
    QStringList t;
    if (!c.diagnostics.empty()) {
        t << QObject::tr("The reply could not be read, so it cannot be applied:");
        for (const auto& d : c.diagnostics) t << "  " + q(d);
        if (!c.warnings.empty()) t << QObject::tr("Other remarks:");
        for (const auto& w : c.warnings) t << "  " + q(w);
        return t.join("\n");
    }
    switch (c.kind) {
    case v::ReplyKind::ChartSong:
        t << QObject::tr("A new song in the %1 chart dialect.").arg(q(chart::dialectName(c.dialect)));
        if (c.result) t << QObject::tr("%n section(s), %1 track(s).", nullptr, static_cast<int>(c.result->sections.size())).arg(c.result->tracks.size());
        break;
    case v::ReplyKind::Fragment:
        t << QObject::tr("Section edit, ticks %1 to %2.").arg(c.scope.begin).arg(c.scope.end);
        break;
    case v::ReplyKind::ChartFull:
        t << QObject::tr("Change to the whole song.");
        for (const auto& r : c.affectedRanges) t << QObject::tr("  affected: %1").arg(q(r));
        if (c.requestedPart.empty()) break;  // the sentence asked for the whole song
        t << QObject::tr("Requested part: %1.").arg(q(c.requestedPart));  // MG-3795
        if (c.outsidePart.empty()) t << QObject::tr("Nothing outside the requested part changes.");
        else t << QObject::tr("Outside the requested part:");
        for (const auto& r : c.outsidePart) t << "  " + q(r);
        break;
    default:
        t << q(c.text);
        return t.join("\n");
    }
    // MG-4260: before the details, so that nobody applies a song with filled rows without knowing.
    if (!c.warnings.empty()) t << QObject::tr("Remarks (the result can be applied):");
    for (const auto& w : c.warnings) t << "  " + q(w);
    for (const auto& lc : c.changes) t << laneLine(lc);
    if (c.kind == v::ReplyKind::Fragment) {
        t << QObject::tr("Sounding at the start: %1").arg(joined(c.atBegin.sounding));
        t << QObject::tr("Sounding at the end: %1").arg(joined(c.atEnd.sounding));
        if (!c.atBegin.pedal.empty() || !c.atEnd.pedal.empty())
            t << QObject::tr("Pedal down at the boundary: %1").arg(joined(c.atBegin.pedal.empty() ? c.atEnd.pedal : c.atBegin.pedal));
    }
    if (!c.conflicts.empty()) {
        t << QObject::tr("Boundary conflicts (accept them before Apply):");
        for (const auto& x : c.conflicts) t << "  " + q(x);
    }
    if (!c.unmet.empty()) t << QObject::tr("Not met: %1").arg(joined(c.unmet));
    if (!c.notChecked.empty()) t << QObject::tr("Not checked by the studio: %1").arg(joined(c.notChecked));
    return t.join("\n");
}

AiVerbPreview::AiVerbPreview(QWidget* parent) : QWidget(parent) {
    setObjectName("aiVerbPreview");
    setAccessibleName(tr("AI result preview"));
    auto* root = new QVBoxLayout(this);
    body_ = new QPlainTextEdit(this);
    body_->setObjectName("aiVerbPreviewText");
    body_->setReadOnly(true);
    body_->setAccessibleName(tr("What the AI result changes"));
    root->addWidget(body_);
    accept_ = new QCheckBox(tr("I &accept the boundary conflicts"), this);
    accept_->setObjectName("aiVerbAcceptConflicts");
    accept_->setVisible(false);
    root->addWidget(accept_);
    auto* row = new QHBoxLayout();
    apply_ = new QPushButton(tr("A&pply"), this);
    cancel_ = new QPushButton(tr("Ca&ncel result"), this);
    apply_->setObjectName("aiVerbApply");
    cancel_->setObjectName("aiVerbCancelResult");
    apply_->setAccessibleName(tr("Apply the AI result to the song"));
    cancel_->setAccessibleName(tr("Discard the AI result"));
    row->addWidget(apply_);
    row->addWidget(cancel_);
    root->addLayout(row);
    connect(apply_, &QPushButton::clicked, this, &AiVerbPreview::applyRequested);
    connect(cancel_, &QPushButton::clicked, this, &AiVerbPreview::cancelRequested);
    connect(accept_, &QCheckBox::toggled, this, [this] { updateApply(); });
    clear();
}

void AiVerbPreview::show(const ai::verbs::VerbCheck& check, const QString& note, bool keptOk) {
    QString t = verbPreviewText(check);
    if (!note.isEmpty()) t += "\n" + note;
    body_->setPlainText(t);
    hasResult_ = check.result.has_value();
    hasDiagnostics_ = !check.diagnostics.empty();
    hasConflicts_ = !check.conflicts.empty();
    keptOk_ = keptOk;
    accept_->setChecked(false);
    accept_->setVisible(hasConflicts_);
    cancel_->setEnabled(true);
    updateApply();
}

void AiVerbPreview::showRefused(const QString& reason) {
    clear();
    body_->setPlainText(reason);
    cancel_->setEnabled(true);
}

void AiVerbPreview::clear() {
    body_->clear();
    hasResult_ = hasConflicts_ = hasDiagnostics_ = false;
    keptOk_ = true;
    accept_->setVisible(false);
    cancel_->setEnabled(false);
    updateApply();
}

QString AiVerbPreview::text() const { return body_->toPlainText(); }
bool AiVerbPreview::applyEnabled() const { return apply_->isEnabled(); }
void AiVerbPreview::acceptConflicts(bool on) { accept_->setChecked(on); }

void AiVerbPreview::updateApply() {
    apply_->setEnabled(keptOk_ && hasResult_ && !hasDiagnostics_ && (!hasConflicts_ || accept_->isChecked()));
}

}  // namespace mg::gui
