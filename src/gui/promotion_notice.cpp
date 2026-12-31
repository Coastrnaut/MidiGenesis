// The accept prompt's list of tracks and bars with changed chords (MG-1240). See promotion_notice.h.
#include "promotion_notice.h"

#include <QCoreApplication>
#include <QStringList>

namespace mg::gui {

namespace {
struct PromotionNotice {
    Q_DECLARE_TR_FUNCTIONS(PromotionNotice)
};
}  // namespace

QString interferencePlacesText(const std::vector<ws::HarmonicInterference>& findings) {
    QStringList places;
    for (const auto& f : findings) {
        if (places.size() == kMaxNoticeTracks) break;
        const auto ranges = ws::barRanges(f.bars);
        QStringList bars;
        for (const auto& r : ranges) {
            if (bars.size() == kMaxNoticeBarRanges) break;
            bars << QString::fromStdString(r);
        }
        const auto more = static_cast<int>(ranges.size()) - static_cast<int>(bars.size());
        QString list = bars.join(QStringLiteral(", "));
        if (more > 0) list = PromotionNotice::tr("%1 and %2 more").arg(list).arg(more);
        const QString track = QString::fromStdString(f.trackName);
        // multi-argument arg: a track name that contains "%2" is not filled in again
        places << (f.bars.size() == 1 ? PromotionNotice::tr("%1 (bar %2)") : PromotionNotice::tr("%1 (bars %2)")).arg(track, list);
    }
    QString out = places.join(QStringLiteral("; "));
    const auto left = static_cast<int>(findings.size()) - static_cast<int>(places.size());
    if (left == 1) out += PromotionNotice::tr("; and 1 more track");
    else if (left > 1) out += PromotionNotice::tr("; and %1 more tracks").arg(left);
    return out;
}

namespace {
// "a; b; and 3 more": the first items, the rest counted.
QString shortened(const QStringList& items, const QString& between) {
    const QString shown = QStringList(items.mid(0, kMaxNoticeTracks)).join(between);
    const auto more = static_cast<int>(items.size()) - kMaxNoticeTracks;
    return more > 0 ? PromotionNotice::tr("%1 and %2 more").arg(shown + between.trimmed(), QString::number(more)) : shown;
}
}  // namespace

QString changedSinceDraftText(const ws::ChangedSinceDraft& changed) {
    QStringList lines;
    if (changed.newer) {
        QStringList parts;
        for (const auto& p : changed.newer->parts) parts << QString::fromStdString(ws::describeNotesGone({p}));
        lines << (changed.merge ? PromotionNotice::tr("This merge takes out newer notes of the song: %1. What it brings has none of the changes made to "
                                                      "the song's notes since version %2.")
                                : PromotionNotice::tr("This draft takes out newer notes of the song: %1. It has none of the changes made to the song's notes since version %2."))
                     .arg(shortened(parts, QStringLiteral("; ")), QString::number(changed.newer->sinceVersion));
    }
    if (changed.incomplete) {
        QStringList numbers;
        for (const auto n : changed.unread) numbers << QString::number(n);
        const QString list = numbers.join(QStringLiteral(", "));
        const QString which = numbers.isEmpty()     ? PromotionNotice::tr("An older version of the song cannot be read")
                              : changed.unnumbered  ? (numbers.size() == 1 ? PromotionNotice::tr("Version %1 and an older version of the song cannot be read")
                                                                           : PromotionNotice::tr("Versions %1 and an older version of the song cannot be read"))
                                                         .arg(list)
                              : numbers.size() == 1 ? PromotionNotice::tr("Version %1 of the song cannot be read").arg(list)
                                                    : PromotionNotice::tr("Versions %1 of the song cannot be read").arg(list);
        lines << PromotionNotice::tr("%1, so this comparison is incomplete: newer notes that would go may not be named here.").arg(which);
    }
    if (!changed.chords.empty())
        lines << PromotionNotice::tr("The song's chords have changed since this draft was written; its notes may not fit in: %1.")
                     .arg(interferencePlacesText(changed.chords));
    if (!changed.sections.empty()) {  // MG-4967
        QStringList places;
        for (const auto& place : changed.sections) places << QString::fromStdString(place);
        lines << PromotionNotice::tr("Other sections stand where this draft writes: %1.").arg(shortened(places, QStringLiteral("; ")));
    }
    if (!changed.answer.empty())  // MG-4968: "The answer was made from bar 1 of ..."
        lines << QStringLiteral("T") + QString::fromStdString(changed.answer.substr(1)) + QLatin1Char('.');
    if (!changed.parts.empty()) {
        QStringList parts;
        for (const auto& p : changed.parts) parts << QString::fromStdString(ws::describeStaleParts({p}));
        lines << PromotionNotice::tr("Look at these parts again: %1.").arg(shortened(parts, QStringLiteral("; ")));
    }
    if (!changed.plan.empty()) {
        QStringList names;
        for (const auto& name : changed.plan) names << QString::fromStdString(name);
        lines << PromotionNotice::tr("The song's plan has changed since this draft was written: %1.").arg(shortened(names, QStringLiteral(", ")));
    }
    return lines.join(QLatin1Char('\n'));
}

QString changedSinceDraftBelow(const ws::ChangedSinceDraft& changed) {
    const QString text = changedSinceDraftText(changed);
    return text.isEmpty() ? text : QStringLiteral("\n\n") + text;
}

QString editsSavedForQuestion() {
    return QStringLiteral("\n\n") + PromotionNotice::tr("Your latest edits were saved in the song before this question. If you answer No, they stay there "
                                                                 "and nothing is taken from the draft.");
}
QString savedEditsKept() { return PromotionNotice::tr("Your latest edits stay saved as a version."); }
QString savedEditsStay() { return PromotionNotice::tr("Your latest edits stay saved as a version; nothing else was changed."); }

}  // namespace mg::gui
