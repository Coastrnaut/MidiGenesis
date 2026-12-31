// MG-3940: see resume_choice.h and specs/3940-mg-3940-studio-resume-thumbnail/contracts/resume-choice.md.
#include "resume_choice.h"

#include <QDialogButtonBox>
#include <QFont>
#include <QFontMetrics>
#include <QHBoxLayout>
#include <QLabel>
#include <QPainter>
#include <QPainterPath>
#include <QPixmap>
#include <QPushButton>
#include <QScrollArea>
#include <QVBoxLayout>

#include <algorithm>
#include <set>

namespace mg::gui {

using mg::orch::TaskState;

bool isResumableState(TaskState s) {
    return s == TaskState::Queued || s == TaskState::Ready || s == TaskState::WaitingApproval || s == TaskState::Interrupted ||
           s == TaskState::Uncertain;
}

std::vector<ResumeItem> resumableItems(const mg::orch::SessionView& view) {
    std::vector<ResumeItem> out;
    for (const auto& t : view.tasks) {  // queue order
        if (!isResumableState(t.state)) continue;
        ResumeItem i;
        i.key = t.key;
        i.role = t.record.role;
        i.state = t.state;
        i.runsStarted = static_cast<int>(std::count_if(t.history.begin(), t.history.end(),
                                                        [](const mg::orch::TaskTransition& h) { return h.to == TaskState::Running; }));
        out.push_back(std::move(i));
    }
    return out;
}

ResumeMark markFor(TaskState s) {
    switch (s) {
        case TaskState::WaitingApproval: return ResumeMark::WaitingApproval;
        case TaskState::Interrupted: return ResumeMark::Interrupted;
        case TaskState::Uncertain: return ResumeMark::Uncertain;
        default: return ResumeMark::NotStarted;  // queued, ready
    }
}

QString markText(ResumeMark m) {
    switch (m) {
        case ResumeMark::NotStarted: return QObject::tr("not started");
        case ResumeMark::WaitingApproval: return QObject::tr("waiting for approval");
        case ResumeMark::Interrupted: return QObject::tr("interrupted");
        case ResumeMark::Uncertain: return QObject::tr("uncertain");
    }
    return {};
}

QString markMeaning(ResumeMark m) {
    switch (m) {
        case ResumeMark::NotStarted: return QObject::tr("has not run yet");
        case ResumeMark::WaitingApproval: return QObject::tr("waits for your approval");
        case ResumeMark::Interrupted: return QObject::tr("stopped before it finished; it runs again from its saved records");
        case ResumeMark::Uncertain: return QObject::tr("its answer may be lost; it is never sent again without your decision");
    }
    return {};
}

QString resumeStateText(TaskState s) { return QString::fromUtf8(mg::orch::taskStateName(s).data(), static_cast<int>(mg::orch::taskStateName(s).size())).replace(QLatin1Char('_'), QLatin1Char(' ')); }

SizeClass sizeClassFor(const std::optional<QSize>& available) {
    if (!available || available->width() <= 0) return SizeClass::Regular;
    if (available->width() < 1024) return SizeClass::Compact;
    if (available->width() < 1920) return SizeClass::Regular;
    return SizeClass::Wide;
}

QSize thumbnailSize(SizeClass c) {
    switch (c) {
        case SizeClass::Compact: return {96, 54};
        case SizeClass::Regular: return {160, 90};
        case SizeClass::Wide: return {240, 135};
    }
    return {160, 90};
}

QString sizeClassName(SizeClass c) {
    switch (c) {
        case SizeClass::Compact: return QStringLiteral("compact");
        case SizeClass::Regular: return QStringLiteral("regular");
        case SizeClass::Wide: return QStringLiteral("wide");
    }
    return QStringLiteral("regular");
}

namespace {
// The mark's shape (FR-004: shape and text, never colour alone): circle outline, hourglass, broken bar, question mark.
void drawShape(QPainter& p, ResumeMark m, const QRectF& r) {
    QPen pen(Qt::black, std::max(1.0, r.height() / 10.0));
    p.setPen(pen);
    p.setBrush(Qt::NoBrush);
    switch (m) {
        case ResumeMark::NotStarted:
            p.drawEllipse(r.adjusted(2, 2, -2, -2));
            break;
        case ResumeMark::WaitingApproval: {
            QPainterPath path;
            path.moveTo(r.topLeft());
            path.lineTo(r.topRight());
            path.lineTo(r.bottomLeft());
            path.lineTo(r.bottomRight());
            path.closeSubpath();
            p.drawPath(path);
            break;
        }
        case ResumeMark::Interrupted: {
            const double y = r.center().y();
            p.drawLine(QPointF(r.left(), y), QPointF(r.center().x() - r.width() / 8, y));
            p.drawLine(QPointF(r.center().x() + r.width() / 8, y), QPointF(r.right(), y));
            break;
        }
        case ResumeMark::Uncertain: {
            QFont f = p.font();
            f.setPixelSize(static_cast<int>(r.height()));
            f.setBold(true);
            p.setFont(f);
            p.drawText(r, Qt::AlignCenter, QStringLiteral("?"));
            break;
        }
    }
}
}  // namespace

QImage drawThumbnail(const ResumeItem& item, QSize size) {
    QImage img(size, QImage::Format_ARGB32_Premultiplied);
    img.fill(Qt::white);
    QPainter p(&img);
    p.setRenderHint(QPainter::Antialiasing);
    p.setPen(QPen(Qt::darkGray, 1));
    p.drawRect(QRect(QPoint(0, 0), size - QSize(1, 1)));
    const ResumeMark m = markFor(item.state);
    const int h = size.height();
    const int line = std::max(8, h / 6);
    drawShape(p, m, QRectF(4, 4, line * 1.6, line * 1.6));
    QFont f = p.font();
    f.setPixelSize(line);
    p.setFont(f);
    p.setPen(Qt::black);
    const QFontMetrics fm(f);
    const int textLeft = 8 + static_cast<int>(line * 1.6);
    p.drawText(QRect(textLeft, 4, size.width() - textLeft - 4, line + 2), Qt::AlignLeft | Qt::AlignVCenter,
               fm.elidedText(markText(m), Qt::ElideRight, size.width() - textLeft - 4));
    const QString name = QString::fromStdString(item.role.empty() ? item.key : item.role + " " + item.key);
    p.drawText(QRect(4, h / 2 - line / 2, size.width() - 8, line + 2), Qt::AlignLeft | Qt::AlignVCenter,
               fm.elidedText(name, Qt::ElideRight, size.width() - 8));
    p.drawText(QRect(4, h - line - 4, size.width() - 8, line + 2), Qt::AlignLeft | Qt::AlignVCenter,
               QObject::tr("runs %1").arg(item.runsStarted));
    return img;
}

QString resumeCountText(const std::vector<ResumeItem>& items) {
    int toContinue = 0, waiting = 0, uncertain = 0;
    for (const auto& i : items) {
        const ResumeMark m = markFor(i.state);
        if (m == ResumeMark::Uncertain) ++uncertain;
        else if (m == ResumeMark::WaitingApproval) ++waiting;
        else ++toContinue;
    }
    QString out = QObject::tr("%1 item(s) are not finished. To continue from the saved records: %2.").arg(static_cast<int>(items.size())).arg(toContinue);
    if (waiting > 0) out += QObject::tr(" Waiting for your approval: %1.").arg(waiting);
    if (uncertain > 0) out += QObject::tr(" Uncertain, never sent again without your decision: %1.").arg(uncertain);
    return out;
}

ResumeChoiceDialog::ResumeChoiceDialog(std::vector<ResumeItem> items, std::optional<QSize> available, QWidget* parent)
    : QDialog(parent), items_(std::move(items)), class_(sizeClassFor(available)) {
    setWindowTitle(tr("Resume this run?"));
    setObjectName(QStringLiteral("resumeChoice"));
    auto* col = new QVBoxLayout(this);
    count_ = new QLabel(resumeCountText(items_), this);
    count_->setWordWrap(true);
    col->addWidget(count_);
    size_ = new QLabel(available && available->width() > 0
                           ? tr("Thumbnails sized for a %1 screen (available %2 x %3 px)")
                                 .arg(sizeClassName(class_))
                                 .arg(available->width())
                                 .arg(available->height())
                           : tr("Thumbnails sized for a %1 screen (available size not known)").arg(sizeClassName(class_)),
                       this);
    col->addWidget(size_);
    auto* area = new QScrollArea(this);
    area->setWidgetResizable(true);
    auto* strip = new QWidget(area);
    auto* row = new QHBoxLayout(strip);
    const QSize ts = thumbnailSize(class_);
    std::set<int> marks;
    for (const auto& i : items_) {
        auto* l = new QLabel(strip);
        l->setPixmap(QPixmap::fromImage(drawThumbnail(i, ts)));
        l->setFixedSize(ts);
        const QString name = QString::fromStdString(i.key);
        l->setToolTip(QString::fromStdString(i.role.empty() ? i.key : i.role + " " + i.key));
        l->setAccessibleName(name + QStringLiteral(": ") + resumeStateText(i.state));
        row->addWidget(l);
        thumbs_.push_back(l);
        marks.insert(static_cast<int>(markFor(i.state)));
    }
    row->addStretch(1);
    area->setWidget(strip);
    area->setMinimumHeight(ts.height() + 24);
    col->addWidget(area);
    for (int m : marks) {  // the legend: exactly the marks drawn, in mark order
        const auto mark = static_cast<ResumeMark>(m);
        auto* l = new QLabel(markText(mark) + QStringLiteral(" - ") + markMeaning(mark), this);
        col->addWidget(l);
        legend_.push_back(l);
    }
    auto* buttons = new QDialogButtonBox(this);
    resume_ = buttons->addButton(tr("Resume"), QDialogButtonBox::AcceptRole);
    notNow_ = buttons->addButton(tr("Not now"), QDialogButtonBox::RejectRole);
    resume_->setAutoDefault(false);
    notNow_->setDefault(true);  // FR-009: Not now is the default
    notNow_->setFocus();
    connect(buttons, &QDialogButtonBox::accepted, this, &QDialog::accept);
    connect(buttons, &QDialogButtonBox::rejected, this, &QDialog::reject);
    col->addWidget(buttons);
}

std::vector<QSize> ResumeChoiceDialog::thumbnailSizes() const {
    std::vector<QSize> out;
    for (auto* l : thumbs_) out.push_back(l->pixmap().size());
    return out;
}

QStringList ResumeChoiceDialog::thumbnailNames() const {
    QStringList out;
    for (auto* l : thumbs_) out << l->accessibleName();
    return out;
}

std::vector<ResumeMark> ResumeChoiceDialog::drawnMarks() const {
    std::vector<ResumeMark> out;
    for (const auto& i : items_) out.push_back(markFor(i.state));
    return out;
}

QStringList ResumeChoiceDialog::legendEntries() const {
    QStringList out;
    for (auto* l : legend_) out << l->text();
    return out;
}

QString ResumeChoiceDialog::sizeClassText() const { return size_->text(); }
QString ResumeChoiceDialog::countText() const { return count_->text(); }

}  // namespace mg::gui
