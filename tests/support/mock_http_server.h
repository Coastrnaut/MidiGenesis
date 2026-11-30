#pragma once
// Reusable loopback HTTP mock for provider tests (MG-167+). Listens on 127.0.0.1 only, never on a public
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
    int connections = 0;
    QTcpServer server;

    MockHttpServer() {
        server.listen(QHostAddress::LocalHost, 0);
        connect(&server, &QTcpServer::newConnection, this, [this] {
            while (auto* s = server.nextPendingConnection()) {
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
                    Reply r{status, reason, body, extraHeaders};
                    if (!script.isEmpty()) r = script.takeFirst();
                    const QByteArray resp = "HTTP/1.1 " + QByteArray::number(r.status) + " " + r.reason + "\r\nContent-Type: " + contentType +
                                            "\r\nContent-Length: " + QByteArray::number(r.body.size()) + "\r\n" + r.extraHeaders +
                                            "Connection: close\r\n\r\n" + r.body;
                    s->write(resp);
                    s->disconnectFromHost();
                });
            }
        });
    }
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

}  // namespace mgtest
