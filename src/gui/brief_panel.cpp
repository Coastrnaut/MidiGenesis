// MG-447 brief panel: edits mark the workspace draft dirty; Plan song saves first and emits a ticket only after the
// stored draft matched (composer::saveForDispatch).
#include "brief_panel.h"

#include <QComboBox>
#include <QDoubleSpinBox>
#include <QFormLayout>
#include <QHBoxLayout>
#include <QLabel>
#include <QLineEdit>
#include <QPlainTextEdit>
#include <QPushButton>
#include <QSpinBox>
#include <QVBoxLayout>

#include "accessible_naming.h"
#include "private_line.h"
#include "midigenesis/composer/prompt_history.h"
#include "midigenesis/generators/genre_profiles.h"
#include "midigenesis/generators/song.h"
#include "midigenesis/theory/low_tuning.h"
#include "midigenesis/workspace/checkpoint_scheduler.h"
#include "midigenesis/workspace/plan_bridge.h"

namespace mg::gui {

namespace {
QString qs(const std::string& s) { return QString::fromStdString(s); }
std::vector<std::string> lines(const QString& text) {
    std::vector<std::string> out;
    for (const QString& l : text.split(QLatin1Char('\n'))) {
        const QString t = l.trimmed();
        if (!t.isEmpty()) out.push_back(t.toStdString());
    }
    return out;
}
// Chooses the entry of a stored value. One that the list doesn't have gets an entry of its own until the next load, so that it is
// seen and stays (MG-4942). The first entry means "not set".
void choose(QComboBox* list, const std::optional<std::string>& stored, const QString& notInList) {
    if (const int extra = list->findData(true, Qt::UserRole + 1); extra >= 0) list->removeItem(extra);
    int at = stored ? list->findData(qs(*stored), Qt::UserRole, Qt::MatchFixedString) : 0;  // capitals don't matter
    if (at < 0) {
        list->addItem(notInList.arg(qs(*stored)), qs(*stored));
        at = list->count() - 1;
        list->setItemData(at, true, Qt::UserRole + 1);
    }
    list->setCurrentIndex(at);
}
QString joined(const std::vector<std::string>& v) {
    QStringList l;
    for (const auto& s : v) l << qs(s);
    return l.join(QLatin1Char('\n'));
}
}  // namespace

BriefPanel::BriefPanel(StudioDocument* doc, QWidget* parent) : QWidget(parent), doc_(doc) {
    setObjectName(QStringLiteral("briefPanel"));
    setWindowTitle(tr("Song brief"));
    auto* root = new QVBoxLayout(this);
    auto* form = new QFormLayout;
    root->addLayout(form);

    prompt_ = new QPlainTextEdit(this);
    prompt_->setObjectName(QStringLiteral("briefPrompt"));
    prompt_->setAccessibleName(tr("Describe the song"));
    prompt_->setPlaceholderText(tr("For example: a slow, warm piano ballad that builds to a big last chorus"));
    prompt_->setTabChangesFocus(true);
    form->addRow(tr("&Description"), prompt_);

    genre_ = new QComboBox(this);
    genre_->setObjectName(QStringLiteral("briefGenre"));
    genre_->setAccessibleName(tr("Genre"));
    genre_->addItem(tr("Not set"), QString());
    for (const auto& id : gen::genreProfileIds())  // MG-4135: every style of the program's list, its name shown
        if (const auto g = gen::findGenreProfile(id); g.ok()) genre_->addItem(qs(g.value().preset.name), qs(id));
    form->addRow(tr("Gen&re"), genre_);

    mood_ = new QLineEdit(this);
    mood_->setObjectName(QStringLiteral("briefMood"));
    mood_->setAccessibleName(tr("Mood"));
    mood_->setMaxLength(static_cast<int>(composer::kMaxMoodBytes));
    form->addRow(tr("&Mood"), mood_);

    tempo_ = new QDoubleSpinBox(this);
    tempo_->setObjectName(QStringLiteral("briefTempo"));
    tempo_->setAccessibleName(tr("Tempo in beats per minute"));
    tempo_->setRange(0, composer::kMaxBriefTempo);
    tempo_->setDecimals(1);
    tempo_->setSpecialValueText(tr("Not set"));
    form->addRow(tr("Temp&o"), tempo_);

    auto* meterRow = new QHBoxLayout;
    meterNum_ = new QSpinBox(this);
    meterNum_->setObjectName(QStringLiteral("briefMeterNumerator"));
    meterNum_->setAccessibleName(tr("Beats per bar"));
    meterNum_->setRange(0, 32);
    meterNum_->setSpecialValueText(tr("Not set"));
    meterDen_ = new QComboBox(this);
    meterDen_->setObjectName(QStringLiteral("briefMeterDenominator"));
    meterDen_->setAccessibleName(tr("Beat unit"));
    for (int d : {1, 2, 4, 8, 16, 32}) meterDen_->addItem(QString::number(d), d);
    meterDen_->setCurrentText(QStringLiteral("4"));
    meterRow->addWidget(meterNum_);
    meterRow->addWidget(new QLabel(QStringLiteral("/"), this));
    meterRow->addWidget(meterDen_);
    form->addRow(tr("Meter"), meterRow);

    seconds_ = new QDoubleSpinBox(this);
    seconds_->setObjectName(QStringLiteral("briefSeconds"));
    seconds_->setAccessibleName(tr("Duration in seconds"));
    seconds_->setRange(0, composer::kMaxBriefSeconds);
    seconds_->setDecimals(0);
    seconds_->setSpecialValueText(tr("Not set"));
    form->addRow(tr("D&uration (seconds)"), seconds_);

    // MG-3538: the value below the smallest number stands for "not chosen".
    layers_ = new QSpinBox(this);
    layers_->setObjectName(QStringLiteral("briefLayers"));
    layers_->setAccessibleName(tr("Number of layers, drums included"));
    layers_->setToolTip(tr("How many tracks an AI song has, drums included. Not set: the AI decides."));
    layers_->setRange(orch::kMinSongLayers - 1, orch::kMaxSongLayers);
    layers_->setSpecialValueText(tr("Not set"));
    form->addRow(tr("&Layers"), layers_);

    tuning_ = new QComboBox(this);
    tuning_->setObjectName(QStringLiteral("briefTuning"));
    tuning_->setAccessibleName(tr("Tuning of bass and guitars"));
    tuning_->addItem(tr("Standard (bass from E1)"), QString());
    for (const auto& t : theory::lowTunings()) tuning_->addItem(qs(t.title), qs(t.id));
    form->addRow(tr("Tuning of &bass and guitars"), tuning_);  // Alt+B: G is the Generate menu

    instruments_ = new QPlainTextEdit(this);
    instruments_->setObjectName(QStringLiteral("briefInstruments"));
    instruments_->setAccessibleName(tr("Instruments, one per line"));
    instruments_->setTabChangesFocus(true);
    form->addRow(tr("&Instruments"), instruments_);

    constraints_ = new QPlainTextEdit(this);
    constraints_->setObjectName(QStringLiteral("briefConstraints"));
    constraints_->setAccessibleName(tr("Constraints, one per line"));
    constraints_->setTabChangesFocus(true);
    form->addRow(tr("&Constraints"), constraints_);

    issues_ = new QLabel(this);
    issues_->setObjectName(QStringLiteral("briefIssues"));
    issues_->setWordWrap(true);
    root->addWidget(issues_);

    root->addWidget(new PrivateLine([this] { return doc_ ? doc_->presentPrivateMarks() : PrivateMarks{}; }, this));  // MG-4341; New song... has no song yet
    plan_ = new QPushButton(tr("&Plan song"), this);
    plan_->setObjectName(QStringLiteral("briefPlan"));
    plan_->setAccessibleName(tr("Plan song"));
    plan_->setAccessibleDescription(tr("Saves the brief first; nothing is started while you type"));
    root->addWidget(plan_);

    status_ = new QLabel(this);
    status_->setObjectName(QStringLiteral("briefStatus"));
    status_->setWordWrap(true);
    root->addWidget(status_);
    exposeLabelTextTree(this);

    connect(prompt_, &QPlainTextEdit::textChanged, this, [this] { fieldChanged(prompt_); });
    connect(genre_, &QComboBox::currentIndexChanged, this, [this] { fieldChanged(genre_); });
    connect(mood_, &QLineEdit::textChanged, this, [this] { fieldChanged(mood_); });
    connect(tempo_, &QDoubleSpinBox::valueChanged, this, [this] { fieldChanged(tempo_); });
    connect(meterNum_, &QSpinBox::valueChanged, this, [this] { fieldChanged(meterNum_); });
    connect(meterDen_, &QComboBox::currentIndexChanged, this, [this] { fieldChanged(meterDen_); });
    connect(seconds_, &QDoubleSpinBox::valueChanged, this, [this] { fieldChanged(seconds_); });
    connect(layers_, &QSpinBox::valueChanged, this, [this] { fieldChanged(layers_); });
    connect(tuning_, &QComboBox::currentIndexChanged, this, [this] { fieldChanged(tuning_); });
    connect(instruments_, &QPlainTextEdit::textChanged, this, [this] { fieldChanged(instruments_); });
    connect(constraints_, &QPlainTextEdit::textChanged, this, [this] { fieldChanged(constraints_); });
    connect(plan_, &QPushButton::clicked, this, [this] { planSong(); });
    if (doc_)
        for (auto signal : {&StudioDocument::changed, &StudioDocument::saveStateChanged}) connect(doc_, signal, this, &BriefPanel::followDraft);
    reload();
}

composer::SongBrief BriefPanel::brief() const {
    composer::SongBrief b = loaded_;  // MG-4942: what no changed field replaces stays as it was, an opened text's reading too (MG-3948)
    const auto changed = [this](const QWidget* field) { return changed_.count(field) > 0; };
    const auto textOr = [](const QString& text) { return text.isEmpty() ? std::nullopt : std::optional<std::string>(text.toStdString()); };
    if (changed(genre_)) b.genre = textOr(genre_->currentData().toString());
    if (changed(mood_)) b.mood = textOr(mood_->text().trimmed());
    if (changed(tempo_)) b.tempo = tempo_->value() > 0 ? std::optional<double>(tempo_->value()) : std::nullopt;
    if (changed(meterNum_) || changed(meterDen_)) {
        b.meter.reset();
        if (meterNum_->value() > 0) b.meter = composer::Meter{meterNum_->value(), meterDen_->currentData().toInt()};
    }
    if (changed(seconds_)) b.durationSeconds = seconds_->value() > 0 ? std::optional<double>(seconds_->value()) : std::nullopt;
    if (changed(layers_)) b.layers = layers_->value() >= orch::kMinSongLayers ? std::optional<int>(layers_->value()) : std::nullopt;
    if (changed(tuning_)) b.tuning = textOr(tuning_->currentData().toString());
    if (changed(instruments_)) b.instruments = lines(instruments_->toPlainText());
    if (changed(constraints_)) b.constraints = lines(constraints_->toPlainText());
    if (const std::string text = prompt_->toPlainText().toStdString(); text != loadedPrompt_) {
        b.prompt = text;
        // A new or changed text is read as a new request. MG-4932: one over the limit can't be used until it is shortened, so the
        // readers don't search it (a pasted 1 MiB would be searched again at each key).
        if (text.size() <= composer::kMaxPromptBytes) composer::markNewBrief(b);
    }
    return b;
}

void BriefPanel::setBrief(const composer::SongBrief& b) {
    showBrief(b);
    edited();
}

void BriefPanel::showBrief(const composer::SongBrief& b) {
    loading_ = true;
    prompt_->setPlainText(qs(b.prompt));
    loadedPrompt_ = prompt_->toPlainText().toStdString();  // as read back from the widget (Qt normalises line ends)
    loaded_ = b;
    for (auto* text : {&loaded_.genre, &loaded_.mood, &loaded_.tuning})
        if (*text && (*text)->empty()) text->reset();  // an empty text is "not set"
    changed_.clear();
    const QString notInList = tr("%1 (not in this list)");
    choose(genre_, loaded_.genre, notInList);
    mood_->setText(b.mood ? qs(*b.mood) : QString());
    tempo_->setValue(b.tempo ? *b.tempo : 0.0);
    meterNum_->setValue(b.meter ? b.meter->numerator : 0);
    meterDen_->setCurrentText(QString::number(b.meter ? b.meter->denominator : 4));
    seconds_->setValue(b.durationSeconds ? *b.durationSeconds : 0.0);
    setLayers(b.layers.value_or(0));
    choose(tuning_, loaded_.tuning, notInList);
    instruments_->setPlainText(joined(b.instruments));
    constraints_->setPlainText(joined(b.constraints));
    loading_ = false;
}

void BriefPanel::setLayers(int layers) { layers_->setValue(layers); }

void BriefPanel::reload() {
    status_->clear();
    refused_ = false;
    if (!doc_ || !doc_->workspaceService()) {
        updateIssues();
        return;
    }
    noteStored();
    if (!seen_) {
        updateIssues();
        return;
    }
    unstored_ = false;
    auto b = composer::parseBrief(seen_->toStdString());
    if (!b.ok()) {
        status_->setText(tr("The stored brief could not be read (%1); it was left unchanged.").arg(qs(b.error().code)));
        return;
    }
    showBrief(b.value());  // showing a brief stores nothing
    updateIssues();
}

void BriefPanel::noteStored() {
    folder_ = doc_->workspaceFolder();
    branch_ = doc_->activeBranchId();
    seen_ = doc_->draft(QString::fromLatin1(composer::kBriefDraftKey));
}

// The tab shows the brief of the branch and song that the window shows, so that a change here never goes over another brief.
void BriefPanel::followDraft() {
    if (loading_ || !doc_->workspaceService()) return;
    const bool sameSong = folder_ == doc_->workspaceFolder();
    const bool otherBranch = sameSong && branch_ != doc_->activeBranchId();
    const auto stored = doc_->draft(QString::fromLatin1(composer::kBriefDraftKey));
    if (sameSong && !otherBranch && stored == seen_) return;
    // MG-4942: typed before this song was open. The window makes it the song's when the song has none; otherwise it gives way
    // to the song's own and the window keeps it, also when that one comes a moment later (the New song window).
    if (!sameSong) typedBefore_ = unstored_ && !composer::briefIsEmpty(brief());
    if (typedBefore_ && stored) {
        const QString typed = qs(composer::canonicalBriefText(brief()));
        if (typed != *stored) emit typedGaveWay(typed);
        typedBefore_ = false;
    }
    // Typed in a read-only song: kept only here. MG-4498: a text that isn't kept because of a key doesn't go along to the other
    // branch, where it would replace that branch's brief as soon as the key is gone.
    if (otherBranch && unstored_ && !composer::briefHoldsKey(brief())) return noteStored();
    // No brief of the other branch or song stays behind an unreadable one, or where there is none.
    if (otherBranch || stored || !unstored_) showBrief(composer::SongBrief{});
    reload();
}

Status BriefPanel::storeTyped() {
    if (!unstored_ || !doc_ || !doc_->workspaceService() || doc_->workspaceReadOnly()) return okStatus();
    const composer::SongBrief b = brief();
    if (const std::string key = composer::briefKeyIssue(b); !key.empty()) return Status::fail("composer.brief.key", key);  // MG-4498
    if (!unreadableKept()) return Status::fail("composer.brief.unreadable", status_->text().toStdString());  // MG-4942
    auto st = doc_->setDraftDirty(QString::fromLatin1(composer::kBriefDraftKey), qs(composer::canonicalBriefText(b)));
    unstored_ = !st.ok();
    noteStored();
    return st;
}

std::optional<QString> BriefPanel::textOnlyHere() const {
    if (!doc_ || !unstored_) return std::nullopt;
    const composer::SongBrief b = brief();
    return composer::briefIsEmpty(b) ? std::nullopt : std::optional<QString>(qs(composer::canonicalBriefText(b)));
}

// `seen_` never holds a key: latestDrafts takes it out (MG-5023).
bool BriefPanel::unreadableKept() {
    if (!seen_ || !keepUnreadable_ || composer::parseBrief(seen_->toStdString()).ok()) return true;
    const QString said = keepUnreadable_(*seen_);
    status_->setText(!said.isEmpty() ? said : tr("The brief cannot be kept: the stored brief could not be read, and no file could be written for it."));
    return !said.isEmpty();
}

void BriefPanel::fieldChanged(const QWidget* field) {
    if (loading_) return;
    changed_.insert(field);
    edited();
}

void BriefPanel::edited() {
    if (loading_) return;
    updateIssues();
    emit briefEdited();
    unstored_ = true;
    if (doc_ && doc_->workspaceService()) typedBefore_ = false;  // typed on in the song: the draft takes it below
    if (!doc_ || !doc_->workspaceService()) return;
    // Typing only marks the draft dirty: the periodic checkpoint keeps it. Nothing is sent or started here.
    const composer::SongBrief b = brief();
    if (composer::briefHoldsKey(b)) return;  // MG-4498: a pasted key never reaches the disk; the last draft without one stays
    const QString text = qs(composer::canonicalBriefText(b));
    if (doc_->draft(QString::fromLatin1(composer::kBriefDraftKey)) == text) {
        unstored_ = false;
        if (std::exchange(refused_, false)) status_->clear();
    } else if (!unreadableKept()) {
        return;
    } else if (auto st = doc_->setDraftDirty(QString::fromLatin1(composer::kBriefDraftKey), text); !st.ok()) {
        refused_ = true;
        status_->setText(tr("The brief cannot be kept: %1").arg(qs(st.error().message)));
    } else {
        unstored_ = doc_->workspaceReadOnly();
        if (std::exchange(refused_, false)) status_->clear();
    }
    noteStored();
}

void BriefPanel::updateIssues() {
    const composer::SongBrief b = brief();
    const auto is = composer::briefIssues(b);
    QStringList l;
    for (const auto& i : is) l << qs(i.message);
    const std::string key = composer::briefKeyIssue(b);  // MG-4498: while a text holds one, no line that quotes the brief is shown
    // The text stays as typed, but a request to imitate an artist or a work is flagged now and refused at Plan song.
    if (const auto ref = composer::briefArtistReference(b); ref && key.empty())
        l << tr("The brief asks to imitate an artist or a work ('%1'); describe genre, mood and form instead.").arg(qs(ref->substr(0, 80)));
    issueCount_ = static_cast<int>(l.size());
    if (!key.empty()) l << tr("The brief cannot be kept: %1").arg(qs(key));
    if (!key.empty() || b.prompt.size() > composer::kMaxPromptBytes) {  // MG-4932: it has to be shortened first; no notes about how it is read
        issues_->setText(l.join(QLatin1Char('\n')));
        return;
    }
    // MG-4134, MG-4136: what the text says that the plan does not take (a refused part, a corrected or refused tempo, a length
    // the plan does not follow) is shown here too, as notes: never counted as issues, never blocking Plan song.
    for (const auto& n : composer::requestNotes(b)) l << tr("Note: %1").arg(qs(n));
    for (const auto& n : composer::meterNotes(b)) l << tr("Note: %1").arg(qs(n));  // MG-3952
    const auto bare = [](const std::string& n) { return n.rfind("note: ", 0) == 0 ? n.substr(6) : n; };
    if (const std::string n = composer::lengthNote(b); !n.empty()) l << tr("Note: %1").arg(qs(bare(n)));
    if (const std::string n = composer::readingNote(b); !n.empty()) l << tr("Note: %1").arg(qs(bare(n)));  // a stored brief
    issues_->setText(l.join(QLatin1Char('\n')));
}

bool BriefPanel::planSong() {
    if (busy_) return false;
    if (!doc_ || !doc_->workspaceService()) {
        status_->setText(tr("Open or create a song workspace first: the brief is saved there before anything starts. Nothing was started."));
        return false;
    }
    if (!unreadableKept()) return false;
    const std::string branch = doc_->bridge() ? doc_->bridge()->branch() : std::string("main");
    auto saver = [this](const std::string& key, const std::string& text) -> Result<ws::CheckpointRecord> {
        auto st = doc_->saveDraft(qs(key), qs(text), true);
        if (!st.ok()) return st.error();
        const auto* v = doc_->checkpointView();
        if (!v || !v->last) return Result<ws::CheckpointRecord>::fail("composer.brief.save", "no checkpoint was recorded");
        return *v->last;
    };
    auto reader = [this, branch](const std::string& key) -> Result<std::optional<std::string>> {
        auto d = ws::latestDrafts(*doc_->workspaceService(), branch);
        if (!d.ok()) return d.error();
        return d.value().get(key);
    };
    auto ticket = composer::saveForDispatch(brief(), branch, saver, reader);
    if (!ticket.ok()) {
        QString msg = qs(ticket.error().message);
        if (!msg.contains(QStringLiteral("nothing was started"), Qt::CaseInsensitive) &&
            !msg.contains(QStringLiteral("Nothing was"), Qt::CaseInsensitive))
            msg += tr(" The brief was not sent; nothing was started.");
        status_->setText(msg);
        return false;
    }
    // MG-450: the request is recorded in the song's prompt history before it is handed on; no record, no request.
    if (auto rec = composer::recordPrompt(*doc_->workspaceService(), branch, brief(), "plan"); !rec.ok()) {
        status_->setText(tr("The brief is saved, but the request could not be recorded (%1); nothing was started.").arg(qs(rec.error().message)));
        return false;
    }
    status_->setText(tr("Brief saved; planning requested."));
    emit planRequested(ticket.value());
    return true;
}

void BriefPanel::setDispatchBusy(bool busy) {
    busy_ = busy;
    plan_->setEnabled(!busy);
}

void BriefPanel::setPlanActionVisible(bool visible) { plan_->setVisible(visible); }

QString BriefPanel::statusText() const { return status_->text(); }

}  // namespace mg::gui
