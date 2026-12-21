// MG-2995: see import_preview_dialog.h.
#include "import_preview_dialog.h"

#include <QComboBox>
#include <QDialogButtonBox>
#include <QHBoxLayout>
#include <QHeaderView>
#include <QLabel>
#include <QPushButton>
#include <QTableWidget>
#include <QVBoxLayout>

#include "midigenesis/analysis/import_preview.h"

namespace mg::gui {
namespace {
// Tool tips would read marks in a name as layout.
QString plainTip(const QString& text) { return QStringLiteral("<span>%1</span>").arg(text.toHtmlEscaped()); }
}  // namespace

ImportPreviewDialog::ImportPreviewDialog(const QString& fileName, const Composition& song, QWidget* parent) : QDialog(parent), song_(song) {
    setObjectName(QStringLiteral("importPreviewDialog"));
    setWindowTitle(tr("Import preview"));
    const auto preview = analysis::importPreview(song);
    const auto label = [&](std::size_t i) { return tr("%1 %2").arg(i + 1).arg(QString::fromStdString(preview.parts[i].name)); };
    auto* lay = new QVBoxLayout(this);
    const auto line = [&](const QString& text) {
        auto* l = new QLabel(text, this);
        l->setTextFormat(Qt::PlainText);
        l->setWordWrap(true);
        lay->addWidget(l);
        return l;
    };
    line(tr("%1 will be opened with these parts.").arg(fileName));

    table_ = new QTableWidget(static_cast<int>(preview.parts.size()), 4, this);
    table_->setObjectName(QStringLiteral("importPreviewTable"));
    table_->setAccessibleName(tr("Parts of the file and their roles"));
    table_->setHorizontalHeaderLabels({tr("Track"), tr("Name"), tr("Notes"), tr("Role")});
    table_->verticalHeader()->hide();
    table_->horizontalHeader()->setSectionResizeMode(1, QHeaderView::Stretch);
    table_->setEditTriggers(QAbstractItemView::NoEditTriggers);
    table_->setSelectionBehavior(QAbstractItemView::SelectRows);
    table_->setTabKeyNavigation(false);
    for (int row = 0; row < table_->rowCount(); ++row) {
        const auto& part = preview.parts[static_cast<std::size_t>(row)];
        const QString name = QString::fromStdString(part.name);
        table_->setItem(row, 0, new QTableWidgetItem(QString::number(row + 1)));
        table_->setItem(row, 1, new QTableWidgetItem(name));
        table_->item(row, 1)->setToolTip(plainTip(name));
        table_->setItem(row, 2, new QTableWidgetItem(QString::number(part.notes)));
        table_->setItem(row, 3, new QTableWidgetItem);
    }
    lay->addWidget(table_, 1);

    auto* choice = new QHBoxLayout;
    auto* leadLabel = new QLabel(tr("&Lead track:"), this);
    lead_ = new QComboBox(this);
    lead_->setObjectName(QStringLiteral("importPreviewLead"));
    lead_->setAccessibleName(tr("Lead track"));
    lead_->setSizeAdjustPolicy(QComboBox::AdjustToMinimumContentsLengthWithIcon);
    lead_->setMinimumContentsLength(24);
    lead_->addItem(preview.lead ? tr("Keep the roles as read (lead: %1)").arg(label(*preview.lead)) : tr("Keep the roles as read (no lead)"), -1);
    for (std::size_t i = 0; i < preview.parts.size(); ++i)
        if (preview.parts[i].canLead) lead_->addItem(label(i), static_cast<int>(i));
    leadLabel->setBuddy(lead_);
    choice->addWidget(leadLabel);
    choice->addWidget(lead_, 1);
    lay->addLayout(choice);

    QString hint;
    if (!preview.lead)
        hint = preview.suggestion ? tr("No part is marked as lead. Suggestion: %1 (highest part that plays in at least 30% of the bars).").arg(label(*preview.suggestion))
                                  : tr("No part is marked as lead, and none fits the lead rule.");
    line(hint)->setObjectName(QStringLiteral("importPreviewSuggestion"));
    lead_->setAccessibleDescription(hint);

    auto* buttons = new QDialogButtonBox(QDialogButtonBox::Cancel, this);
    auto* import = buttons->addButton(tr("&Import"), QDialogButtonBox::AcceptRole);
    import->setObjectName(QStringLiteral("importPreviewImport"));
    import->setDefault(true);
    lay->addWidget(buttons);
    connect(buttons, &QDialogButtonBox::accepted, this, &QDialog::accept);
    connect(buttons, &QDialogButtonBox::rejected, this, &QDialog::reject);
    connect(lead_, &QComboBox::currentIndexChanged, this, [this] { showRoles(); });
    showRoles();
    lead_->setFocus();
    resize(560, 420);
}

std::optional<std::size_t> ImportPreviewDialog::chosenLead() const {
    const int track = lead_->currentData().toInt();
    return track < 0 ? std::nullopt : std::optional<std::size_t>(static_cast<std::size_t>(track));
}

void ImportPreviewDialog::showRoles() {
    Composition opened = song_;
    if (const auto lead = chosenLead()) analysis::applyLead(opened, *lead);
    for (int row = 0; row < table_->rowCount(); ++row)
        table_->item(row, 3)->setText(QString::fromStdString(roleName(opened.tracks[static_cast<std::size_t>(row)].role)));
}

}  // namespace mg::gui
