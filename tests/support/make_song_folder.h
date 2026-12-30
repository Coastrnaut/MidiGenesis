// A new, empty song in the folder `dir`, made as New Song makes it. Opening never makes one (MG-4856), so a test that opens
// a song folder it hasn't filled yet calls this first.
#pragma once
#include <QString>

#include "document.h"

namespace mgtest {
inline bool newSongFolder(const QString& dir, const QString& title = QStringLiteral("Untitled")) {
    mg::gui::StudioDocument doc;
    return doc.attachWorkspace(dir, title).ok() && doc.shutdown().ok();
}
}  // namespace mgtest
