#pragma once
// Reusable loopback HTTP mock for provider tests (MG-167+). Listens on 127.0.0.1 (and ::1 on request) only, never on a public
// interface; answers each complete request with the configured status, headers and body. No Q_OBJECT (lambdas
// only), so it can be included from any test without extra moc processing. Protocol tests only: a reply from
// this server is never a real model result.
#include <QByteArray>
#include <QHostAddress>
#include <QList>
#include <QObject>
#include <QString>
#include <QTcpServer>
#include <QTcpSocket>
#include <QTimer>
#include <functional>
#include <memory>

#include "midigenesis/ai/live_call_guard.h"

namespace mgtest {

class MockHttpServer : public QObject {
public:
    // MG-176: optional scripted replies, consumed one per complete request; when empty the fixed reply below
    // (status/reason/body/extraHeaders) is used, so existing tests are unaffected.
    struct Reply {
        int status = 200;
        QByteArray reason = "OK";
        QByteArray body;
        QByteArray extraHeaders;
    };
    QList<Reply> script;
    QByteArray body;
    int status = 200;
    QByteArray reason = "OK";
    QByteArray contentType = "application/json";
    bool silent = false;        // accept but never answer (timeout tests)
    QByteArray extraHeaders;    // e.g. "retry-after: 2\r\n" or a Location header
    QByteArray lastRequest;     // raw bytes of the most recent request (headers + body)
    QList<QByteArray> requests; // every complete request
    QList<QByteArray> bodies;   // MG-174: response queue, one per request (then `body`) for multi-turn exchanges
    int connections = 0;
    // MG-175 streaming: when non-empty, the response is sent without Content-Length as these pieces, each
    // chunkIntervalMs after the previous one; the connection then closes unless holdOpenAfterChunks.
    QList<QByteArray> chunks;
    int chunkIntervalMs = 0;
    bool holdOpenAfterChunks = false;
    int chunksWritten = 0;
    // MG-1357: wait this long after a complete request before writing any byte of the reply (fixed replies only); 0
    // answers at once, as before.
    int firstByteDelayMs = 0;
    QTcpServer server;

