// MG-450 prompt history panel: search, reuse into the brief panel, delete with confirmation; never starts work.
#include "prompt_history_panel.h"

#include <QLabel>
#include <QLineEdit>
#include <QListWidget>
#include <QMessageBox>
#include <QPushButton>
#include <QVBoxLayout>

#include "accessible_naming.h"
#include "brief_panel.h"

namespace mg::gui {

namespace {
QString qs(const std::string& s) { return QString::fromStdString(s); }
}  // namespace

PromptHistoryPanel::PromptHistoryPanel(StudioDocument* doc, BriefPanel* target, QWidget* parent)
    : QWidget(parent), doc_(doc), target_(target) {
    setObjectName(QStringLiteral("promptHistoryPanel"));
    setWindowTitle(tr("Prompt history"));
    auto* root = new QVBoxLayout(this);
    search_ = new QLineEdit(this);
    search_->setObjectName(QStringLiteral("promptHistorySearch"));
    search_->setAccessibleName(tr("Search your past requests"));
    search_->setMaxLength(static_cast<int>(composer::kMaxHistoryQueryBytes));
    root->addWidget(search_);
    list_ = new QListWidget(this);
    list_->setObjectName(QStringLiteral("promptHistoryList"));
    list_->setAccessibleName(tr("Past requests, newest first"));
    root->addWidget(list_);
    reuse_ = new QPushButton(tr("&Reuse in the brief"), this);
    reuse_->setObjectName(QStringLiteral("promptHistoryReuse"));
    reuse_->setAccessibleName(tr("Reuse in the brief"));
    reuse_->setAccessibleDescription(tr("Puts this request back into the brief; nothing is started"));
    root->addWidget(reuse_);
    erase_ = new QPushButton(tr("&Delete words"), this);
    erase_->setObjectName(QStringLiteral("promptHistoryDelete"));
    erase_->setAccessibleName(tr("Delete words of this request"));
    erase_->setAccessibleDescription(tr("Erases the request's text; the song is not changed"));
    root->addWidget(erase_);
    status_ = new QLabel(this);
    status_->setObjectName(QStringLiteral("promptHistoryStatus"));
    status_->setWordWrap(true);
    root->addWidget(status_);
    exposeLabelTextTree(this);
    connect(search_, &QLineEdit::textChanged, this, [this] { refresh(); });
    connect(reuse_, &QPushButton::clicked, this, [this] { reuseSelected(); });
    connect(erase_, &QPushButton::clicked, this, [this] { eraseSelected(); });
    confirm_ = [this] {
        return QMessageBox::question(this, tr("Delete this request?"),
                                     tr("The words of this entry will be erased from the song's history. The song is not "
                                        "changed. The same words can still stand in other entries of this list, in the brief, in saved "
                                        "song plans, in composer sessions, and in a title or folder name made from them. MidiGenesis "
                                        "can't erase them there: plans and sessions are records that are only added to. Archives you "
                                        "make later contain them. Continue?"), QMessageBox::Yes | QMessageBox::No, QMessageBox::No) == QMessageBox::Yes;  // MG-4864
    };
    refresh();
}

void PromptHistoryPanel::showEvent(QShowEvent* e) {
    QWidget::showEvent(e);
    const qint64 seq = selectedSeq();
    refresh();
    (void)selectSeq(seq);
}

void PromptHistoryPanel::refresh() {
    list_->clear();
    if (!doc_ || !doc_->workspaceService()) {
        status_->setText(tr("Open a song workspace to see its prompt history."));
        return;
    }
    auto entries = search_->text().isEmpty() ? composer::listPrompts(*doc_->workspaceService())
                                             : composer::searchPrompts(*doc_->workspaceService(), search_->text().toStdString());
    if (!entries.ok()) {
        status_->setText(qs(entries.error().message));
        return;
    }
    for (const auto& e : entries.value()) {
        QString text = qs(ws::formatUtc(e.createdAt)).left(16).replace(QLatin1Char('T'), QLatin1Char(' ')) + QStringLiteral("  ");
        if (e.erased()) text += tr("(deleted on %1)").arg(qs(ws::formatUtc(*e.erasedAt)).left(10));
        else if (!e.brief) text += tr("(unreadable entry)");
        else text += qs(e.brief->prompt).left(120);
        auto* item = new QListWidgetItem(text, list_);
        item->setData(Qt::UserRole, QVariant::fromValue<qlonglong>(e.seq));
        item->setData(Qt::UserRole + 1, e.erased() || !e.brief);
    }
    if (list_->count() > 0) list_->setCurrentRow(0);
}

void PromptHistoryPanel::setQuery(const QString& q) { search_->setText(q); }
int PromptHistoryPanel::listedCount() const { return list_->count(); }

qint64 PromptHistoryPanel::selectedSeq() const {
    return list_->currentItem() ? list_->currentItem()->data(Qt::UserRole).toLongLong() : -1;
}

bool PromptHistoryPanel::selectSeq(qint64 seq) {
    for (int i = 0; i < list_->count(); ++i)
        if (list_->item(i)->data(Qt::UserRole).toLongLong() == seq) {
            list_->setCurrentRow(i);
            return true;
        }
    return false;
}

bool PromptHistoryPanel::reuseSelected() {
    if (!doc_ || !doc_->workspaceService() || !target_) return false;
    const qint64 seq = selectedSeq();
    if (seq < 0) return false;
    auto b = composer::reusePrompt(*doc_->workspaceService(), seq);
    if (!b.ok()) {
        status_->setText(qs(b.error().message));
        return false;
    }
    target_->setBrief(b.value());
    status_->setText(tr("The request is back in the brief as an unsaved draft; nothing was started."));
    emit reused(seq);
    return true;
}

bool PromptHistoryPanel::eraseSelected() {
    if (!doc_ || !doc_->workspaceService()) return false;
    const qint64 seq = selectedSeq();
    if (seq < 0) return false;
    if (confirm_ && !confirm_()) {
        status_->setText(tr("Nothing was deleted."));
        return false;
    }
    auto notice = composer::erasePrompt(*doc_->workspaceService(), seq, ws::Actor::user());
    if (!notice.ok()) {
        status_->setText(qs(notice.error().message));
        return false;
    }
    refresh();
    status_->setText(qs(notice.value()));
    return true;
}

QString PromptHistoryPanel::statusText() const { return status_->text(); }

}  // namespace mg::gui
