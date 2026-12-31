#pragma once
#include <QObject>
#include <QString>

namespace mg::gui {

// MG-4362: a lock that refuses a plan, and whether the person can release it. Region locks that cannot be read are not unlocked but
// removed in the Region locks panel, or left behind by going back to an earlier version.
struct LockInTheWay {
    QString why;           // empty: nothing is in the way
    bool readable = true;  // false: the region locks stored in the song cannot be read
    bool isEmpty() const { return why.isEmpty(); }
    // What the person can do when the locks cannot be read; `then` ends the sentence ("ask again").
    static QString wayOut(const QString& then) {
        return QObject::tr("Remove them in the Region locks panel, or go back to a version whose locks can be read, then %1.").arg(then);
    }
};

}  // namespace mg::gui
