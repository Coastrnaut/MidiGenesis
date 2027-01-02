// MG-3808: the page "Originality" of the Evaluation panel. See originality_panel.h.
#include "originality_panel.h"

#include <QComboBox>
#include <QFileDialog>
#include <QFileInfo>
#include <QFormLayout>
#include <QHBoxLayout>
#include <QHeaderView>
#include <QLabel>
#include <QLineEdit>
#include <QPlainTextEdit>
#include <QPushButton>
#include <QStringList>
#include <QTableWidget>
#include <QVBoxLayout>
#include <utility>

#include "editors.h"
#include "midigenesis/core/project.h"
#include "midigenesis/workspace/screen_reference.h"
#include "off_ui_thread.h"

namespace mg::gui {

namespace {

// Rows of the approval list: 0 is the person's own work, 1 is approved for this use.
constexpr int kApproved = 1;

QString text(const Json& j) { return QString::fromStdString(j.asString()); }

// "LEAD, bars 9-12", from a place of the report: a track or a list of tracks, and the first and last bar.
QString placeText(const Json& place) {
    QStringList tracks;
    if (place["track"].isString()) tracks << text(place["track"]);
    for (const Json& t : place["tracks"].asArray()) tracks << text(t);
    const auto& bars = place["bars"].asArray();
    if (bars.size() != 2) return tracks.join(" + ");
    return QObject::tr("%1, bars %2-%3").arg(tracks.join(" + ")).arg(bars[0].asInt()).arg(bars[1].asInt());
}

QString placesText(const Json& entry) {
    return QObject::tr("in the song: %1; in the reference: %2").arg(placeText(entry["song"]), placeText(entry["reference"]));
}

void writeOutcome(const Json& report, QStringList& lines) {
    const std::string outcome = report["outcome"].asString();
    if (outcome == "hit") lines << QObject::tr("Outcome: hit. The song shares a passage with a reference.");
    else if (outcome == "clear") lines << QObject::tr("Outcome: clear. No shared passage was found in the chosen references.");
    else if (outcome == "not_compared") lines << QObject::tr("Outcome: not compared. No reference could be compared with the song in this mode.");
    else if (outcome == "not_all_compared")
        lines << QObject::tr("Outcome: not all compared. No shared passage was found, but some references could not be compared.");
    else lines << QObject::tr("Outcome: not screened.");
    lines << QObject::tr("Mode: %1").arg(text(report["mode"]));
}

// MG-5009: a report without the list compared every reference.
void writeLeftOut(const Json& report, QStringList& lines) {
    if (!report.contains("left_out")) return;
    lines << QString() << QObject::tr("References that were not compared");
    for (const Json& e : report["left_out"].asArray()) lines << QObject::tr("- %1: %2").arg(text(e["source"]), text(e["text"]));
}

void writeHits(const Json& report, QStringList& lines) {
    lines << QString() << QObject::tr("Hits");
    const auto before = lines.size();
    for (const Json& match : report["matches"].asArray()) {
        if (!match["hit"].asBool() && !match["run_hit"].asBool()) continue;
        QString line = QObject::tr("- %1: overlap %2").arg(text(match["source"])).arg(match["overlap"].asDouble(), 0, 'f', 2);
        const Json& passage = match["passage"];
        line += passage["located"].asBool() ? "; " + placesText(passage) : QObject::tr("; no place, because no run of notes is the same");
        lines << line;
    }
    for (const Json& voice : report["voice_locations"]["entries"].asArray())
        lines << QObject::tr("- %1: a voice with %2 equal notes; ").arg(text(voice["source"])).arg(voice["notes"].asInt()) + placesText(voice);
    for (const Json& entry : report["representations"].asArray())
        if (entry["hit"].asBool()) lines << QObject::tr("- %1: hit by %2").arg(text(entry["source"]), text(entry["representation"]));
    for (const Json& span : report["spans"]["entries"].asArray())
        lines << QObject::tr("- %1: a passage with %2 equal notes; ").arg(text(span["source"])).arg(span["notes_equal"].asInt()) + placesText(span);
    if (lines.size() == before) lines << QObject::tr("- none");
}

void writeReuse(const Json& report, QStringList& lines) {
    if (!report.contains("within_song_reuse")) return;
    lines << QString() << QObject::tr("Passages that come back within the song (normal, never a hit)");
    const auto& entries = report["within_song_reuse"]["entries"].asArray();
    for (const Json& entry : entries)
        lines << QObject::tr("- %1; again: %2").arg(placeText(entry["first"]), placeText(entry["again"]));
    if (entries.empty()) lines << QObject::tr("- none");
}

void writeRecord(const Json& report, QStringList& lines) {
    lines << QString() << QObject::tr("Provenance record");
    for (const Json& source : report["sources"].asArray())
        lines << QObject::tr("- %1, version %2; %3; approved by: %4; file: %5")
                     .arg(text(source["label"]), text(source["version"]),
                          source["approval"].asString() == "own_work" ? QObject::tr("own work") : QObject::tr("approved for this use"),
                          text(source["approved_by"]), text(source["file"]));
}

void writeErrorRates(const Json& report, QStringList& lines) {
    const Json& rates = report["error_rates"];
    const auto share = [](const Json& s) { return QObject::tr("%1 of %2").arg(s["count"].asInt()).arg(s["of"].asInt()); };
    lines << QString() << QObject::tr("How often this mode was wrong (%1)").arg(text(rates["basis"]));
    lines << QObject::tr("- detector: %1 %2").arg(text(rates["detector"]["name"]), text(rates["detector"]["version"]));
    lines << QObject::tr("- false hits: %1; misses: %2").arg(share(rates["false_hits"]), share(rates["misses"]));
}

}  // namespace

OriginalityPanel::OriginalityPanel(StudioDocument* doc, QWidget* parent) : QWidget(parent), doc_(doc) {
    setObjectName("originalityPanel");
    setAccessibleName(tr("Originality"));

    auto* about = new QLabel(tr("Compares the song with reference songs that you choose. It finds near-literal copies only and is no "
                                "judgement of rights or merit. References are kept until the program closes. The bundle export writes "
                                "originality_screen.json with the same references, in the mode chosen here."),
                             this);
    about->setWordWrap(true);

    const auto field = [this](const QString& name, const QString& hint) {
        auto* edit = new QLineEdit(this);
        edit->setAccessibleName(name);
        edit->setPlaceholderText(hint);
        return edit;
    };
    name_ = field(tr("Name of the reference"), tr("empty: the name of the file"));
    approver_ = field(tr("Approved by"), tr("the person who allowed this use"));
    version_ = field(tr("Version of the reference"), tr("optional; empty: made from its notes"));
    name_->setObjectName("originalityName");
    approver_->setObjectName("originalityApprover");
    version_->setObjectName("originalityVersion");
    approval_ = new QComboBox(this);
    approval_->setObjectName("originalityApproval");
    approval_->setAccessibleName(tr("Approval of the reference"));
    approval_->addItems({tr("My own work"), tr("Approved for this use")});  // row kApproved is the second one

    add_ = new QPushButton(tr("Add reference file..."), this);
    add_->setObjectName("originalityAdd");
    remove_ = new QPushButton(tr("Remove reference"), this);
    remove_->setObjectName("originalityRemove");
    run_ = new QPushButton(tr("Run screen"), this);
    run_->setObjectName("originalityRun");

    table_ = new QTableWidget(0, 5, this);
    table_->setObjectName("originalityReferences");
    table_->setAccessibleName(tr("Chosen references"));
    table_->setHorizontalHeaderLabels({tr("Name"), tr("Version"), tr("Approval"), tr("Approved by"), tr("File")});
    table_->horizontalHeader()->setStretchLastSection(true);
    table_->setEditTriggers(QAbstractItemView::NoEditTriggers);
    table_->setSelectionBehavior(QAbstractItemView::SelectRows);
    table_->setSelectionMode(QAbstractItemView::SingleSelection);
    table_->setTabKeyNavigation(false);  // Tab leaves the table
    nameTableCornerButton(table_);

    mode_ = new QComboBox(this);
    mode_->setObjectName("originalityMode");
    mode_->setAccessibleName(tr("Mode of the screen"));
    for (const auto& [caption, mode] : {std::pair(tr("Top line"), analysis::ScreenMode::Top),
                                        std::pair(tr("Every voice"), analysis::ScreenMode::AllVoice),
                                        std::pair(tr("All tracks together"), analysis::ScreenMode::Combined)})
        mode_->addItem(caption, QString(analysis::screenModeName(mode)));

    status_ = new QLabel(this);
    status_->setObjectName("originalityStatus");
    status_->setWordWrap(true);
    result_ = new QPlainTextEdit(this);
    result_->setObjectName("originalityResult");
    result_->setAccessibleName(tr("Result of the screen"));
    result_->setReadOnly(true);
    result_->setTabChangesFocus(true);

    auto* form = new QFormLayout;
    form->addRow(tr("Name"), name_);
    form->addRow(tr("Approval"), approval_);
    form->addRow(tr("Approved by"), approver_);
    form->addRow(tr("Version"), version_);
    auto* listButtons = new QHBoxLayout;
    listButtons->addWidget(add_);
    listButtons->addWidget(remove_);
    listButtons->addStretch();
    auto* runRow = new QHBoxLayout;
    runRow->addWidget(new QLabel(tr("Mode"), this));
    runRow->addWidget(mode_);
    runRow->addWidget(run_);
    runRow->addStretch();
    auto* page = new QVBoxLayout(this);
    page->addWidget(about);
    page->addLayout(form);
    page->addLayout(listButtons);
    page->addWidget(table_);
    page->addLayout(runRow);
    page->addWidget(status_);
    page->addWidget(result_, 1);

    connect(add_, &QPushButton::clicked, this, [this] {
        const QString path = QFileDialog::getOpenFileName(this, tr("Add reference file"), QString(),
                                                          tr("Songs (*.mid *.midi *.mgl *.json *.mgproj *.txt)"));
        if (!path.isEmpty()) addReferenceFile(path);
    });
    connect(remove_, &QPushButton::clicked, this, [this] { removeReference(table_->currentRow()); });
    connect(run_, &QPushButton::clicked, this, &OriginalityPanel::runScreen);
    connect(approval_, &QComboBox::currentIndexChanged, this, &OriginalityPanel::updateButtons);
    connect(table_, &QTableWidget::itemSelectionChanged, this, &OriginalityPanel::updateButtons);
    connect(doc_, &StudioDocument::changed, this, &OriginalityPanel::songChanged);
    say(tr("Add at least one reference to run the screen."));
    updateButtons();
}

bool OriginalityPanel::addReferenceFile(const QString& path) {
    if (running_) return false;
    const bool approved = approval_->currentIndex() == kApproved;
    const QString approver = approver_->text().trimmed();
    if (approved && approver.isEmpty()) {
        say(tr("Not added: write in \"Approved by\" who allowed this use."));
        approver_->setFocus();
        return false;
    }
    auto read = ws::readScreenReference(path.toStdString());
    if (!read.ok()) {
        say(tr("Not added: %1").arg(QString::fromStdString(read.error().message)));
        return false;
    }
    analysis::ScreenSource source = std::move(read).take();
    const QString name = name_->text().trimmed();
    source.label = (name.isEmpty() ? QFileInfo(path).completeBaseName() : name).toStdString();
    source.version = version_->text().trimmed().toStdString();
    source.provenance = approved ? "approved:" + approver.toStdString() : "original";
    if (approved) source.approvedBy = approver.toStdString();

    // The screen itself says whether it takes the list (a name used twice, too many references, a text that is too long).
    references_.push_back(std::move(source));
    const auto accepted = analysis::originalityScreenJson(Composition{}, references_);
    if (!accepted.ok()) {
        references_.pop_back();
        say(tr("Not added: %1").arg(QString::fromStdString(accepted.error().message)));
        return false;
    }
    name_->clear();
    version_->clear();
    say(tr("Added %1.").arg(QString::fromStdString(references_.back().label)));
    referencesChanged();
    return true;
}

void OriginalityPanel::removeReference(int row) {
    if (running_ || row < 0 || row >= static_cast<int>(references_.size())) return;
    const QString name = QString::fromStdString(references_[static_cast<std::size_t>(row)].label);
    references_.erase(references_.begin() + row);
    say(references_.empty() ? tr("Removed %1. Add at least one reference to run the screen.").arg(name) : tr("Removed %1.").arg(name));
    referencesChanged();
}

analysis::ScreenMode OriginalityPanel::mode() const {
    return *analysis::screenModeFromName(mode_->currentData().toString().toStdString());
}

bool OriginalityPanel::runScreen() {
    if (running_ || references_.empty() || doc_->comp().tracks.empty()) return false;
    const Composition song = doc_->comp();
    analysis::ScreenOptions options;
    options.mode = mode();
    options.baseline = true;  // as in the exported file
    running_ = true;
    say(tr("The screen is running..."));
    updateButtons();
    auto report = runOffUiThread<Result<Json>>(
        [&] { return analysis::originalityScreenJson(song, references_, analysis::kScreenDefaultThreshold, false, options); });
    running_ = false;
    updateButtons();
    if (!report.ok()) {
        say(tr("The screen could not run: %1").arg(QString::fromStdString(report.error().message)));
        return false;
    }
    report_ = std::move(report).take();
    screenedSong_ = toJson(song).dump();
    oldBecause_.clear();
    say(tr("The screen is done."));
    showResult();
    songChanged();  // the song may have changed during the run
    return true;
}

void OriginalityPanel::songChanged() {
    updateButtons();
    if (!report_ || resultIsOld() || toJson(doc_->comp()).dump() == screenedSong_) return;
    oldBecause_ = tr("This result is old: the song changed after the screen ran. Run it again.");
    showResult();
}

void OriginalityPanel::referencesChanged() {
    showReferences();
    updateButtons();
    if (!report_) return;
    oldBecause_ = tr("This result is old: the references changed after the screen ran. Run it again.");
    showResult();
}

// The rows are the record of the report, so that the list says the same as a result.
void OriginalityPanel::showReferences() {
    table_->setRowCount(0);
    const auto record = analysis::originalityScreenJson(Composition{}, references_);
    if (!record.ok()) return;
    for (const Json& source : record.value()["sources"].asArray()) {
        const int row = table_->rowCount();
        table_->insertRow(row);
        const QString approval = source["approval"].asString() == "own_work" ? tr("own work") : tr("approved for this use");
        const QStringList cells{text(source["label"]), text(source["version"]), approval, text(source["approved_by"]), text(source["file"])};
        for (int column = 0; column < cells.size(); ++column) table_->setItem(row, column, new QTableWidgetItem(cells[column]));
    }
}

void OriginalityPanel::showResult() {
    QStringList lines;
    if (resultIsOld()) lines << oldBecause_ << QString();
    writeOutcome(*report_, lines);
    writeLeftOut(*report_, lines);
    writeHits(*report_, lines);
    writeReuse(*report_, lines);
    writeRecord(*report_, lines);
    writeErrorRates(*report_, lines);
    lines << QString() << text((*report_)["statement"]);
    result_->setPlainText(lines.join('\n'));
}

void OriginalityPanel::updateButtons() {
    approver_->setEnabled(approval_->currentIndex() == kApproved);
    add_->setEnabled(!running_);
    remove_->setEnabled(!running_ && table_->currentRow() >= 0);
    run_->setEnabled(!running_ && !references_.empty() && !doc_->comp().tracks.empty());
}

void OriginalityPanel::say(const QString& sentence) { status_->setText(sentence); }

}  // namespace mg::gui
