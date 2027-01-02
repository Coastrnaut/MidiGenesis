// Composer workbench panel (MG-293). See composer_workbench.h.
#include "composer_workbench.h"

#include <algorithm>

#include <QComboBox>
#include <QFormLayout>
#include <QHBoxLayout>
#include <QHeaderView>
#include <QLabel>
#include <QLineEdit>
#include <QListWidget>
#include <QPlainTextEdit>
#include <QPushButton>
#include <QSpinBox>
#include <QSplitter>
#include <QTabWidget>
#include <QTableWidget>
#include <QTimer>
#include <QTreeWidget>
#include <QVBoxLayout>
#include <climits>

#include "editors.h"
#include "midigenesis/export/fluidsynth.h"
#include "midigenesis/generators/engine_swap.h"
#include "midigenesis/mcp/tool_registry.h"
#include "midigenesis/mgl/compiler.h"
#include "midigenesis/mgl/editor.h"
#include "midigenesis/mgl/harmony.h"
#include "midigenesis/mgl/renamed_parts.h"
#include "midigenesis/midi/lyric_marks.h"
#include "midigenesis/qt/transport.h"
#include "midigenesis/orchestration/candidate_rejection.h"
#include "midigenesis/orchestration/lock_check.h"
#include "midigenesis/workspace/ids.h"
#include "midigenesis/workspace/service.h"
#include "midigenesis/workspace/utc_time.h"
#include "midigenesis/workspace/workbench_bridge.h"

