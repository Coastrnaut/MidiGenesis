// MG-4341: see the header.
#include "private_marks_panel.h"

#include <QComboBox>
#include <QFormLayout>
#include <QHBoxLayout>
#include <QLabel>
#include <QListWidget>
#include <QMessageBox>
#include <QPushButton>
#include <QSpinBox>
#include <QVBoxLayout>
#include <algorithm>

#include "accessible_naming.h"
#include "document.h"
#include "midigenesis/workspace/private_present.h"
#include "private_line.h"

namespace mg::gui {

namespace {

template <class W>
W* named(W* w, const QString& accessible) {
    w->setAccessibleName(accessible);
    return w;
}

QLabel* wrapped(QWidget* parent, const QString& accessible) {
    auto* l = named(new QLabel(parent), accessible);
    l->setTextFormat(Qt::PlainText);
    l->setWordWrap(true);
    l->setTextInteractionFlags(Qt::TextSelectableByMouse | Qt::TextSelectableByKeyboard);
    return l;
}

}  // namespace

PrivateMarksDialog::PrivateMarksDialog(StudioDocument* doc, StableId track, int startBar, int endBar, QWidget* parent) : QDialog(parent), doc_(doc) {
    setObjectName(QStringLiteral("privateMarksDialog"));
    setWindowTitle(tr("Private parts"));
    const Composition song = doc_->comp();
    state_ = new PrivateLine([doc] { return doc->presentPrivateMarks(); }, this);
    kind_ = named(new QComboBox(this), tr("What to mark private"));
    kind_->addItem(tr("Tracks"), int(PrivateMarkKind::Track));
    kind_->addItem(tr("Bars of the ticked tracks"), int(PrivateMarkKind::Bars));
    kind_->addItem(tr("A section"), int(PrivateMarkKind::Section));
    kind_->addItem(tr("The whole song"), int(PrivateMarkKind::Song));
    tracks_ = named(new QListWidget(this), tr("Tracks to mark; the space bar ticks a track"));
    int row = 0;
    for (std::size_t i = 0; i < song.tracks.size(); ++i) {
        const auto& t = song.tracks[i];
        auto* item = new QListWidgetItem(QString::fromStdString(t.name.empty() ? roleName(t.role) : t.name), tracks_);
        item->setData(Qt::UserRole, QVariant::fromValue<qulonglong>(t.id));
        item->setFlags(item->flags() | Qt::ItemIsUserCheckable);
        item->setCheckState(Qt::Unchecked);
        if (t.id == track) row = int(i);
    }
    tracks_->setCurrentRow(row);
    section_ = named(new QComboBox(this), tr("Section to mark"));
    for (const auto& s : song.sections)
        section_->addItem(tr("%1 (bars %2-%3)").arg(QString::fromStdString(s.label)).arg(s.startBar + 1).arg(s.startBar + s.bars));
    const int bars = std::max(1, song.totalBars());
    first_ = named(new QSpinBox(this), tr("First bar to mark"));
    last_ = named(new QSpinBox(this), tr("Last bar to mark"));
    first_->setRange(1, bars);
    last_->setRange(1, bars);
    first_->setValue(endBar > startBar ? startBar + 1 : 1);
    last_->setValue(endBar > startBar ? endBar : 1);
    mark_ = named(new QPushButton(tr("&Mark private"), this), tr("Mark private"));
    mark_->setAutoDefault(false);
    notice_ = wrapped(this, tr("What a private mark does"));
    list_ = named(new QListWidget(this), tr("Private parts of this song"));
    remove_ = named(new QPushButton(tr("&Remove the mark..."), this), tr("Remove the chosen mark; a question comes first"));
    remove_->setAutoDefault(false);
    settle_ = named(new QPushButton(tr("&Settle as private song"), this), tr("Settle marks that can't be read or lost their place: the whole song becomes private"));
    settle_->setAutoDefault(false);
    openCopy_ = named(new QPushButton(tr("&Open to AI"), this), tr("Open this song to AI; its own private marks stay"));
    openCopy_->setAutoDefault(false);
    close_ = named(new QPushButton(tr("&Close"), this), tr("Close"));
    close_->setAutoDefault(false);
    status_ = wrapped(this, tr("Result"));
    kind_->setObjectName(QStringLiteral("privateKind"));
    tracks_->setObjectName(QStringLiteral("privateTracks"));
    section_->setObjectName(QStringLiteral("privateSection"));
    first_->setObjectName(QStringLiteral("privateFirstBar"));
    last_->setObjectName(QStringLiteral("privateLastBar"));
    mark_->setObjectName(QStringLiteral("privateMark"));
    notice_->setObjectName(QStringLiteral("privateNotice"));
    list_->setObjectName(QStringLiteral("privateList"));
    remove_->setObjectName(QStringLiteral("privateRemove"));
    settle_->setObjectName(QStringLiteral("privateSettle"));
    openCopy_->setObjectName(QStringLiteral("privateOpenCopy"));
    close_->setObjectName(QStringLiteral("privateClose"));
    status_->setObjectName(QStringLiteral("privateStatus"));

    auto* form = new QFormLayout;
    form->addRow(tr("&What:"), kind_);
    form->addRow(tr("&Tracks:"), tracks_);
    form->addRow(tr("S&ection:"), section_);
    form->addRow(tr("&First bar:"), first_);
    form->addRow(tr("&Last bar:"), last_);
    auto* buttons = new QHBoxLayout;
    buttons->addWidget(remove_);
    buttons->addWidget(settle_);
    buttons->addWidget(openCopy_);
    buttons->addStretch();
    buttons->addWidget(close_);
    auto* layout = new QVBoxLayout(this);
    layout->addWidget(state_);
    layout->addLayout(form);
    layout->addWidget(notice_);
    layout->addWidget(mark_);
    layout->addWidget(list_);
    layout->addLayout(buttons);
    layout->addWidget(status_);
    QWidget* const order[] = {kind_, tracks_, section_, first_, last_, mark_, list_, remove_, settle_, openCopy_, close_};
    for (std::size_t i = 1; i < std::size(order); ++i) setTabOrder(order[i - 1], order[i]);
    exposeLabelTextTree(this);

    connect(kind_, &QComboBox::currentIndexChanged, this, [this] { kindChanged(); });
    connect(mark_, &QPushButton::clicked, this, [this] { mark(); });
    connect(remove_, &QPushButton::clicked, this, [this] { removeChosen(); });
    connect(settle_, &QPushButton::clicked, this, [this] { settle(); });
    connect(openCopy_, &QPushButton::clicked, this, [this] { openCopy(); });
    connect(close_, &QPushButton::clicked, this, &QDialog::reject);
    connect(doc_, &StudioDocument::changed, this, [this] { refresh(); });
    kindChanged();
    refresh();
    kind_->setFocus();
}

QLabel* PrivateMarksDialog::stateLabel() const { return state_; }

void PrivateMarksDialog::kindChanged() {
    const auto kind = PrivateMarkKind(kind_->currentData().toInt());
    tracks_->setEnabled(kind == PrivateMarkKind::Track || kind == PrivateMarkKind::Bars);
    section_->setEnabled(kind == PrivateMarkKind::Section);
    first_->setEnabled(kind == PrivateMarkKind::Bars);
    last_->setEnabled(kind == PrivateMarkKind::Bars);
}

void PrivateMarksDialog::refresh() {
    const auto present = doc_->presentPrivateMarks();
    state_->refresh();
    const int row = list_->currentRow();
    list_->clear();
    for (const auto& m : present.marks) {
        QString text = QString::fromStdString(describePrivateMark(m, doc_->comp()));
        if (!m.at.empty()) text += tr(", since %1").arg(QString::fromStdString(m.at));
        if (m.by == "program") text += tr(", set by the program");
        auto* item = new QListWidgetItem(text, list_);
        item->setData(Qt::UserRole, QString::fromStdString(m.id));
    }
    if (list_->count() > 0) list_->setCurrentRow(std::clamp(row, 0, list_->count() - 1));
    remove_->setEnabled(list_->count() > 0 && present.state != PrivateState::Unreadable);  // a closed copy shows its own marks; it is opened or settled first
    settle_->setEnabled(present.state == PrivateState::Unreadable || present.state == PrivateState::Unsettled);
    openCopy_->setVisible(present.personOpens());
    mark_->setEnabled(present.state != PrivateState::Unreadable);
    notice_->setText(QString::fromStdString(ws::privateMarkNotice(doc_->earlierSends())));
}

std::vector<StableId> PrivateMarksDialog::chosenTracks() const {
    std::vector<StableId> out;
    for (int i = 0; i < tracks_->count(); ++i)
        if (tracks_->item(i)->checkState() == Qt::Checked) out.push_back(static_cast<StableId>(tracks_->item(i)->data(Qt::UserRole).toULongLong()));
    // Without a tick the track under the cursor is meant, so one track needs no extra step.
    if (out.empty() && tracks_->currentItem()) out.push_back(static_cast<StableId>(tracks_->currentItem()->data(Qt::UserRole).toULongLong()));
    return out;
}

void PrivateMarksDialog::mark() {
    PrivateMarkPlace place;
    place.kind = PrivateMarkKind(kind_->currentData().toInt());
    if (place.kind == PrivateMarkKind::Track || place.kind == PrivateMarkKind::Bars) place.tracks = chosenTracks();
    if (place.kind == PrivateMarkKind::Bars) {
        // Every track ticked means the bars themselves, so a track that comes later is covered too.
        if (int(place.tracks.size()) == tracks_->count()) place.tracks.clear();
        place.startBar = first_->value() - 1;
        place.endBar = last_->value();
    }
    if (place.kind == PrivateMarkKind::Section) place.section = static_cast<std::size_t>(std::max(0, section_->currentIndex()));
    auto wanted = privateMarkFor(doc_->comp(), place);
    if (!wanted.ok()) {
        status_->setText(tr("Not marked: %1.").arg(QString::fromStdString(wanted.error().message)));
        return;
    }
    const QString what = QString::fromStdString(describePrivateMark(wanted.value(), doc_->comp()));
    ws::PrivateMarksChange change;
    change.add = std::move(wanted).take();
    QString why;
    const bool done = doc_->changePrivateMarks(std::move(change), &why);
    refresh();
    status_->setText(done ? tr("Now private: %1.").arg(what) : tr("Not marked: %1.").arg(why));
}

void PrivateMarksDialog::removeChosen() {
    auto* item = list_->currentItem();
    if (!item) return;
    const std::string id = item->data(Qt::UserRole).toString().toStdString();
    const auto present = doc_->presentPrivateMarks();
    const auto it = std::find_if(present.marks.begin(), present.marks.end(), [&](const PrivateMark& m) { return m.id == id; });
    if (it == present.marks.end()) return refresh();
    QMessageBox box(QMessageBox::Question, windowTitle(), tr("Remove this private mark?"), QMessageBox::NoButton, this);
    box.setObjectName(QStringLiteral("privateRemoveBox"));
    box.setTextFormat(Qt::PlainText);
    box.setInformativeText(QString::fromStdString(privateRemovalText(*it, doc_->comp())));
    auto* yes = box.addButton(tr("Re&move it"), QMessageBox::DestructiveRole);
    yes->setObjectName(QStringLiteral("privateRemoveYes"));
    auto* no = box.addButton(tr("&Keep it private"), QMessageBox::RejectRole);
    no->setObjectName(QStringLiteral("privateRemoveNo"));
    box.setDefaultButton(no);
    box.setEscapeButton(no);
    box.exec();
    if (box.clickedButton() != yes) {
        status_->setText(tr("Nothing changed; the part stays private."));
        return;
    }
    ws::PrivateMarksChange change;
    change.remove = {id};
    QString why;
    const bool done = doc_->changePrivateMarks(std::move(change), &why);
    refresh();
    status_->setText(done ? tr("The mark is removed.") : tr("Not removed: %1.").arg(why));
}

void PrivateMarksDialog::settle() {
    ws::PrivateMarksChange change;
    change.settle = true;
    QString why;
    const bool done = doc_->changePrivateMarks(std::move(change), &why);
    refresh();
    // Owner wording (draft): words-private.md 906, 915 and 916.
    const auto present = doc_->presentPrivateMarks();
    const bool closed = present.state == PrivateState::Unreadable;
    status_->setText(!done                 ? tr("Not settled: %1.").arg(why)
                     : closed && present.damagedHistory
                         ? tr("The whole song has a private mark now. It is still closed to AI as well, because a history record is damaged.")
                     : closed ? tr("The whole song has a private mark now. It is still closed to AI as well, because some private marks can't be read.")
                     : list_->count() > 1 ? tr("Settled: the whole song is private now. The marks it had stay.")
                                          : tr("Settled: the whole song is private now, under one mark."));
}

void PrivateMarksDialog::openCopy() {
    const bool damaged = doc_->presentPrivateMarks().damagedHistory;
    ws::PrivateMarksChange change;
    change.openCopy = true;
    QString why;
    const bool done = doc_->changePrivateMarks(std::move(change), &why);
    refresh();
    // Owner wording (draft): words-private.md 905, and 917 for a damaged history record. The pressed button is hidden now, so Close takes the focus.
    if (done) close_->setFocus();
    status_->setText(!done                              ? tr("Not opened: %1.").arg(why)
                     : damaged && doc_->presentPrivateMarks().any() ? tr("Opened, but this song has private marks, so no AI gets it.")
                     : damaged ? tr("This song is open to AI now. The damaged history record stays as it is.")
                     : doc_->presentPrivateMarks().any() ? tr("Opened, but this copy has private marks of its own, so no AI gets it.")
                                                         : tr("This copy is open to AI now."));
}

}  // namespace mg::gui
