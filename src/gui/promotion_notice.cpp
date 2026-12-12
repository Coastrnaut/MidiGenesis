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

}  // namespace mg::gui