    MockHttpServer() {
        server.listen(QHostAddress::LocalHost, 0);
        // MG-3774: this loopback server is a planted stand-in, not a live model; with MG_NO_LIVE_CALLS=1 the transport
        // reaches it (and child processes started afterwards inherit the registration).
        mg::ai::registerPlantedStandInPort(server.serverPort());
        connect(&server, &QTcpServer::newConnection, this, [this] { accept(server); });
    }
    // MG-2876 (macOS CI): also listen on the IPv6 loopback ::1 at the same port, for tests whose base URL names the host
    // "localhost": Qt connects by that name and may try ::1 first (macOS), which is refused when only 127.0.0.1 listens.
    // Both listeners share one request log and script. Returns false when ::1 cannot be bound (an IPv4-only machine).
    bool listenAlsoOnIpv6Loopback() {
        if (server6.isListening()) return true;
        if (!server6.listen(QHostAddress::LocalHostIPv6, server.serverPort())) return false;
        connect(&server6, &QTcpServer::newConnection, this, [this] { accept(server6); });
        return true;
    }
    bool listensOnIpv6Loopback() const { return server6.isListening(); }

private:
    QTcpServer server6;  // optional second listener (listenAlsoOnIpv6Loopback)
    void accept(QTcpServer& from) {
        {
            while (auto* s = from.nextPendingConnection()) {
                ++connections;
                auto* buf = new QByteArray();
                connect(s, &QObject::destroyed, this, [buf] { delete buf; });
                connect(s, &QTcpSocket::disconnected, s, &QObject::deleteLater);
                connect(s, &QTcpSocket::readyRead, this, [this, s, buf] {
                    *buf += s->readAll();
                    const int hdrEnd = buf->indexOf("\r\n\r\n");
                    if (hdrEnd < 0) return;
                    int cl = 0;
                    for (const auto& line : buf->left(hdrEnd).split('\n'))
                        if (line.toLower().startsWith("content-length:")) cl = line.mid(15).trimmed().toInt();
                    if (buf->size() < hdrEnd + 4 + cl) return;
                    lastRequest = *buf;
                    requests.append(*buf);
                    if (silent) return;
                    if (!chunks.isEmpty()) {
                        s->write("HTTP/1.1 " + QByteArray::number(status) + " " + reason + "\r\nContent-Type: text/event-stream\r\n" +
                                 extraHeaders + "Connection: close\r\n\r\n");
                        s->flush();
                        // Pieces are sent strictly in order: each one schedules the next (independent timers with
                        // nearby deadlines may fire out of order on coarse system timers).
                        auto next = std::make_shared<std::function<void(int)>>();
                        const QList<QByteArray> pieces = chunks;
                        const int interval = chunkIntervalMs;
                        const bool hold = holdOpenAfterChunks;
                        *next = [this, s, pieces, interval, hold, next](int i) {
                            if (i >= pieces.size()) {
                                if (!hold) s->disconnectFromHost();
                                return;
                            }
                            s->write(pieces[i]);
                            s->flush();
                            ++chunksWritten;
                            QTimer::singleShot(interval, Qt::PreciseTimer, s, [next, i] { (*next)(i + 1); });
                        };
                        QTimer::singleShot(interval, Qt::PreciseTimer, s, [next] { (*next)(0); });
                        return;
                    }
                    // MG-176 scripted replies win; otherwise the MG-174 body queue, then the fixed reply.
                    Reply r{status, reason, bodies.isEmpty() ? body : bodies.takeFirst(), extraHeaders};
                    if (!script.isEmpty()) r = script.takeFirst();
                    const QByteArray resp = "HTTP/1.1 " + QByteArray::number(r.status) + " " + r.reason + "\r\nContent-Type: " + contentType +
                                            "\r\nContent-Length: " + QByteArray::number(r.body.size()) + "\r\n" + r.extraHeaders +
                                            "Connection: close\r\n\r\n" + r.body;
                    if (firstByteDelayMs > 0) {  // MG-1357
                        QTimer::singleShot(firstByteDelayMs, Qt::PreciseTimer, s, [s, resp] {
                            s->write(resp);
                            s->disconnectFromHost();
                        });
                        return;
                    }
                    s->write(resp);
                    s->disconnectFromHost();
                });
            }
        }
    }

public:
    quint16 port() const { return server.serverPort(); }
    QString url(const QString& path = "/v1") const { return QString("http://127.0.0.1:%1%2").arg(port()).arg(path); }
    // Body of the most recent request (after the blank line).
    QByteArray lastBody() const {
        const int i = lastRequest.indexOf("\r\n\r\n");
        return i < 0 ? QByteArray() : lastRequest.mid(i + 4);
    }
    // Value of a request header in the most recent request (case-insensitive name), empty if absent.
    QByteArray lastHeader(const QByteArray& name) const {
        const int i = lastRequest.indexOf("\r\n\r\n");
        for (const auto& line : lastRequest.left(i < 0 ? lastRequest.size() : i).split('\n')) {
            const int c = line.indexOf(':');
            if (c > 0 && line.left(c).trimmed().toLower() == name.toLower()) return line.mid(c + 1).trimmed();
        }
        return {};
    }
};

// The value of a raw request's Host header. Header names are case-insensitive (RFC 9110) and their spelling differs
// between Qt versions (checks for "Host: 127.0.0.1:" passed with Qt 6.11 and failed on the hosted CI's Qt 6.8.3), so
// tests read the header by name instead of searching for the literal text "Host: ".
inline QByteArray hostHeader(const QByteArray& raw) {
    for (const QByteArray& line : raw.split('\n')) {
        const int colon = line.indexOf(':');
        if (colon > 0 && line.left(colon).trimmed().toLower() == "host") return line.mid(colon + 1).trimmed();
        if (line.trimmed().isEmpty()) break;  // end of the header block
    }
    return {};
}

}  // namespace mgtest
