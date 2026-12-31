// MG-5379. See promote_dialog.h.
#include "promote_dialog.h"

#include <QDialogButtonBox>
#include <QLabel>
#include <QPlainTextEdit>
#include <QPushButton>
#include <QVBoxLayout>

#include "midigenesis/workspace/promotion_view.h"
#include "midigenesis/workspace/promotion_words.h"

namespace mg::gui {

PromotionList promotionList(ws::WorkspaceService& song, const QString& revision, const QString& hash, const QString& branch, const QString& branchName) {
    PromotionList list;
    if (const auto now = song.snapshot(branch.toStdString()); now.ok()) list.branchVersion = now->revision.id;
    const auto unread = [&](const Error& e) {
        list.text = QObject::tr("The changes of this candidate could not be read (%1): %2").arg(QString::fromStdString(e.code), QString::fromStdString(e.message));
        return list;
    };
    const ws::PromotionRequest request{revision.toStdString(), hash.toStdString(), {}, {}, {}, std::nullopt};
    const auto preview = ws::previewWholeDraft(song, request, branch.toStdString());
    if (!preview.ok()) return unread(preview.error());
    if (preview->targetHead) list.branchVersion = *preview->targetHead;
    const auto words = ws::promotionWords(song, preview.value(), branchName.toStdString());
    if (!words.ok()) return unread(words.error());
    list.text = QString::fromStdString(words.value());
    return list;
}

PromoteDialog::PromoteDialog(const QString& candidate, const QString& changes, const QString& branchThatChanged, QWidget* parent) : QDialog(parent) {
    setObjectName("promoteDialog");
    setWindowTitle(tr("Promote candidate"));
    setAccessibleName(tr("Promote candidate"));
    auto* lay = new QVBoxLayout(this);
    QString head = candidate;
    if (!branchThatChanged.isEmpty()) head += "\n\n" + tr("Branch %1 changed since this list was made. This is the new list.").arg(branchThatChanged);
    auto* about = new QLabel(head, this);
    about->setObjectName("promoteAbout");
    about->setTextFormat(Qt::PlainText);
    about->setWordWrap(true);
    lay->addWidget(about);
    auto* list = new QPlainTextEdit(changes, this);
    list->setObjectName("promoteChanges");
    list->setAccessibleName(tr("Changes and conflicts of the candidate"));
    list->setReadOnly(true);
    list->setTextInteractionFlags(Qt::TextSelectableByMouse | Qt::TextSelectableByKeyboard);
    list->setTabChangesFocus(true);
    lay->addWidget(list, 1);
    auto* box = new QDialogButtonBox(this);
    const auto add = [&](const QString& text, const char* name, const QString& choice) {
        auto* b = box->addButton(text, QDialogButtonBox::ActionRole);
        b->setObjectName(name);
        b->setAutoDefault(false);  // Enter stays with Cancel
        connect(b, &QPushButton::clicked, this, [this, choice] {
            choice_ = choice;
            accept();
        });
    };
    add(tr("Keep as a named alternative"), "promoteAsAlternative", QStringLiteral("alternative"));
    add(tr("Stage into the active branch"), "promoteIntoBranch", QStringLiteral("stage"));
    auto* cancel = box->addButton(QDialogButtonBox::Cancel);
    cancel->setDefault(true);
    connect(box, &QDialogButtonBox::rejected, this, &QDialog::reject);
    lay->addWidget(box);
    resize(640, 420);
    list->setFocus();
}

}  // namespace mg::gui
