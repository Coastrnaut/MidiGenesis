// MG-503 candidate annotation panel.
#include "candidate_annotation_panel.h"

#include <algorithm>

#include <QCheckBox>
#include <QDateTime>
#include <QFormLayout>
#include <QHBoxLayout>
#include <QLabel>
#include <QLineEdit>
#include <QListWidget>
#include <QPlainTextEdit>
#include <QPushButton>
#include <QVBoxLayout>

#include "accessible_naming.h"
#include "midigenesis/orchestration/candidate_store.h"

namespace mg::gui {

namespace {
QString q(const std::string& s) { return QString::fromStdString(s); }
QString shortHash(const std::string& h) { return q(h.substr(0, 12)); }
QString joinTags(const std::vector<std::string>& tags) {
    QStringList l;
    for (const auto& t : tags) l << q(t);
    return l.join(", ");
}
}  // namespace

CandidateAnnotationPanel::CandidateAnnotationPanel(ws::WorkspaceService& song, QWidget* parent) : QWidget(parent), song_(&song) {
    setObjectName("candidateAnnotationPanel");
    setAccessibleName(tr("Candidate annotations"));
    auto* root = new QVBoxLayout(this);
    candidateLabel_ = new QLabel(this);
    candidateLabel_->setObjectName("candidateAnnotationCandidate");
    candidateLabel_->setAccessibleDescription(tr("Candidate being annotated"));
    candidateLabel_->setWordWrap(true);
    root->addWidget(candidateLabel_);
    auto* form = new QFormLayout();
    note_ = new QPlainTextEdit(this);
    note_->setObjectName("candidateAnnotationNote");
    note_->setAccessibleName(tr("Your note about this candidate"));
    note_->setTabChangesFocus(true);
    form->addRow(tr("&Note"), note_);
    favorite_ = new QCheckBox(tr("Fav&ourite"), this);
    favorite_->setObjectName("candidateAnnotationFavorite");
    favorite_->setAccessibleName(tr("Mark this candidate as a favourite"));
    form->addRow(QString(), favorite_);
    tags_ = new QLineEdit(this);
    tags_->setObjectName("candidateAnnotationTags");
    tags_->setAccessibleName(tr("Tags, separated by commas"));
    form->addRow(tr("T&ags"), tags_);
    root->addLayout(form);
    auto* buttons = new QHBoxLayout();
    save_ = new QPushButton(tr("&Save annotation"), this);
    save_->setObjectName("candidateAnnotationSave");
    save_->setAccessibleName(tr("Save the note, favourite and tags; the music is not changed"));
    clear_ = new QPushButton(tr("C&lear annotation"), this);
    clear_->setObjectName("candidateAnnotationClear");
    clear_->setAccessibleName(tr("Clear the note, favourite and tags of this candidate"));
    buttons->addWidget(save_);
    buttons->addWidget(clear_);
    root->addLayout(buttons);
    auto* filters = new QHBoxLayout();
    tagFilter_ = new QLineEdit(this);
    tagFilter_->setObjectName("candidateAnnotationTagFilter");
    tagFilter_->setAccessibleName(tr("Show only candidates with this tag"));
    tagFilter_->setPlaceholderText(tr("Filter by tag"));
    favoritesOnly_ = new QCheckBox(tr("Favourites onl&y"), this);
    favoritesOnly_->setObjectName("candidateAnnotationFavoritesOnly");
    favoritesOnly_->setAccessibleName(tr("Show only favourite candidates"));
    filters->addWidget(tagFilter_, 1);
    filters->addWidget(favoritesOnly_);
    root->addLayout(filters);
    list_ = new QListWidget(this);
    list_->setObjectName("candidateAnnotationList");
    list_->setAccessibleName(tr("Annotated candidates of this task"));
    root->addWidget(list_, 1);
    status_ = new QLabel(this);
    status_->setObjectName("candidateAnnotationStatus");
    status_->setAccessibleDescription(tr("Annotation status"));
    status_->setWordWrap(true);
    root->addWidget(status_);
    connect(save_, &QPushButton::clicked, this, [this] { save(); });
    connect(clear_, &QPushButton::clicked, this, [this] { clear(); });
    connect(tagFilter_, &QLineEdit::textChanged, this, [this] { refreshList(); });
    connect(favoritesOnly_, &QCheckBox::toggled, this, [this] { refreshList(); });
    exposeLabelTextTree(this);
    candidateLabel_->setText(tr("No candidate selected."));
}

bool CandidateAnnotationPanel::setCandidate(const QString& recordHash) {
    auto l = orch::loadCandidate(*song_, recordHash.toStdString());
    if (!l.ok()) {
        have_ = false;
        candidateLabel_->setText(tr("The candidate could not be read: %1").arg(q(l.error().message)));
        return false;
    }
    have_ = true;
    candidate_ = recordHash;
    task_ = l.value().record.task;
    candidateLabel_->setText(tr("Candidate %1 of role %2. Your annotation stays on this computer and never changes the music.")
                                 .arg(shortHash(l.value().recordHash), q(l.value().record.provenance.role)));
    auto a = orch::candidateAnnotation(*song_, recordHash.toStdString());
    note_->clear();
    favorite_->setChecked(false);
    tags_->clear();
    if (a.ok() && a.value()) {
        note_->setPlainText(q(a.value()->content.note));
        favorite_->setChecked(a.value()->content.favorite);
        tags_->setText(joinTags(a.value()->content.tags));
    } else if (!a.ok()) {
        status_->setText(tr("The annotation could not be read: %1").arg(q(a.error().message)));
    }
    refreshList();
    return true;
}

void CandidateAnnotationPanel::setNote(const QString& text) { note_->setPlainText(text); }
void CandidateAnnotationPanel::setFavorite(bool on) { favorite_->setChecked(on); }
void CandidateAnnotationPanel::setTags(const QString& commaSeparated) { tags_->setText(commaSeparated); }
void CandidateAnnotationPanel::setTagFilter(const QString& tag) { tagFilter_->setText(tag); }
void CandidateAnnotationPanel::setFavoritesOnly(bool on) { favoritesOnly_->setChecked(on); }
QString CandidateAnnotationPanel::note() const { return note_->toPlainText(); }
bool CandidateAnnotationPanel::favorite() const { return favorite_->isChecked(); }
QString CandidateAnnotationPanel::tags() const { return tags_->text(); }

bool CandidateAnnotationPanel::save() {
    if (!have_) {
        status_->setText(tr("Select a candidate first."));
        return false;
    }
    orch::AnnotationContent c;
    c.note = note_->toPlainText().toStdString();
    c.favorite = favorite_->isChecked();
    for (const auto& t : tags_->text().split(',', Qt::SkipEmptyParts))
        if (!t.trimmed().isEmpty()) c.tags.push_back(t.trimmed().toStdString());
    const ws::UtcTime now{QDateTime::currentMSecsSinceEpoch()};
    auto r = orch::saveCandidateAnnotation(*song_, ws::processIdGenerator(), candidate_.toStdString(), c, orch::TaskActor::user(), now);
    if (!r.ok()) {
        status_->setText(tr("Not saved: %1").arg(q(r.error().message)));
        return false;
    }
    tags_->setText(joinTags(r.value().content.tags));
    status_->setText(r.value().created ? tr("Saved as version %1. The music is unchanged.").arg(r.value().version)
                                       : tr("Nothing changed since version %1.").arg(r.value().version));
    refreshList();
    return true;
}

bool CandidateAnnotationPanel::clear() {
    if (!have_) {
        status_->setText(tr("Select a candidate first."));
        return false;
    }
    const ws::UtcTime now{QDateTime::currentMSecsSinceEpoch()};
    auto r = orch::clearCandidateAnnotation(*song_, ws::processIdGenerator(), candidate_.toStdString(), orch::TaskActor::user(), now);
    if (!r.ok()) {
        status_->setText(tr("Not cleared: %1").arg(q(r.error().message)));
        return false;
    }
    note_->clear();
    favorite_->setChecked(false);
    tags_->clear();
    status_->setText(tr("Cleared (version %1). %2").arg(r.value().version).arg(q(orch::kAnnotationHistoryNotice)));
    refreshList();
    return true;
}

void CandidateAnnotationPanel::refreshList() {
    list_->clear();
    if (!have_) return;
    auto all = orch::taskAnnotations(*song_, task_);
    if (!all.ok()) {
        list_->addItem(tr("Annotations could not be read: %1").arg(q(all.error().message)));
        return;
    }
    const QString filter = tagFilter_->text().trimmed().toLower();
    for (const auto& a : all.value()) {
        if (favoritesOnly_->isChecked() && !a.content.favorite) continue;
        if (!filter.isEmpty() && std::find(a.content.tags.begin(), a.content.tags.end(), filter.toStdString()) == a.content.tags.end()) continue;
        QString line = shortHash(a.candidate);
        if (a.content.favorite) line += " " + tr("[favourite]");
        if (!a.content.tags.empty()) line += " " + tr("tags: %1").arg(joinTags(a.content.tags));
        if (!a.content.note.empty()) line += " - " + q(a.content.note).section('\n', 0, 0);
        list_->addItem(line);
    }
    if (list_->count() == 0) list_->addItem(tr("No annotated candidates match."));
}

QStringList CandidateAnnotationPanel::listLines() const {
    QStringList out;
    for (int i = 0; i < list_->count(); ++i) out << list_->item(i)->text();
    return out;
}

QString CandidateAnnotationPanel::statusText() const { return status_->text(); }

}  // namespace mg::gui