namespace mg::gui {

namespace wb = mg::orch::wb;

namespace {
QString qs(const std::string& s) { return QString::fromStdString(s); }

template <class W>
W* named(W* w, const char* objectName, const QString& accessible) {
    w->setObjectName(QString::fromLatin1(objectName));
    w->setAccessibleName(accessible);
    return w;
}

QString describeOp(const mgl::TxOp& op) {
    QString s = qs(mgl::txOpName(op.kind));
    switch (op.kind) {
        case mgl::TxOpKind::ReviseChord: {
            QStringList ch;
            for (const auto& c : op.chords) ch << qs(c);
            s += QString(" harmony=%1 bar=%2 chords=%3").arg(qs(op.harmony)).arg(op.bar).arg(ch.join(' '));
            break;
        }
        case mgl::TxOpKind::AdjustTrack:
            s += " track=" + qs(op.track);
            if (op.velocityOffset) s += QString(" velocity%1%2").arg(*op.velocityOffset >= 0 ? "+" : "").arg(*op.velocityOffset);
            if (op.transpose) s += QString(" transpose=%1").arg(*op.transpose);
            if (op.program) s += QString(" program=%1").arg(*op.program);
            if (op.mute) s += QString(" mute=%1").arg(*op.mute ? "on" : "off");
            break;
        case mgl::TxOpKind::RegeneratePhrase:
            s += " track=" + qs(op.track);
            if (op.section) s += " section=" + qs(*op.section);
            if (op.seed) s += QString(" seed=%1").arg(static_cast<qulonglong>(*op.seed));
            break;
        case mgl::TxOpKind::ReplaceMotif:
            s += " theme=" + qs(op.theme);
            break;
    }
    return s;
}

QString criticText(const wb::CriticSummary& c) {
    if (!c.error.empty()) return "critic: " + qs(c.error);
    QString s = QString("critic: %1 finding(s)").arg(static_cast<qulonglong>(c.findings));
    for (const auto& t : c.top) s += "\n    - " + qs(t);
    return s;
}
}  // namespace

ComposerWorkbench::ComposerWorkbench(StudioDocument* doc, qt::TransportService* transport, QWidget* parent)
    : QWidget(parent), doc_(doc), transport_(transport ? transport : new qt::TransportService(false, this)) {
    setObjectName("composerWorkbench");
    setAccessibleName(tr("Composer workbench"));
    auto* root = new QVBoxLayout(this);
    tabs_ = named(new QTabWidget(this), "wbTabs", tr("Composer workbench sections"));
    root->addWidget(tabs_);
    status_ = new QLabel(this);
    status_->setObjectName("wbStatus");
    status_->setAccessibleName(tr("Workbench status"));
    status_->setWordWrap(true);
    status_->setTextFormat(Qt::PlainText);  // MG-4123: it can quote the person's own words
    root->addWidget(status_);

    // ---- Plan tab
    auto* plan = new QWidget(tabs_);
    auto* pl = new QVBoxLayout(plan);
    auto* split = new QSplitter(Qt::Horizontal, plan);
    planView_ = named(new QPlainTextEdit(split), "wbPlanView", tr("Stored MGL plan"));
    planView_->setReadOnly(true);
    outline_ = named(new QTreeWidget(split), "wbPlanOutline", tr("Plan outline with locks"));
    outline_->setHeaderLabel(tr("Outline"));
    pl->addWidget(split, 3);
    planInput_ = named(new QPlainTextEdit(plan), "wbPlanInput", tr("MGL plan text to load"));
    planInput_->setPlaceholderText(tr("Paste MGL plan text here and press Load plan"));
    pl->addWidget(planInput_, 2);
    renamedParts_ = named(new QLabel(plan), "wbRenamedParts", QString());  // MG-5374: read out as its own text
    renamedParts_->setTextFormat(Qt::PlainText);
    renamedParts_->setWordWrap(true);
    renamedParts_->hide();
    pl->addWidget(renamedParts_);
    renamedTimer_ = new QTimer(this);
    renamedTimer_->setSingleShot(true);
    renamedTimer_->setInterval(300);
    auto* loadRow = new QHBoxLayout;
    seed_ = named(new QSpinBox(plan), "wbSeed", tr("Compile seed"));
    seed_->setRange(1, INT_MAX);
    seed_->setValue(1);
    loadBtn_ = named(new QPushButton(tr("Load plan"), plan), "wbLoadPlan", tr("Load plan"));
    loadRow->addWidget(new QLabel(tr("Seed"), plan));
    loadRow->addWidget(seed_);
    loadRow->addWidget(loadBtn_);
    loadRow->addStretch();
    pl->addLayout(loadRow);
    diagnostics_ = named(new QPlainTextEdit(plan), "wbDiagnostics", tr("Plan diagnostics"));
    diagnostics_->setReadOnly(true);
    diagnostics_->setMaximumHeight(90);
    pl->addWidget(diagnostics_);
    tabs_->addTab(plan, tr("Plan"));

    // ---- Proposals tab
    auto* props = new QWidget(tabs_);
    auto* prl = new QVBoxLayout(props);
    auto* btnRow = new QHBoxLayout;
    generateBtn_ = named(new QPushButton(tr("Generate proposals"), props), "wbGenerate", tr("Generate offline proposals"));
    compareBtn_ = named(new QPushButton(tr("Compare"), props), "wbCompare", tr("Compare selected proposal with the piece"));
    approveBtn_ = named(new QPushButton(tr("Approve"), props), "wbApprove", tr("Approve the compared proposal"));
    rejectBtn_ = named(new QPushButton(tr("Reject"), props), "wbReject", tr("Reject the selected proposal"));
    auditionCandBtn_ = named(new QPushButton(tr("Audition candidate"), props), "wbAuditionCandidate", tr("Audition the compared candidate"));
    auditionCurBtn_ = named(new QPushButton(tr("Audition current"), props), "wbAuditionCurrent", tr("Audition the current piece"));
    for (auto* b : {generateBtn_, compareBtn_, approveBtn_, rejectBtn_, auditionCandBtn_, auditionCurBtn_}) btnRow->addWidget(b);
    prl->addLayout(btnRow);
    proposalList_ = named(new QListWidget(props), "wbProposals", tr("Proposals"));
    prl->addWidget(proposalList_, 2);
    opsView_ = named(new QPlainTextEdit(props), "wbOps", tr("Operations of the selected proposal"));
    opsView_->setReadOnly(true);
    opsView_->setMaximumHeight(110);
    prl->addWidget(opsView_);
    auto* form = new QFormLayout;
    reviseOp_ = named(new QSpinBox(props), "wbReviseOp", tr("Operation to revise"));
    reviseOp_->setRange(0, 0);
    reviseBar_ = named(new QSpinBox(props), "wbReviseBar", tr("Revised harmony bar"));
    reviseBar_->setRange(0, 9999);
    reviseBar_->setSpecialValueText(tr("unchanged"));
    reviseChords_ = named(new QLineEdit(props), "wbReviseChords", tr("Revised chords, space separated"));
    reviseChords_->setPlaceholderText(tr("unchanged"));
    reviseVelocity_ = named(new QSpinBox(props), "wbReviseVelocity", tr("Revised velocity offset"));
    reviseVelocity_->setRange(-127, 126);
    reviseVelocity_->setSpecialValueText(tr("unchanged"));
    reviseVelocity_->setValue(-127);
    reviseTranspose_ = named(new QSpinBox(props), "wbReviseTranspose", tr("Revised transpose"));
    reviseTranspose_->setRange(-128, 127);
    reviseTranspose_->setSpecialValueText(tr("unchanged"));
    reviseTranspose_->setValue(-128);
    reviseProgram_ = named(new QSpinBox(props), "wbReviseProgram", tr("Revised program"));
    reviseProgram_->setRange(-1, 127);
    reviseProgram_->setSpecialValueText(tr("unchanged"));
    reviseProgram_->setValue(-1);
    reviseSeed_ = named(new QSpinBox(props), "wbReviseSeed", tr("Revised phrase seed"));
    reviseSeed_->setRange(0, INT_MAX);
    reviseSeed_->setSpecialValueText(tr("unchanged"));
    form->addRow(tr("Operation"), reviseOp_);
    form->addRow(tr("Bar"), reviseBar_);
    form->addRow(tr("Chords"), reviseChords_);
    form->addRow(tr("Velocity offset"), reviseVelocity_);
    form->addRow(tr("Transpose"), reviseTranspose_);
    form->addRow(tr("Program"), reviseProgram_);
    reviseMute_ = named(new QComboBox(props), "wbReviseMute", tr("Revised mute"));
    reviseMute_->addItems({tr("unchanged"), tr("mute"), tr("unmute")});
    form->addRow(tr("Seed"), reviseSeed_);
    form->addRow(tr("Mute"), reviseMute_);
    prl->addLayout(form);
    auto* revRow = new QHBoxLayout;
    reviseBtn_ = named(new QPushButton(tr("Apply revision"), props), "wbRevise", tr("Apply revision to the selected proposal"));
    removeOpBtn_ = named(new QPushButton(tr("Remove operation"), props), "wbRemoveOp", tr("Remove the operation from the selected proposal"));
    revRow->addWidget(reviseBtn_);
    revRow->addWidget(removeOpBtn_);
    revRow->addStretch();
    prl->addLayout(revRow);
    compareView_ = named(new QPlainTextEdit(props), "wbCompareView", tr("Comparison of current and candidate"));
    compareView_->setReadOnly(true);
    prl->addWidget(compareView_, 2);
    tabs_->addTab(props, tr("Proposals"));

    // ---- Tools tab (read only)
    auto* tools = new QWidget(tabs_);
    auto* tl = new QVBoxLayout(tools);
    toolFilter_ = named(new QLineEdit(tools), "wbToolFilter", tr("Filter musical tools"));
    toolFilter_->setPlaceholderText(tr("Filter by name, title or description"));
    tl->addWidget(toolFilter_);
    toolTable_ = named(new QTableWidget(tools), "wbTools", tr("Musical tools (read only)"));
    toolTable_->setColumnCount(5);
    toolTable_->setHorizontalHeaderLabels({tr("Name"), tr("Title"), tr("Side effect"), tr("Capabilities"), tr("Description")});
    toolTable_->setEditTriggers(QAbstractItemView::NoEditTriggers);
    toolTable_->horizontalHeader()->setStretchLastSection(true);
    nameTableCornerButton(toolTable_);  // MG-142 convention
    tl->addWidget(toolTable_);
    tabs_->addTab(tools, tr("Tools"));

    // ---- Roles tab
    roleList_ = named(new QListWidget(tabs_), "wbRoles", tr("Composer role profiles"));
    tabs_->addTab(roleList_, tr("Roles"));

    populateTools();
    populateRoles();

    connect(loadBtn_, &QPushButton::clicked, this, [this] { loadPlanText(planInput_->toPlainText(), static_cast<std::uint64_t>(seed_->value())); });
    connect(generateBtn_, &QPushButton::clicked, this, [this] { generateProposals(); });
    connect(compareBtn_, &QPushButton::clicked, this, [this] { compareSelected(); });
    connect(approveBtn_, &QPushButton::clicked, this, [this] { approveSelected(); });
    connect(rejectBtn_, &QPushButton::clicked, this, [this] { rejectSelected(); });
    connect(auditionCandBtn_, &QPushButton::clicked, this, [this] { auditionCandidate(); });
    connect(auditionCurBtn_, &QPushButton::clicked, this, [this] { auditionCurrent(); });
    connect(reviseBtn_, &QPushButton::clicked, this, [this] { reviseFromForm(); });
    connect(removeOpBtn_, &QPushButton::clicked, this, [this] { removeSelectedOp(); });
    connect(proposalList_, &QListWidget::currentRowChanged, this, [this](int row) { selectProposal(row); });
    connect(toolFilter_, &QLineEdit::textChanged, this, [this](const QString& t) { filterTools(t); });
    connect(planInput_, &QPlainTextEdit::textChanged, renamedTimer_, qOverload<>(&QTimer::start));
    connect(renamedTimer_, &QTimer::timeout, this, [this] { refreshRenamedParts(); });
    connect(doc_, &StudioDocument::changed, this, [this] {
        renamedTimer_->start();
        refreshPlan();
        refreshButtons();
    });
    // MG-512: tell the musician when another source (song, instrument preview) took over the shared transport.
    connect(transport_, &qt::TransportService::preempted, this, [this](int previous) {
        if (previous == int(transport::TransportOwner::CandidateAudition))
            setStatus(tr("Candidate audition stopped: another source took over the transport."));
    });
    refreshPlan();
    refreshButtons();
}

// ---------------- plan ----------------

// MG-5374: said before Load plan, when the plan in the field renames or replaces a part of the song.
void ComposerWorkbench::refreshRenamedParts() {
    const auto plan = mgl::loadPlanSource(planInput_->toPlainText().toStdString());
    const QString notice = plan.document ? qs(mgl::renamedPartsNotice(mgl::renamedParts(doc_->comp(), *plan.document))) : QString();
    renamedParts_->setText(notice);
    renamedParts_->setAccessibleName(notice);
    renamedParts_->setVisible(!notice.isEmpty());
}

bool ComposerWorkbench::loadPlanText(const QString& text, std::uint64_t seed) {
    const QString base = doc_->revisionToken();  // MG-328: the compile is prepared against this version
    auto r = wb::loadPlan(text.toStdString(), seed, &doc_->comp(), doc_->stepGuard());
    QStringList lines;
    for (const auto& d : r.diagnostics) lines << qs(mgl::formatDiagnostic(d));
    for (const auto& repair : r.padBassRepairs) lines << qs(gen::padBassRepairText(repair));  // MG-1544
    diagnostics_->setPlainText(lines.join('\n'));
    if (!r.ok()) {
        refuse("workbench.bad_plan", tr("The plan was not loaded; see the diagnostics."));
        return false;
    }
    const std::string droppedWords = midi::droppedWordsText(midi::fittedWordsText(doc_->comp()));  // MG-4123
    const Composition next = *r.composition;
    // MG-3933: a plan that would change locked bars is refused here, with the lock named, before anything changes
    if (const auto kept = orch::checkLocksBeforeSaving(doc_->comp(), next, orch::ControllerSource::PlanOnly); !kept.ok()) {
        lines << qs(kept.error().code + ": " + kept.error().message);
        diagnostics_->setPlainText(lines.join('\n'));
        refuse("workbench.bad_plan", qs(kept.error().message));
        return false;
    }
    QString err;
    if (doc_->attached()) {  // MG-328: an explicit compile version with the plan attached in the workspace
        if (!doc_->commitPlan(text, seed, base, tr("Load MGL plan"), &err)) {
            refuse("workbench.bad_plan", err);
            return false;
        }
    } else if (!doc_->apply(tr("Load MGL plan"), [&next](Composition& c) { c = next; return okStatus(); }, &err)) {
        refuse("workbench.bad_plan", err);
        return false;
    }
    proposals_.clear();
    dropCandidateAudio();
    preview_.reset();
    wsPreview_.reset();
    selected_ = -1;
    proposalList_->clear();
    compareView_->clear();
    opsView_->clear();
    lastError_.clear();
    QString loaded = tr("Plan loaded (one undo step).");
    if (!droppedWords.empty()) loaded += QLatin1Char(' ') + qs(droppedWords);
    if (const std::string shared = exporter::channelConflictText(doc_->comp()); !shared.empty()) loaded += QLatin1Char(' ') + qs(shared);  // MG-3546 amendment 001
    if (const std::string kept = mgl::tuningKeptText(r.diagnostics); !kept.empty()) loaded += QLatin1Char(' ') + qs(kept) + QLatin1Char('.');  // MG-4818
    if (!r.engineSwaps.empty()) loaded += QLatin1Char(' ') + qs(gen::engineSwapNotice(r.engineSwaps));  // MG-4278: which engine played
    setStatus(loaded);
    refreshButtons();
    return true;
}

QString ComposerWorkbench::diagnosticsText() const { return diagnostics_->toPlainText(); }

void ComposerWorkbench::refreshPlan() {
    const auto st = wb::planState(doc_->comp());
    outline_->clear();
    if (!st.project) {
        planView_->clear();
        if (st.hasPlan) {
            QStringList lines;
            for (const auto& d : st.diagnostics) lines << qs(mgl::formatDiagnostic(d));
            diagnostics_->setPlainText(lines.join('\n'));
            setStatus(tr("The stored plan does not load; load a plan."));
        } else if (const auto ps = doc_->planStatus(); ps.state == "detached") {
            // Follow-up F3 (MG-554 journey): say why Generate is unavailable instead of claiming that no plan exists.
            setStatus(tr("The plan is detached (%1), so there are no proposals to make; the song keeps your edits. Load the plan "
                         "again to compile it as a new version and work from it.")
                          .arg(ps.detachReason));
            detachedShown_ = true;
        } else {
            setStatus(tr("No plan is stored with this piece; load a plan to get proposals."));
        }
        return;
    }
    planView_->setPlainText(qs(doc_->comp().metadata.at(wb::kPlanMetadataKey)));
    if (detachedShown_) {  // MG-4053: Undo (or another step) brought the attached plan back; the old status no longer holds
        setStatus(tr("The plan is attached again; proposals can be made from it."));
    }
    const auto& plan = st.project->plan;
    const auto& c = doc_->comp();
    auto* secs = new QTreeWidgetItem(outline_, {tr("Sections")});
    int at = c.sections.empty() ? 0 : c.sections.front().startBar;  // the plan's sections follow each other
    for (const auto& s : plan.sections) {
        // MG-3561: the song may hold two sections of one name; then the one at the same bar counts, and the row says its bar.
        const auto named = std::count_if(c.sections.begin(), c.sections.end(), [&](const Section& x) { return x.label == s.name; });
        bool locked = false;
        for (const auto& cs : c.sections)
            if (cs.label == s.name && (named == 1 || cs.startBar == at) && cs.locked) locked = true;
        const QString place = named > 1 ? tr(", bar %1").arg(at + 1) : QString();
        new QTreeWidgetItem(secs, {QString("%1%2 (%3 bars)%4").arg(qs(s.name), place).arg(s.bars).arg(locked ? tr(" locked") : QString())});
        at += s.bars;
    }
    auto* harms = new QTreeWidgetItem(outline_, {tr("Harmonies")});
    for (const auto& h : plan.harmonies) {
        auto* hi = new QTreeWidgetItem(harms, {qs(h.name)});
        const auto bars = mgl::expandHarmonyBars(h);
        for (std::size_t b = 0; b < bars.size(); ++b) {
            const int bar = static_cast<int>(b) + 1;
            bool locked = false;
            for (const auto& l : h.locks)
                if (bar >= l.from && bar <= l.to) locked = true;
            QStringList ch;
            for (const auto& x : bars[b]) ch << qs(x);
            new QTreeWidgetItem(hi, {QString("bar %1: %2%3").arg(bar).arg(ch.join(' ')).arg(locked ? tr(" (locked)") : QString())});
        }
    }
    auto* themes = new QTreeWidgetItem(outline_, {tr("Themes")});
    for (const auto& t : plan.themes) new QTreeWidgetItem(themes, {qs(t.name)});
    auto* tracks = new QTreeWidgetItem(outline_, {tr("Tracks")});
    for (const auto& t : c.tracks) {
        int lockedNotes = 0;
        for (const auto& n : t.notes) lockedNotes += n.locked ? 1 : 0;
        QString label = qs(t.name);
        if (t.locked) label += tr(" (locked)");
        else if (lockedNotes > 0) label += tr(": %n locked note(s)", "", lockedNotes);
        new QTreeWidgetItem(tracks, {label});
    }
    outline_->expandAll();
}

// ---------------- proposals ----------------

bool ComposerWorkbench::generateProposals() {
    auto set = wb::offlineProposals(doc_->comp(), static_cast<std::uint64_t>(seed_->value()));
    proposals_ = std::move(set.proposals);
    dropCandidateAudio();  // MG-518: a new proposal set replaces every earlier candidate
    preview_.reset();
    wsPreview_.reset();
    selected_ = -1;
    proposalList_->blockSignals(true);
    proposalList_->clear();
    for (const auto& p : proposals_)
        proposalList_->addItem(QString("%1 [%2] %3 (%4)").arg(qs(p.id), qs(p.role), qs(p.title), qs(p.provenance.label())));
    proposalList_->blockSignals(false);
    compareView_->clear();
    opsView_->clear();
    refreshButtons();
    if (proposals_.empty()) {
        if (const auto ps = doc_->planStatus(); ps.state == "detached") {  // MG-328: say why there is no plan to work from
            refuse("workbench.plan_detached", tr("the plan is detached (%1); compile or re-attach it first").arg(ps.detachReason));
            detachedShown_ = true;
            return false;
        }
        refuse("workbench.no_proposals", qs(set.note));
        return false;
    }
    lastError_.clear();
    setStatus(tr("%n offline proposal(s); nothing changes until you approve.", "", static_cast<int>(proposals_.size())));
    return true;
}

void ComposerWorkbench::selectProposal(int row) {
    if (row < 0 || row >= static_cast<int>(proposals_.size())) row = -1;
    if (row != selected_) {
        preview_.reset();
        wsPreview_.reset();
    }
    selected_ = row;
    if (proposalList_->currentRow() != row) {
        proposalList_->blockSignals(true);
        proposalList_->setCurrentRow(row);
        proposalList_->blockSignals(false);
    }
    refreshOps();
    if (!preview_) compareView_->clear();
    refreshButtons();
}

void ComposerWorkbench::refreshOps() {
    if (selected_ < 0) {
        opsView_->clear();
        reviseOp_->setRange(0, 0);
        return;
    }
    const auto& p = proposals_[static_cast<std::size_t>(selected_)];
    QStringList lines;
    lines << qs(p.rationale);
    for (std::size_t i = 0; i < p.transaction.ops.size(); ++i) lines << QString("%1: %2").arg(i).arg(describeOp(p.transaction.ops[i]));
    opsView_->setPlainText(lines.join('\n'));
    reviseOp_->setRange(0, std::max(0, static_cast<int>(p.transaction.ops.size()) - 1));
}

bool ComposerWorkbench::compareSelected() {
    if (selected_ < 0) {
        refuse("workbench.no_selection", tr("Select a proposal first."));
        return false;
    }
    // MG-3933: the candidate starts from the stored song, so an edit of a moment ago, such as a lock, is stored first (MG-4132).
    if (const QString why = doc_->storePendingEdits(); !why.isEmpty()) {
        refuse(QStringLiteral("workbench.not_stored"), why);
        return false;
    }
    const auto& proposal = proposals_[static_cast<std::size_t>(selected_)];
    wsPreview_.reset();
    if (auto* svc = doc_->workspaceService()) {
        // MG-329: the candidate is computed by the unchanged MG-293 core, hashed and saved as an agent candidate on its
        // own draft branch before it is shown; approval later commits exactly that stored candidate.
        auto r = ws::previewOnWorkspace(*svc, doc_->bridge()->head(), proposal);
        if (r.ok()) {
            wsPreview_ = std::move(r).take();
            preview_ = wsPreview_->preview;
        } else {
            preview_ = wb::preview(doc_->comp(), proposal);  // shows the refusal diagnostics
            if (preview_->ok) {  // MG-3933: refused only for the song folder: approval needs the stored candidate, so say why there is none
                preview_->ok = false;
                mgl::Diagnostic why;
                why.code = r.error().code;
                why.message = r.error().message;
                preview_->diagnostics.assign(1, why);
            }
        }
    } else {
        preview_ = wb::preview(doc_->comp(), proposal);
    }
    showPreview();
    refreshButtons();
    if (!preview_->ok) {
        refuse(preview_->diagnostics.empty() ? QStringLiteral("workbench.refused_preview") : qs(preview_->diagnostics.front().code),
               tr("The proposal was refused; nothing changed."));
        return false;
    }
    lastError_.clear();
    setStatus(tr("Compared; approve to apply exactly this candidate."));
    return true;
}

void ComposerWorkbench::showPreview() {
    if (!preview_) {
        compareView_->clear();
        return;
    }
    const auto& pv = *preview_;
    QStringList s;
    s << tr("proposal %1").arg(qs(pv.proposalId));
    s << tr("current revision: %1").arg(qs(pv.beforeRevision));
    if (!pv.ok) {
        s << tr("REFUSED:");
        for (const auto& d : pv.diagnostics) s << "  " + qs(mgl::formatDiagnostic(d)) + (d.hint.empty() ? QString() : " (" + qs(d.hint) + ")");
        compareView_->setPlainText(s.join('\n'));
        return;
    }
    const auto& d = pv.diff;
    s << tr("candidate revision: %1").arg(qs(pv.afterRevision));
    for (const auto& n : pv.diagnostics) s << tr("note: %1").arg(qs(n.message));
    for (const auto& swap : pv.engineSwaps) s << tr("engine: %1").arg(qs(gen::engineSwapText(swap)));  // MG-4278
    s << tr("notes: %1 added, %2 removed, %3 modified")
             .arg(static_cast<qulonglong>(d.notesAdded.size()))
             .arg(static_cast<qulonglong>(d.notesRemoved.size()))
             .arg(static_cast<qulonglong>(d.notesModified.size()));
    QStringList chords;
    for (auto i : d.chordsChanged) chords << QString::number(static_cast<qulonglong>(i));
    s << tr("chords changed: %1 (%2 -> %3 events)").arg(chords.isEmpty() ? tr("none") : chords.join(", "))
             .arg(static_cast<qulonglong>(d.chordsBefore)).arg(static_cast<qulonglong>(d.chordsAfter));
    QStringList tr_, sec, paths;
    for (const auto& x : d.tracksChanged) tr_ << qs(x);
    for (const auto& x : d.sectionsChanged) sec << qs(x);
    for (const auto& x : d.planPaths) paths << qs(x);
    s << tr("tracks changed: %1").arg(tr_.isEmpty() ? tr("none") : tr_.join(", "));
    s << tr("sections changed: %1").arg(sec.isEmpty() ? tr("none") : sec.join(", "));
    s << tr("plan paths: %1%2").arg(paths.isEmpty() ? tr("none") : paths.join(", "), d.planPathsTruncated ? " ..." : "");
    s << tr("current ") + criticText(pv.currentCritic);
    s << tr("candidate ") + criticText(pv.candidateCritic);
    s << tr("Locked tracks, notes and chords are identical in the candidate.");
    if (wsPreview_) {  // MG-329: the exact candidate approval will install
        s << tr("Preview hash: %1").arg(qs(wsPreview_->previewHash));
        s << (wsPreview_->saved ? tr("Saved as candidate %1 (not part of the song until you approve).").arg(qs(wsPreview_->candidateBranch))
                                : tr("Not saved: %1. Approval is not possible.").arg(qs(wsPreview_->saveError)));
    }
    compareView_->setPlainText(s.join('\n'));
}

bool ComposerWorkbench::reviseSelected(const wb::OpRevision& r) {
    if (selected_ < 0) {
        refuse("workbench.no_selection", tr("Select a proposal first."));
        return false;
    }
    auto st = wb::revise(proposals_[static_cast<std::size_t>(selected_)], r);
    if (!st.ok()) {
        refuse(qs(st.error().code), qs(st.error().message));
        return false;
    }
    preview_.reset();
    wsPreview_.reset();  // any revision invalidates the comparison
    dropCandidateAudio();  // MG-518
    compareView_->clear();
    refreshOps();
    refreshButtons();
    lastError_.clear();
    setStatus(tr("Proposal revised; compare it again before approving."));
    return true;
}

void ComposerWorkbench::reviseFromForm() {
    wb::OpRevision r;
    r.op = static_cast<std::size_t>(reviseOp_->value());
    if (reviseBar_->value() > 0) r.bar = reviseBar_->value();
    const QString chords = reviseChords_->text().trimmed();
    if (!chords.isEmpty()) {
        std::vector<std::string> v;
        for (const auto& c : chords.split(' ', Qt::SkipEmptyParts)) v.push_back(c.toStdString());
        r.chords = std::move(v);
    }
    if (reviseVelocity_->value() != reviseVelocity_->minimum()) r.velocityOffset = reviseVelocity_->value();
    if (reviseTranspose_->value() != reviseTranspose_->minimum()) r.transpose = reviseTranspose_->value();
    if (reviseProgram_->value() != reviseProgram_->minimum()) r.program = reviseProgram_->value();
    if (reviseSeed_->value() > 0) r.seed = static_cast<std::uint64_t>(reviseSeed_->value());
    if (reviseMute_->currentIndex() > 0) r.mute = reviseMute_->currentIndex() == 1;
    reviseSelected(r);
}

void ComposerWorkbench::removeSelectedOp() {
    wb::OpRevision r;
    r.op = static_cast<std::size_t>(reviseOp_->value());
    r.remove = true;
    reviseSelected(r);
}

bool ComposerWorkbench::approveSelected() {
    if (selected_ < 0) {
        refuse("workbench.no_preview", tr("Select and compare a proposal before approving."));
        return false;
    }
    const auto& p = proposals_[static_cast<std::size_t>(selected_)];
    auto next = wb::approvedComposition(doc_->comp(), p, preview_);
    if (!next.ok()) {
        refuse(qs(next.error().code), qs(next.error().message));
        refreshButtons();
        return false;
    }
    const Composition cand = next.value();
    const QString label = tr("Approve %1: %2").arg(qs(p.role), qs(p.title));
    QString err;
    if (doc_->attached()) {  // MG-329: commit exactly the stored, hash-verified candidate as the person's approval
        if (!wsPreview_) {
            refuse("workbench.no_preview", tr("Compare the proposal again before approving."));
            return false;
        }
        if (!doc_->acceptWorkbenchPreview(*wsPreview_, label, &err)) {
            refuse(doc_->lastErrorCode(), err);
            refreshButtons();
            return false;
        }
        wsPreview_.reset();
        preview_.reset();
        dropCandidateAudio();  // MG-518
        lastError_.clear();
        setStatus(tr("Approved exactly the previewed candidate as one version: %1").arg(label));
        refreshButtons();
        emit approved();
        return true;
    }
    if (!doc_->apply(label, [&cand](Composition& c) { c = cand; return okStatus(); }, &err)) {
        refuse("workbench.apply_failed", err);
        return false;
    }
    dropCandidateAudio();  // MG-518: the approved candidate is now the song; its audition audio is dropped
    lastError_.clear();
    setStatus(tr("Approved as one undo step: %1").arg(label));
    refreshButtons();
    emit approved();
    return true;
}

bool ComposerWorkbench::rejectSelected() {
    if (selected_ < 0 || selected_ >= static_cast<int>(proposals_.size())) {
        refuse("workbench.no_selection", tr("Select a proposal first."));
        return false;
    }
    const auto& p = proposals_[static_cast<std::size_t>(selected_)];
    const QString label = QString("%1 [%2] %3").arg(qs(p.id), qs(p.role), qs(p.title));
    QString kept;
    if (auto* svc = doc_->workspaceService(); svc && wsPreview_ && wsPreview_->saved && wsPreview_->candidateRevision) {
        // MG-509 reject and retain: one append-only record; the stored candidate's music is kept.
        auto r = orch::rejectCandidate(*svc, ws::processIdGenerator(), {wsPreview_->candidateRevision->str(), wsPreview_->previewHash}, {},
                                       ws::Actor::user(), ws::utcNow());
        if (!r.ok()) {
            refuse(qs(r.error().code), qs(r.error().message));
            return false;
        }
        kept = tr(" The stored candidate keeps its music; Candidate decisions can withdraw the rejection.");
    }
    proposals_.erase(proposals_.begin() + selected_);
    delete proposalList_->takeItem(selected_);
    preview_.reset();
    wsPreview_.reset();
    dropCandidateAudio();  // MG-518: the rejected candidate's audition audio is dropped
    selected_ = -1;
    proposalList_->blockSignals(true);
    proposalList_->setCurrentRow(-1);
    proposalList_->blockSignals(false);
    refreshOps();
    compareView_->clear();
    refreshButtons();
    lastError_.clear();
    setStatus(tr("Rejected %1; the song is unchanged.%2").arg(label, kept));
    return true;
}

bool ComposerWorkbench::auditionCandidate() {
    if (!preview_ || !preview_->ok || !preview_->candidate) {
        refuse("workbench.no_preview", tr("Compare a proposal before auditioning its candidate."));
        return false;
    }
    // MG-512: the candidate becomes the transport owner (the song or an instrument preview is preempted).
    const QString label = qs(preview_->proposalId);
    Composition audition = *preview_->candidate;
    if (wsPreview_ && wsPreview_->saved) {  // MG-329: play the stored candidate that approval would install
        auto stored = ws::loadCandidate(*doc_->workspaceService(), *wsPreview_);
        if (!stored.ok()) {
            refuse(qs(stored.error().code), qs(stored.error().message));
            return false;
        }
        audition = stored->score;
    }
    auto st = transport_->claimAndLoad(transport::TransportOwner::CandidateAudition, label,
                                       QString("candidate:%1:%2").arg(label, qs(preview_->afterRevision)), audition);
    if (!st.ok()) {
        refuse(qs(st.error().code), qs(st.error().message));
        return false;
    }
    auto play = transport_->play();
    lastError_.clear();
    setStatus((play.ok() ? tr("Auditioning candidate %1 (%2 s); the piece is unchanged.") : tr("Candidate %1 loaded (%2 s); playback unavailable; the piece is unchanged."))
                  .arg(label).arg(transport_->player()->duration(), 0, 'f', 1));
    emit auditionLoaded();
    return true;
}

bool ComposerWorkbench::auditionCurrent() {
    // MG-512: the current piece is song material, shared with the main transport (invalidated by document edits).
    auto st = transport_->claimAndLoad(transport::TransportOwner::Song, "song", "song", doc_->comp());
    if (!st.ok()) {
        refuse(qs(st.error().code), qs(st.error().message));
        return false;
    }
    auto play = transport_->play();
    lastError_.clear();
    setStatus((play.ok() ? tr("Auditioning the current piece (%1 s).") : tr("Current piece loaded (%1 s); playback unavailable."))
                  .arg(transport_->player()->duration(), 0, 'f', 1));
    emit auditionLoaded();
    return true;
}

void ComposerWorkbench::refreshButtons() {
    const bool hasPlan = wb::planState(doc_->comp()).project.has_value();
    generateBtn_->setEnabled(hasPlan);
    const bool sel = selected_ >= 0 && selected_ < static_cast<int>(proposals_.size());
    compareBtn_->setEnabled(sel);
    rejectBtn_->setEnabled(sel);
    reviseBtn_->setEnabled(sel);
    removeOpBtn_->setEnabled(sel);
    // MG-4707 FR-006: with a song folder attached, only a preview saved as a candidate may be approved or auditioned.
    const bool candidate = preview_ && preview_->ok && preview_->candidate && (!doc_->attached() || (wsPreview_ && wsPreview_->saved));
    auditionCandBtn_->setEnabled(candidate);
    approveBtn_->setEnabled(sel && candidate && wb::approvedComposition(doc_->comp(), proposals_[static_cast<std::size_t>(selected_)], preview_).ok());
}

// ---------------- tools and roles ----------------

void ComposerWorkbench::populateTools() {
    const auto reg = mcp::builtinRegistry();
    const auto tools = reg.tools();
    toolTable_->setRowCount(static_cast<int>(tools.size()));
    for (int i = 0; i < static_cast<int>(tools.size()); ++i) {
        const auto* t = tools[static_cast<std::size_t>(i)];
        QStringList caps;
        for (const auto& c : t->capabilities) caps << qs(c);
        toolTable_->setItem(i, 0, new QTableWidgetItem(qs(t->name)));
        toolTable_->setItem(i, 1, new QTableWidgetItem(qs(t->title)));
        toolTable_->setItem(i, 2, new QTableWidgetItem(qs(mcp::sideEffectName(t->sideEffect))));
        toolTable_->setItem(i, 3, new QTableWidgetItem(caps.join(", ")));
        auto* description = new QTableWidgetItem(qs(t->description));
        if (description->text().size() > 512) {  // MG-2787: a screen reader name stays under 512 characters
            description->setData(Qt::AccessibleTextRole, tr("Description of %1").arg(qs(t->name)));
            description->setData(Qt::AccessibleDescriptionRole, description->text());
        }
        toolTable_->setItem(i, 4, description);
    }
}

void ComposerWorkbench::filterTools(const QString& text) {
    for (int i = 0; i < toolTable_->rowCount(); ++i) {
        bool match = text.isEmpty();
        for (int col : {0, 1, 4})
            if (!match && toolTable_->item(i, col)->text().contains(text, Qt::CaseInsensitive)) match = true;
        toolTable_->setRowHidden(i, !match);
    }
}

int ComposerWorkbench::visibleToolCount() const {
    int n = 0;
    for (int i = 0; i < toolTable_->rowCount(); ++i) n += toolTable_->isRowHidden(i) ? 0 : 1;
    return n;
}

void ComposerWorkbench::populateRoles() {
    for (const auto& r : orch::builtinRoleProfiles()) {
        QStringList resp;
        for (const auto& x : r.responsibilities) resp << qs(x);
        auto* item = new QListWidgetItem(QString("%1 (%2)%3").arg(qs(r.title), qs(r.id), r.proposesChanges ? tr(" - proposes changes") : QString()), roleList_);
        item->setToolTip(resp.join("; "));
    }
}

// ---------------- status ----------------

QString ComposerWorkbench::statusText() const { return status_->text(); }

void ComposerWorkbench::refuse(const QString& code, const QString& message) {
    lastError_ = code;
    setStatus(QString("%1: %2").arg(code, message));
}

void ComposerWorkbench::setStatus(const QString& s) {
    status_->setText(s);
    detachedShown_ = false;  // MG-4053: set again by the callers that say the plan is detached
}

void ComposerWorkbench::dropCandidateAudio() {
    if (transport_) transport_->renderCache()->invalidatePrefix("candidate:");
}

}  // namespace mg::gui
