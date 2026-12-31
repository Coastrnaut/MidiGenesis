// MG-448 quick-start wizard: the workspace is created only on Create song, its brief and provider choice are stored in
// one checkpoint before planning is requested, and cancelling keeps the typed draft in the per-user settings.
#include "quick_start_wizard.h"

#include <algorithm>

#include <QCheckBox>
#include <QDebug>
#include <QCloseEvent>
#include <QDir>
#include <QFileDialog>
#include <QFileInfo>
#include <QFormLayout>
#include <QHBoxLayout>
#include <QLabel>
#include <QLineEdit>
#include <QListWidget>
#include <QPlainTextEdit>
#include <QPushButton>
#include <QStackedWidget>
#include <QVBoxLayout>

#include "accessible_naming.h"
#include "brief_panel.h"
#include "midigenesis/shell/recovery.h"
#include "midigenesis/composer/prompt_history.h"
#include "midigenesis/qt/usersettings.h"
#include "midigenesis/workspace/checkpoint_scheduler.h"
#include "midigenesis/workspace/plan_bridge.h"
#include "midigenesis/workspace_qt/project_lock.h"
#include "new_song_folder.h"
#include "midigenesis/qt/studio_profile.h"

namespace mg::gui {

namespace {
QString qs(const std::string& s) { return QString::fromStdString(s); }
constexpr const char* kFilledFolderKey = "quickstart/filledFolder";
QString nativeDir(const QString& d) { return QDir::toNativeSeparators(QDir::cleanPath(d)); }
}  // namespace

QuickStartWizard::QuickStartWizard(StudioDocument* doc, QSettings& settings, mg::ai::ProviderProfileRegistry registry, QWidget* parent)
    : QDialog(parent), doc_(doc), settings_(settings), registry_(std::move(registry)) {
    setObjectName(QStringLiteral("quickStartWizard"));
    setWindowTitle(tr("New song"));
    setAccessibleName(tr("New song"));
    auto* root = new QVBoxLayout(this);
    pages_ = new QStackedWidget(this);
    root->addWidget(pages_);

    // 1. title and brief
    auto* p1 = new QWidget(pages_);
    auto* l1 = new QFormLayout(p1);
    title_ = new QLineEdit(p1);
    title_->setObjectName(QStringLiteral("quickStartTitle"));
    title_->setAccessibleName(tr("Song title"));
    title_->setMaxLength(static_cast<int>(composer::kMaxTitleBytes));
    l1->addRow(tr("&Title"), title_);
    brief_ = new BriefPanel(nullptr, p1);
    brief_->setPlanActionVisible(false);
    l1->addRow(brief_);
    pages_->addWidget(p1);

    // 2. provider
    auto* p2 = new QWidget(pages_);
    auto* l2 = new QVBoxLayout(p2);
    providers_ = new QListWidget(p2);
    providers_->setObjectName(QStringLiteral("quickStartProviders"));
    providers_->setAccessibleName(tr("Who composes: offline algorithms or a configured provider"));
    for (const auto& o : composer::providerOptions(registry_)) {
        QString text = qs(o.label);
        if (!o.model.empty()) text += QStringLiteral(" - ") + qs(o.model);
        text += o.remote ? tr(" (remote; asks for consent before any request)") : (o.isDefault ? tr(" (default, no network)") : tr(" (local)"));
        auto* item = new QListWidgetItem(text, providers_);
        item->setData(Qt::UserRole, qs(o.id));
    }
    providers_->setCurrentRow(0);
    providerNote_ = new QLabel(tr("Choosing a provider sends nothing now. Requests are made only later, with your consent and budget."), p2);
    providerNote_->setObjectName(QStringLiteral("quickStartProviderNote"));
    providerNote_->setWordWrap(true);
    l2->addWidget(providers_);
    l2->addWidget(providerNote_);
    pages_->addWidget(p2);

    // 3. location
    auto* p3 = new QWidget(pages_);
    auto* l3 = new QFormLayout(p3);
    auto* row = new QHBoxLayout;
    parent_ = new QLineEdit(p3);
    parent_->setObjectName(QStringLiteral("quickStartParent"));
    parent_->setAccessibleName(tr("Folder where the song is created"));
    browse_ = new QPushButton(tr("&Browse..."), p3);
    browse_->setObjectName(QStringLiteral("quickStartBrowse"));
    browse_->setAccessibleName(tr("Browse for a folder"));
    row->addWidget(parent_);
    row->addWidget(browse_);
    l3->addRow(tr("&Location"), row);
    folder_ = new QLabel(p3);
    folder_->setObjectName(QStringLiteral("quickStartFolder"));
    l3->addRow(tr("Song folder"), folder_);
    locationNotes_ = new QLabel(p3);
    locationNotes_->setObjectName(QStringLiteral("quickStartLocationNotes"));
    locationNotes_->setWordWrap(true);
    l3->addRow(locationNotes_);
    suggest_ = new QPushButton(p3);
    suggest_->setObjectName(QStringLiteral("quickStartSuggest"));
    l3->addRow(suggest_);
    pages_->addWidget(p3);

    // 4. review
    auto* p4 = new QWidget(pages_);
    auto* l4 = new QVBoxLayout(p4);
    review_ = new QPlainTextEdit(p4);
    review_->setObjectName(QStringLiteral("quickStartReview"));
    review_->setAccessibleName(tr("Summary of the new song"));
    review_->setReadOnly(true);
    review_->setTabChangesFocus(true);
    planNow_ = new QCheckBox(tr("Start &planning now"), p4);
    planNow_->setObjectName(QStringLiteral("quickStartPlanNow"));
    planNow_->setChecked(true);
    l4->addWidget(review_);
    l4->addWidget(planNow_);
    pages_->addWidget(p4);

    keyNote_ = new QLabel(this);  // MG-4498
    keyNote_->setObjectName(QStringLiteral("quickStartKeyNote"));
    keyNote_->setWordWrap(true);
    root->addWidget(keyNote_);
    status_ = new QLabel(this);
    status_->setObjectName(QStringLiteral("quickStartStatus"));
    status_->setWordWrap(true);
    root->addWidget(status_);
    auto* buttons = new QHBoxLayout;
    back_ = new QPushButton(tr("&Back"), this);
    back_->setObjectName(QStringLiteral("quickStartBack"));
    next_ = new QPushButton(tr("&Next"), this);
    next_->setObjectName(QStringLiteral("quickStartNext"));
    create_ = new QPushButton(tr("&Create song"), this);
    create_->setObjectName(QStringLiteral("quickStartCreate"));
    cancel_ = new QPushButton(tr("Cancel"), this);
    cancel_->setObjectName(QStringLiteral("quickStartCancel"));
    buttons->addStretch();
    for (auto* b : {back_, next_, create_, cancel_}) buttons->addWidget(b);
    root->addLayout(buttons);
    exposeLabelTextTree(this);

    connect(back_, &QPushButton::clicked, this, [this] { back(); });
    connect(next_, &QPushButton::clicked, this, [this] { next(); });
    connect(create_, &QPushButton::clicked, this, [this] { createSong(); });
    connect(cancel_, &QPushButton::clicked, this, [this] { cancelWizard(); });
    connect(browse_, &QPushButton::clicked, this, [this] {
        const QString d = QFileDialog::getExistingDirectory(this, tr("Folder for the new song"), parent_->text());
        if (!d.isEmpty()) parent_->setText(nativeDir(d));
    });
    connect(suggest_, &QPushButton::clicked, this, [this] { parent_->setText(suggestedSongFolder(parent_->text().trimmed())); });
    connect(parent_, &QLineEdit::textChanged, this, [this] {
        refreshLocation();
        refreshKeyNote();
    });
    connect(title_, &QLineEdit::textChanged, this, [this] {
        refreshLocation();
        refreshKeyNote();
    });
    connect(brief_, &BriefPanel::briefEdited, this, [this] { refreshKeyNote(); });
    refreshKeyNote();

    loadKeptDraft();
    filled_ = newSongFolder(settings_).path;
    if (parent_->text().isEmpty()) parent_->setText(filled_);
    if (keptUnread_) openedText_ = composer::quickStartToText(draft());
    showStep();
}

QString QuickStartWizard::settingsKey() { return QStringLiteral("quickstart/draft"); }

composer::QuickStartDraft QuickStartWizard::draft() const {
    composer::QuickStartDraft d;
    d.title = title_->text().trimmed().toStdString();
    d.brief = brief_->brief();
    const QString id = providers_->currentItem() ? providers_->currentItem()->data(Qt::UserRole).toString() : QString();
    if (const auto* p = registry_.find(id.toStdString())) d.provider = mg::ai::referenceTo(*p);
    else if (id.toStdString() == mg::ai::offlineProviderProfile().id || id.isEmpty()) d.provider = mg::ai::referenceTo(mg::ai::offlineProviderProfile());
    d.parent = parent_->text().trimmed().toStdString();
    d.planNow = planNow_->isChecked();
    return d;
}

composer::LocationFacts QuickStartWizard::facts(const QString& dir) const {
    composer::LocationFacts f;
    QFileInfo fi(dir);
    f.targetExists = fi.exists();
    if (f.targetExists) {
        f.targetNonEmpty = !fi.isDir() || !QDir(dir).entryList(QDir::AllEntries | QDir::NoDotAndDotDot | QDir::Hidden | QDir::System).isEmpty();
        f.targetIsWorkspace = QFileInfo::exists(QDir(dir).filePath(QString::fromLatin1(ws::kDatabaseFileName)));
    }
    return f;
}

void QuickStartWizard::refreshLocation() {
    const auto d = draft();
    const std::string folder = composer::proposeFolderName(d.title);
    const auto c = composer::checkLocation(d.parent, folder, facts(qs(composer::checkLocation(d.parent, folder, {}).path)));
    folder_->setText(qs(c.path));
    QStringList notes;
    for (const auto& p : c.problems) notes << qs(p.message);
    for (const auto& w : c.warnings) notes << tr("Warning: %1").arg(qs(w.message));
    locationNotes_->setText(notes.join(QLatin1Char('\n')));
    const QString place = suggestedSongFolder(qs(d.parent));
    suggest_->setText(tr("Use %1").arg(place));
    suggest_->setVisible(!place.isEmpty());
}

void QuickStartWizard::refreshReview() {
    const auto d = draft();
    QStringList l;
    l << tr("Title: %1").arg(d.title.empty() ? QString::fromLatin1(composer::kUntitledFolder) : qs(d.title));
    l << tr("Description: %1").arg(qs(d.brief.prompt).left(200));
    l << tr("Composer: %1").arg(providers_->currentItem() ? providers_->currentItem()->text() : QString());
    l << tr("Song folder: %1").arg(folder_->text());
    review_->setPlainText(l.join(QLatin1Char('\n')));
}

void QuickStartWizard::showStep() {
    const int i = static_cast<int>(flow_.step());
    pages_->setCurrentIndex(i);
    back_->setEnabled(i > 0);
    next_->setVisible(flow_.step() != composer::QuickStartStep::Review);
    create_->setVisible(flow_.step() == composer::QuickStartStep::Review);
    if (flow_.step() == composer::QuickStartStep::Location) refreshLocation();
    if (flow_.step() == composer::QuickStartStep::Review) refreshReview();
}

bool QuickStartWizard::next() {
    const auto d = draft();
    const std::string folder = composer::proposeFolderName(d.title);
    const auto path = composer::checkLocation(d.parent, folder, {}).path;
    auto st = flow_.next(d, registry_, facts(qs(path)));
    keepDraft();
    if (!st.ok()) {
        const std::string& code = st.error().code;
        const auto& known = mg::shell::knownRecoveryCodes();
        const auto cut = code.find_last_of('.');
        const std::string tail = cut == std::string::npos ? code : code.substr(cut + 1);
        const bool internal = (code.rfind("composer.brief.", 0) == 0 || code.rfind("composer.quickstart.", 0) == 0) &&
                              (tail == "json" || tail == "schema" || tail == "stored" || tail == "save" || tail == "state" || tail == "unknown" ||
                               tail == "verify");
        if (internal || std::find(known.begin(), known.end(), code) != known.end()) {
            // MG-1077: brief and title refusals read from the recovery catalogue; the typed draft stays, the field to
            // fix gets focus, and the code with the full message goes to the tooltip, description and log.
            const auto m = mg::shell::recoveryMessage(code);
            showRefusal(qs(mg::shell::recoveryText(m)), st.error());
            QWidget* field = code == "composer.quickstart.title" || code == "composer.quickstart.limit" ? static_cast<QWidget*>(title_) : nullptr;
            if (!field && brief_) field = brief_->findChild<QPlainTextEdit*>();
            if (field && field->isVisible()) field->setFocus(Qt::OtherFocusReason);
        } else {
            status_->setText(qs(st.error().message));  // field issues, location and provider notes keep their own words
            status_->setToolTip(QStringLiteral("%1 (%2)").arg(qs(st.error().message), qs(code)));
        }
        return false;
    }
    status_->clear();
    status_->setToolTip(QString());
    showStep();
    return true;
}

void QuickStartWizard::showRefusal(const QString& text, const Error& e) {
    const QString detail = QStringLiteral("%1 (%2: %3)").arg(text, qs(e.code), qs(e.message));
    status_->setText(text);
    status_->setToolTip(detail);
    status_->setAccessibleDescription(detail);
    qInfo().noquote() << "Quick start refusal:" << detail;
}

void QuickStartWizard::back() {
    flow_.back();
    keepDraft();
    status_->clear();
    showStep();
}

void QuickStartWizard::keepDraft() {
    if (done_) return;
    const auto d = draft();
    if (composer::quickStartHoldsKey(d)) return;  // MG-4498: a pasted key never reaches the settings; the last draft without one stays
    const std::string text = composer::quickStartToText(d);
    if (keptUnread_ && text == openedText_) return;  // MG-4932: nothing typed, so the draft that could not be read stays
    keptUnread_ = false;
    settings_.setValue(settingsKey(), qs(text));
    settings_.setValue(QLatin1String(kFilledFolderKey), filled_);
    settings_.sync();
}

void QuickStartWizard::refreshKeyNote() {
    const QString issue = qs(composer::quickStartKeyIssue(draft()));
    keyNote_->setText(issue.isEmpty() ? QString() : tr("The brief cannot be kept: %1").arg(issue));
    keyNote_->setVisible(!issue.isEmpty());
}

void QuickStartWizard::loadKeptDraft() {
    if (!settings_.contains(settingsKey())) return;
    const std::string text = settings_.value(settingsKey()).toString().toStdString();
    std::vector<Error> overLimit;
    auto d = composer::parseKeptQuickStart(text, overLimit);  // MG-4932: a text over its limit is read whole
    // MG-4498: a key that an earlier version kept here is taken out, also of a draft that can't be read; the rest stays kept.
    const std::string clean = d.ok() ? composer::quickStartToText(composer::withoutKeys(d.value())) : composer::unreadableDraftWithoutKeys(text);
    const bool heldKey = d.ok() ? composer::quickStartHoldsKey(d.value()) : composer::unreadableDraftHoldsKey(text);
    QString stays;
    if (heldKey) {
        settings_.setValue(settingsKey(), qs(clean));
        settings_.sync();
        // Read again: a store can keep the old value without an error, and a temporary file stands in for a damaged one that
        // can't be written. The person reads where the key still is.
        const QString behind = mg::qt::damagedFileBehind(settings_);
        if (settings_.status() != QSettings::NoError || settings_.value(settingsKey()).toString() != qs(clean) || !behind.isEmpty())
            stays = tr("The key could not be removed: %1").arg(QDir::toNativeSeparators(behind.isEmpty() ? settings_.fileName() : behind));
        overLimit.clear();
        d = composer::parseKeptQuickStart(clean, overLimit);  // the limit is judged without the key
    }
    const auto say = [&](const QString& more) { status_->setText(stays.isEmpty() || more.isEmpty() ? stays + more : stays + QLatin1Char('\n') + more); };
    if (!d.ok()) {
        keptUnread_ = true;  // MG-4932
        say(tr("The kept new-song draft could not be read (%1); starting empty.").arg(qs(d.error().code)));
        return;
    }
    const auto& k = d.value();
    title_->setText(qs(k.title));
    brief_->setBrief(k.brief);
    // MG-5250: a folder that was only filled in follows the setting; a draft from before names the default.
    const QString filled = settings_.value(QLatin1String(kFilledFolderKey), defaultNewSongFolder()).toString();
    if (nativeDir(qs(k.parent)).compare(nativeDir(filled), Qt::CaseInsensitive) != 0) parent_->setText(qs(k.parent));
    planNow_->setChecked(k.planNow);
    for (int i = 0; i < providers_->count(); ++i)
        if (providers_->item(i)->data(Qt::UserRole).toString() == qs(k.provider.id)) providers_->setCurrentRow(i);
    QString more;
    if (!overLimit.empty()) {  // MG-4932: a text over its limit is back whole; the catalogue's words ask to shorten it
        showRefusal(qs(mg::shell::recoveryText(mg::shell::recoveryMessage(overLimit.front().code))), overLimit.front());  // also sets the tooltip
        more = status_->text();
    }
    if (!registry_.find(k.provider.id) && k.provider.id != mg::ai::offlineProviderProfile().id)
        more += (more.isEmpty() ? QString() : QStringLiteral(" ")) + qs(mg::ai::describeMissingProfile(k.provider));
    say(more);  // a key that could not be removed stands first, on a line of its own
}

bool QuickStartWizard::createSong() {
    if (!flow_.canCreate()) {
        status_->setText(tr("Complete the steps first; nothing was created."));
        return false;
    }
    const auto d = draft();
    if (const auto key = composer::quickStartKeyIssue(d); !key.empty()) {  // MG-4498: also the folder's name comes from the title
        status_->setText(qs(key) + tr(" Nothing was created."));
        return false;
    }
    const std::string folder = composer::proposeFolderName(d.title);
    const auto pre = composer::checkLocation(d.parent, folder, {});
    const auto check = composer::checkLocation(d.parent, folder, facts(qs(pre.path)));
    if (!check.ok()) {
        status_->setText(qs(check.problems.front().message) + tr(" Nothing was created."));
        keepDraft();
        return false;
    }
    if (!doc_ || doc_->workspaceService()) {
        status_->setText(tr("A song is already open in this window; nothing was created."));
        return false;
    }
    const QString dir = qs(check.path);
    // MG-4349: attachWorkspace asks about an unsaved song first and makes the folder only then, so Cancel leaves no folder.
    if (auto st = doc_->attachWorkspace(dir, d.title.empty() ? QString::fromLatin1(composer::kUntitledFolder) : qs(d.title)); !st.ok()) {
        const std::string& code = st.error().code;
        const QString why = qs(st.error().message);
        if (code == "ws.lock.dir")
            status_->setText(tr("The song folder cannot be created there (permissions or disk). Nothing was created; your draft is kept."));
        else if (code == "doc.open.cancelled" || code == "doc.open.not_saved")
            status_->setText(tr("%1 No song folder was made; your draft is kept.").arg(why));
        else
            status_->setText(tr("The song workspace could not be created (%1). Your draft is kept; nothing was started.").arg(why));
        keepDraft();
        return false;
    }
    // One checkpoint holds the brief and the provider choice; nothing is generated before it is stored.
    auto saver = [this](const std::vector<std::pair<std::string, std::string>>& kv) -> Result<ws::CheckpointRecord> {
        for (std::size_t i = 0; i + 1 < kv.size(); ++i)
            if (auto st = doc_->setDraftDirty(qs(kv[i].first), qs(kv[i].second)); !st.ok()) return st.error();
        if (auto st = doc_->saveDraft(qs(kv.back().first), qs(kv.back().second), true); !st.ok()) return st.error();
        const auto* v = doc_->checkpointView();
        if (!v || !v->last) return Result<ws::CheckpointRecord>::fail("composer.quickstart.save", "no checkpoint was recorded");
        return *v->last;
    };
    if (auto r = composer::storeNewSongDrafts(d, saver); !r.ok()) {
        status_->setText(qs(r.error().message) + tr(" The song folder was created and is kept."));
        keepDraft();
        createdDir_ = dir;
        return false;
    }
    flow_.created();
    done_ = true;
    settings_.remove(settingsKey());
    settings_.remove(QLatin1String(kFilledFolderKey));
    settings_.sync();
    createdDir_ = dir;
    status_->setText(tr("Song created and saved in %1.").arg(dir));
    emit songCreated(dir);
    if (d.planNow && (!planGate_ || planGate_())) {
        const std::string branch = doc_->bridge()->branch();
        auto save = [this](const std::string& key, const std::string& text) -> Result<ws::CheckpointRecord> {
            if (auto st = doc_->saveDraft(qs(key), qs(text), true); !st.ok()) return st.error();
            const auto* v = doc_->checkpointView();
            if (!v || !v->last) return Result<ws::CheckpointRecord>::fail("composer.brief.save", "no checkpoint was recorded");
            return *v->last;
        };
        auto reread = [this, branch](const std::string& key) -> Result<std::optional<std::string>> {
            auto b = ws::latestDrafts(*doc_->workspaceService(), branch);
            if (!b.ok()) return b.error();
            return b.value().get(key);
        };
        auto ticket = composer::saveForDispatch(d.brief, branch, save, reread);
        if (!ticket.ok()) {
            status_->setText(tr("Song created and saved. Planning was not started: %1").arg(qs(ticket.error().message)));
            return true;
        }
        // MG-450: recorded in the new song's prompt history before the request is handed on.
        if (auto rec = composer::recordPrompt(*doc_->workspaceService(), branch, d.brief, "quick_start"); !rec.ok()) {
            status_->setText(tr("Song created and saved. Planning was not started: %1").arg(qs(rec.error().message)));
            return true;
        }
        emit planRequested(ticket.value());
    }
    return true;
}

void QuickStartWizard::cancelWizard() {
    keepDraft();
    flow_.cancel();
    QDialog::reject();
}

void QuickStartWizard::reject() { cancelWizard(); }

void QuickStartWizard::closeEvent(QCloseEvent* e) {
    keepDraft();
    QDialog::closeEvent(e);
}

QString QuickStartWizard::statusText() const { return status_->text(); }

}  // namespace mg::gui
