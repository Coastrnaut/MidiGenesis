// MG-4123: see the header.
#include "lyric_fit_dialog.h"

#include <QComboBox>
#include <QDialogButtonBox>
#include <QFormLayout>
#include <QLabel>
#include <QPlainTextEdit>
#include <QPushButton>
#include <QVBoxLayout>

#include "document.h"
#include "midigenesis/generators/lyric_fit.h"

namespace mg::gui {

LyricFitDialog::LyricFitDialog(StudioDocument* doc, QWidget* parent) : QDialog(parent), doc_(doc) {
    setWindowTitle(tr("Fit words to melody"));
    parts_ = new QComboBox(this);
    parts_->setObjectName(QStringLiteral("lyricFitPart"));
    parts_->setAccessibleName(tr("Part"));
    int chosen = -1;
    for (const auto& t : doc_->comp().tracks) {
        const QString name = QString::fromStdString(t.name.empty() ? roleName(t.role) : t.name);
        parts_->addItem(tr("%1 (%2, %3 notes)").arg(name, QString::fromStdString(roleName(t.role))).arg(t.notes.size()),
                        QVariant::fromValue<qulonglong>(t.id));
        if (chosen < 0 && t.role == TrackRole::Lead) chosen = parts_->count() - 1;
    }
    if (chosen >= 0) parts_->setCurrentIndex(chosen);
    words_ = new QPlainTextEdit(this);
    words_->setObjectName(QStringLiteral("lyricFitWords"));
    words_->setAccessibleName(tr("Words"));
    words_->setAccessibleDescription(tr("Split syllables with a hyphen and lead a stressed syllable with an apostrophe, for example 'ev-ery 'night"));
    words_->setPlaceholderText(tr("'ev-ery 'night I 'call"));
    words_->setTabChangesFocus(true);
    auto* hint = new QLabel(tr("Split syllables with - and lead a stressed one with ' . No note changes."), this);
    hint->setWordWrap(true);
    report_ = new QLabel(this);
    report_->setObjectName(QStringLiteral("lyricFitReport"));
    report_->setAccessibleName(tr("Fit report"));
    report_->setTextFormat(Qt::PlainText);
    report_->setWordWrap(true);
    report_->setTextInteractionFlags(Qt::TextSelectableByMouse | Qt::TextSelectableByKeyboard);
    fit_ = new QPushButton(tr("&Fit"), this);
    fit_->setObjectName(QStringLiteral("lyricFitButton"));
    fit_->setAccessibleName(tr("Fit"));
    fit_->setAutoDefault(false);
    save_ = new QPushButton(tr("&Save"), this);
    save_->setObjectName(QStringLiteral("lyricFitSave"));
    save_->setAccessibleName(tr("Save"));
    save_->setEnabled(false);
    save_->setAutoDefault(false);
    close_ = new QPushButton(tr("&Close"), this);
    close_->setObjectName(QStringLiteral("lyricFitClose"));
    close_->setAccessibleName(tr("Close"));
    close_->setAutoDefault(false);

    auto* form = new QFormLayout;
    auto* partLabel = new QLabel(tr("&Part:"), this);
    partLabel->setBuddy(parts_);
    auto* wordsLabel = new QLabel(tr("&Words:"), this);
    wordsLabel->setBuddy(words_);
    form->addRow(partLabel, parts_);
    form->addRow(wordsLabel, words_);
    auto* buttons = new QDialogButtonBox(this);
    buttons->addButton(fit_, QDialogButtonBox::ActionRole);
    buttons->addButton(save_, QDialogButtonBox::AcceptRole);
    buttons->addButton(close_, QDialogButtonBox::RejectRole);
    auto* layout = new QVBoxLayout(this);
    layout->addLayout(form);
    layout->addWidget(hint);
    layout->addWidget(report_);
    layout->addWidget(buttons);
    setTabOrder(parts_, words_);
    setTabOrder(words_, fit_);
    setTabOrder(fit_, save_);
    setTabOrder(save_, close_);

    connect(fit_, &QPushButton::clicked, this, [this] { (void)fit(); });
    connect(save_, &QPushButton::clicked, this, [this] { (void)save(); });
    connect(close_, &QPushButton::clicked, this, &QDialog::reject);
    connect(parts_, &QComboBox::currentIndexChanged, this, [this] { invalidate(); });
    connect(words_, &QPlainTextEdit::textChanged, this, [this] { invalidate(); });
}

void LyricFitDialog::invalidate() {
    // Save keeps exactly what Fit showed; a changed part or text needs a new Fit.
    save_->setEnabled(false);
    fittedTrack_ = 0;
}

bool LyricFitDialog::fit() {
    invalidate();
    if (parts_->currentIndex() < 0) {
        report_->setText(tr("This song has no part."));
        return false;
    }
    const StableId id = static_cast<StableId>(parts_->currentData().toULongLong());
    const QString words = words_->toPlainText();
    auto planned = gen::planLyricFit(doc_->comp(), id, words.toStdString());
    if (!planned.ok()) {
        report_->setText(planned.error().code == "lyric.fit.no_melody" ? tr("This part has no melody to fit.")
                                                                       : tr("The words were not fitted: %1").arg(QString::fromStdString(planned.error().message)));
        return false;
    }
    QStringList lines;
    for (const auto& l : planned->lines()) lines << QString::fromStdString(l);
    report_->setText(lines.join(QLatin1Char('\n')));
    fittedTrack_ = id;
    fittedWords_ = words;
    save_->setEnabled(true);
    return true;
}

bool LyricFitDialog::save() {
    if (!fittedTrack_) return false;
    const StableId id = fittedTrack_;
    const std::string words = fittedWords_.toStdString();
    std::string done;
    QString why;
    const bool ok = doc_->apply(tr("Fit words to melody"), [&](Composition& song) -> Status {
        auto f = gen::fitLyricToTrack(song, id, words);
        if (!f.ok()) return Status(f.error());
        done = std::to_string(f->set) + " syllables set, " + std::to_string(f->leftOut) + " left out";
        return okStatus();
    }, &why);
    if (!ok) {
        report_->setText(tr("The words were not saved: %1").arg(why));
        return false;
    }
    status_ = tr("Words fitted: %1. No note changed.").arg(QString::fromStdString(done));
    accept();
    return true;
}

}  // namespace mg::gui
