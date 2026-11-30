#include "midigenesis/qt/version.h"

#include <QtGlobal>

namespace mg::qt {
QString runtimeQtVersion() { return QString::fromLatin1(qVersion()); }
}  // namespace mg::qt
