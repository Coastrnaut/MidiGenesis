// MG-4903: see cli_kept_replies_dialog.h.
#include "cli_kept_replies_dialog.h"

#include <QClipboard>
#include <QDateTime>
#include <QDir>
#include <QGuiApplication>
#include <QHBoxLayout>
#include <QLabel>
#include <QListWidget>
#include <QLocale>
#include <QPlainTextEdit>
#include <QPushButton>
#include <QSignalBlocker>
#include <QStringList>
#include <QVBoxLayout>
#include <algorithm>
#include <filesystem>
#include <utility>

namespace mg::gui {

namespace {
QString verbLabel(const std::string& verb) {
    if (verb == "create") return CliKeptRepliesDialog::tr("Create");
    if (verb == "ask") return CliKeptRepliesDialog::tr("Ask");
    if (verb == "section_edit") return CliKeptRepliesDialog::tr("Section edit");
    if (verb == "global_change") return CliKeptRepliesDialog::tr("Global change");
    return QString::fromStdString(verb);
}

QString kindText(ai::CliKeptKind kind) {
    switch (kind) {
    case ai::CliKeptKind::Whole: return CliKeptRepliesDialog::tr("whole answer");
    case ai::CliKeptKind::CutOff: return CliKeptRepliesDialog::tr("answer cut off at a limit");
    case ai::CliKeptKind::NotUsed: return CliKeptRepliesDialog::tr("whole answer, not used because you cancelled");
    case ai::CliKeptKind::Output: return CliKeptRepliesDialog::tr("output of a request that failed or was stopped");
    case ai::CliKeptKind::Failed: return CliKeptRepliesDialog::tr("answer of a request that ended with an error");
    case ai::CliKeptKind::NoRecord: break;
    }
    return CliKeptRepliesDialog::tr("answer, no record of the call");
}

QString entryText(const ai::CliKeptReply& r, const std::string& openSong) {
    QStringList t{QLocale().toString(QDateTime::fromSecsSinceEpoch(r.at), QStringLiteral("d MMM yyyy HH:mm"))};
    if (!r.verb.empty()) t << verbLabel(r.verb);
    const QString model = r.model.empty() && !r.asked.empty() ? CliKeptRepliesDialog::tr("model not reported") : QString::fromStdString(r.model);
    if (!r.asked.empty()) t << CliKeptRepliesDialog::tr("%1 (asked for %2)").arg(model, QString::fromStdString(r.asked));
    else if (!model.isEmpty()) t << model;
    t << CliKeptRepliesDialog::tr("call %1").arg(static_cast<qlonglong>(r.call));
    const bool ofThisSong = !openSong.empty() && (r.song == openSong || std::find(r.storedAs.begin(), r.storedAs.end(), openSong) != r.storedAs.end());
    t << (ofThisSong                       ? CliKeptRepliesDialog::tr("this song")
          : r.song == ai::kNoSongProject   ? CliKeptRepliesDialog::tr("no saved song")
                                           : CliKeptRepliesDialog::tr("another song"));
    return t.join(QStringLiteral(", ")) + QStringLiteral(": ") + kindText(r.kind);
}

QString placeOf(const std::filesystem::path& file) { return QDir::toNativeSeparators(QString::fromStdWString(file.wstring())); }
}  // namespace

CliKeptRepliesDialog::CliKeptRepliesDialog(QWidget* parent) : QDialog(parent) {
    setObjectName(QStringLiteral("cliKeptReplies"));
    setWindowTitle(tr("Claude Code replies"));
    setAccessibleName(tr("Claude Code replies"));
    setAttribute(Qt::WA_DeleteOnClose);
    auto* lay = new QVBoxLayout(this);
    note_ = new QLabel(this);
    note_->setObjectName(QStringLiteral("cliKeptRepliesNote"));
    list_ = new QListWidget(this);
    list_->setObjectName(QStringLiteral("cliKeptRepliesList"));
    list_->setAccessibleName(tr("Kept answers, newest first"));
    place_ = new QLabel(this);
    place_->setObjectName(QStringLiteral("cliKeptRepliesPlace"));
    for (auto* label : {note_, place_}) {
        label->setTextFormat(Qt::PlainText);
        label->setWordWrap(true);
        label->setTextInteractionFlags(Qt::TextSelectableByMouse | Qt::TextSelectableByKeyboard);
    }
    text_ = new QPlainTextEdit(this);
    text_->setObjectName(QStringLiteral("cliKeptRepliesText"));
    text_->setAccessibleName(tr("The text of the chosen answer"));
    text_->setReadOnly(true);
    text_->setTabChangesFocus(true);
    lay->addWidget(note_);
    lay->addWidget(list_, 1);
    lay->addWidget(place_);
    lay->addWidget(text_, 2);
    auto* row = new QHBoxLayout;
    copy_ = new QPushButton(tr("&Copy"), this);
    copy_->setObjectName(QStringLiteral("cliKeptRepliesCopy"));
    copy_->setAccessibleName(tr("Copy the text of the chosen answer"));
    copy_->setAutoDefault(false);
    auto* close = new QPushButton(tr("C&lose"), this);
    close->setAutoDefault(false);
    row->addWidget(copy_);
    row->addStretch(1);
    row->addWidget(close);
    lay->addLayout(row);
    connect(list_, &QListWidget::currentRowChanged, this, &CliKeptRepliesDialog::choose);
    connect(copy_, &QPushButton::clicked, this, [this] { QGuiApplication::clipboard()->setText(chosen_); });
    connect(close, &QPushButton::clicked, this, &QDialog::reject);
    resize(760, 560);
}

void CliKeptRepliesDialog::showReplies(const QString& dataDir, const std::string& openSong) {
    ai::CliKeptReplies kept = ai::readCliKeptReplies(std::filesystem::path(QDir(dataDir).filePath(QStringLiteral("projects")).toStdWString()));
    replies_ = std::move(kept.replies);
    {
        const QSignalBlocker quiet(list_);
        list_->clear();
        for (const auto& r : replies_) list_->addItem(entryText(r, openSong));
        list_->setCurrentIndex(QModelIndex());  // through the view, so that its focus does not choose the first answer by itself
    }
    QStringList note;
    if (!replies_.empty()) note << tr("These answers of Claude Code are kept as files on this computer. Nothing is sent from here.");
    else if (kept.unreadableFolders == 0) note << tr("No answers of Claude Code are kept on this computer.");
    if (kept.unreadableFolders > 0) note << tr("A folder can't be read. The list may be incomplete.");
    if (kept.unreadableRecords > 0) note << tr("Some records can't be read. Details of some answers are missing.");
    note_->setText(note.join(QLatin1Char('\n')));
    choose(-1);
    list_->setFocus();
}

void CliKeptRepliesDialog::choose(int row) {
    chosen_.clear();
    text_->clear();
    place_->clear();
    copy_->setEnabled(false);
    if (row < 0 || row >= static_cast<int>(replies_.size())) return;
    const ai::CliKeptReply& r = replies_[static_cast<std::size_t>(row)];
    const QString file = placeOf(r.file);
    const auto bytes = ai::readCliKeptText(r);
    if (!bytes.ok()) {
        place_->setText(tr("This file can't be read: %1").arg(file));
        return;
    }
    chosen_ = QString::fromUtf8(bytes.value().data(), static_cast<qsizetype>(bytes.value().size()));
    if (r.kind != ai::CliKeptKind::Output) place_->setText(tr("File: %1").arg(file));
    else if (chosen_.isEmpty()) place_->setText(tr("This request failed or was stopped. Its output holds no text of an answer. File: %1").arg(file));
    else place_->setText(tr("This request failed or was stopped. This is the text that arrived. File: %1").arg(file));
    text_->setPlainText(chosen_);
    copy_->setEnabled(!chosen_.isEmpty());
}

}  // namespace mg::gui
