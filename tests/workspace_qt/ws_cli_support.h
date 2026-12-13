#pragma once
// Shared by the tests that drive midigenesis_ws in this process (mg::wscli::run) on real folders.
#include <QByteArray>
#include <QFile>
#include <QString>

#include <sstream>
#include <string>
#include <vector>

#include "midigenesis/core/json.h"
#include "ws_cli.h"

namespace wstest {

inline std::string u8(const QString& s) { return s.toUtf8().toStdString(); }

struct Out {
    int code = -1;
    std::string out, err;
    mg::Json json() const {
        auto j = mg::Json::parse(out);
        return j.ok() ? j.value() : mg::Json();
    }
};

inline Out runCli(const std::vector<std::string>& args) {
    std::ostringstream o, e;
    std::istringstream in;
    Out r;
    r.code = mg::wscli::run(args, o, e, in);
    r.out = o.str();
    r.err = e.str();
    return r;
}

// Every byte of a file; empty when it cannot be read.
inline QByteArray bytesOf(const QString& path) {
    QFile f(path);
    return f.open(QIODevice::ReadOnly) ? f.readAll() : QByteArray();
}

inline bool writeBytes(const QString& path, const QByteArray& bytes) {
    QFile f(path);
    return f.open(QIODevice::WriteOnly | QIODevice::Truncate) && f.write(bytes) == bytes.size();
}

}  // namespace wstest
