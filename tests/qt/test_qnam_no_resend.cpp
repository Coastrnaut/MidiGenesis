// RP-179 (C12-R3) chore: a billable provider POST is never resent by Qt's HTTP/1.1 stack. A loopback server
// (127.0.0.1, ephemeral port, no outbound connection) reads the whole request body and then drops the connection
// without a reply. Exactly one POST may arrive, and the outcome is uncertain (net.uncertain_delivery): sent, may be
// charged, never resent automatically, no switch to another provider. qtResendIsRefusedByOneShotBody makes Qt resend
// a POST deterministically (an answerable 401) with a plain QBuffer as the control, so the suite can see a resend when
// one happens. Every server is 127.0.0.1 on an ephemeral port (no shared ports or files, so no RUN_SERIAL). Protocol
// evidence only, never a real model.
#include "mg_test_main.h"
#include <QAuthenticator>
#include <QBuffer>
#include <QHostAddress>
#include <QNetworkAccessManager>
#include <QNetworkReply>
#include <QNetworkRequest>
#include <QTcpServer>
#include <QTcpSocket>
#include <QTimer>
#include <QtTest>

#include <atomic>
#include <memory>

#include "midigenesis/ai/live_call_guard.h"
#include "midigenesis/ai/budget.h"
#include "midigenesis/ai/resilience.h"
#include "midigenesis/qt/claude.h"
#include "midigenesis/qt/llm.h"

using namespace mg;
using namespace mg::ai;
using namespace mg::qt;

namespace {
// Reads each request in full (headers + Content-Length body) and then closes the connection without answering,
// either gracefully (FIN) or by abort (RST). Counts every request line it sees, complete or not.
class DropAfterBodyServer {
public:
    enum class Drop { Close, Abort, LateClose, LateAbort, MidBody };
    explicit DropAfterBodyServer(Drop drop) : drop_(drop) {
        server.listen(QHostAddress::LocalHost, 0);
        mg::ai::registerPlantedStandInPort(server.serverPort());  // MG-3774: a planted stand-in, not a live model
        QObject::connect(&server, &QTcpServer::newConnection, &server, [this] {
            while (QTcpSocket* s = server.nextPendingConnection()) {
                ++connections;
                auto buf = std::make_shared<QByteArray>();
                QObject::connect(s, &QTcpSocket::disconnected, s, &QObject::deleteLater);
                QObject::connect(s, &QTcpSocket::readyRead, s, [this, s, buf] {
                    const QByteArray got = s->readAll();
                    *buf += got;
                    raw += got;
                    const int hdrEnd = buf->indexOf("\r\n\r\n");
                    if (hdrEnd < 0) return;
                    // While the client is still writing the body: drop after the first part of it arrived.
                    if (drop_ == Drop::MidBody && buf->size() >= hdrEnd + 4 + 65536) {
                        buf->clear();
                        s->abort();
                        return;
                    }
                    int cl = 0;
                    for (const auto& line : buf->left(hdrEnd).split('\n'))
                        if (line.toLower().startsWith("content-length:")) cl = line.mid(15).trimmed().toInt();
                    if (buf->size() < hdrEnd + 4 + cl) return;
                    ++completeRequests;
                    buf->clear();
                    switch (drop_) {
                        case Drop::Close: s->disconnectFromHost(); break;
                        case Drop::Abort: s->abort(); break;
                        // While the client waits for the reply (the body was sent a while ago).
                        case Drop::LateClose: QTimer::singleShot(150, s, [s] { s->disconnectFromHost(); }); break;
                        case Drop::LateAbort: QTimer::singleShot(150, s, [s] { s->abort(); }); break;
                        case Drop::MidBody: break;
                    }
                });
            }
        });
    }
    QString url(const QString& path) const { return QString("http://127.0.0.1:%1%2").arg(server.serverPort()).arg(path); }
    int postLines() const { return static_cast<int>(raw.count("POST /")); }

    QTcpServer server;
    QByteArray raw;  // every byte received on every connection
    int connections = 0;
    int completeRequests = 0;

private:
    Drop drop_;
};

GuardedHttpRequest postTo(const QString& url) {
    GuardedHttpRequest r;
    r.url = url;
    r.network.mode = NetworkMode::LocalOnly;
    r.headers = {{"content-type", "application/json"}};
    r.body = QByteArray(R"({"model":"local-test-model","messages":[{"role":"user","content":"hello"}]})");
    r.timeoutMs = 5000;
    return r;
}

LlmEndpointConfig localFor(const QString& baseUrl) {
    LlmEndpointConfig c;
    c.baseUrl = baseUrl;
    c.model = "local-test-model";
    c.timeoutMs = 5000;
    c.maxTokens = 64;
    c.network.mode = NetworkMode::LocalOnly;
    return c;
}

ClaudeConfig claudeFor(const QString& baseUrl) {
    ClaudeConfig c;
    c.baseUrl = baseUrl;
    c.model = "claude-test-model";
    c.timeoutMs = 5000;
    c.network.mode = NetworkMode::LocalOnly;
    c.credential = [] { return std::optional<QString>(QStringLiteral("test-key-not-real-0000")); };
    c.consent = [] { return true; };
    return c;
}

StructuredRequest req() {
    StructuredRequest r;
    r.model = "local-test-model";
    r.turns = {{"user", "hello"}};
    r.maxTokens = 64;
    return r;
}

// Any resend Qt might schedule after the reply finished would arrive within this window.
void settle() { QTest::qWait(500); }
}  // namespace

class TestQnamNoResend : public QObject {
    Q_OBJECT
private slots:
    void closeAfterBodyIsNotResent_data();
    void closeAfterBodyIsNotResent();
    void dropWhileWritingIsNotResent();
    void providerReportsUncertainOutcome();
    void claudeReportsUncertainOutcome();
    void refusedConnectionIsNotUncertain();
    void completedExchangeStillWorks();
    void oneShotBodyContract();
    void qtResendIsRefusedByOneShotBody_data();
    void qtResendIsRefusedByOneShotBody();
};

void TestQnamNoResend::closeAfterBodyIsNotResent_data() {
    QTest::addColumn<int>("drop");
    QTest::newRow("graceful-close") << static_cast<int>(DropAfterBodyServer::Drop::Close);
    QTest::newRow("abort") << static_cast<int>(DropAfterBodyServer::Drop::Abort);
    QTest::newRow("late-close") << static_cast<int>(DropAfterBodyServer::Drop::LateClose);
    QTest::newRow("late-abort") << static_cast<int>(DropAfterBodyServer::Drop::LateAbort);
}

void TestQnamNoResend::closeAfterBodyIsNotResent() {
    QFETCH(int, drop);
    DropAfterBodyServer srv(static_cast<DropAfterBodyServer::Drop>(drop));
    std::atomic<bool> cancel{false};
    const auto res = guardedPostJson(postTo(srv.url("/v1/chat/completions")), cancel);
    settle();
    QVERIFY(res.decision.allowed);
    QCOMPARE(srv.completeRequests, 1);
    QCOMPARE(srv.postLines(), 1);  // no second request line, complete or partial, on any connection
    QCOMPARE(res.status, 0);
    QVERIFY(res.networkError);
    QVERIFY(res.uploadComplete);
    const auto f = transportFailure(res);
    QVERIFY(f.has_value());
    QCOMPARE(f->kind, FailureKind::Network);
    QCOMPARE(f->code, std::string("net.uncertain_delivery"));
    QVERIFY2(f->message.find("not resent") != std::string::npos, f->message.c_str());
    QVERIFY(!failedBeforeSending(*f));   // recorded as sent (MG-832 unknown-outcome path)
    QVERIFY(!isAutoResendable(f->kind)); // never resent automatically
}

void TestQnamNoResend::dropWhileWritingIsNotResent() {
    // A large body: the server drops the connection after the first 64 KiB, while Qt is still writing. Qt's HTTP/1.1
    // channel would reconnect and write the POST again; the one-shot body makes it give up instead.
    DropAfterBodyServer srv(DropAfterBodyServer::Drop::MidBody);
    GuardedHttpRequest hr = postTo(srv.url("/v1/chat/completions"));
    hr.body = QByteArray(R"({"pad":")") + QByteArray(8 * 1024 * 1024, 'x') + QByteArray(R"("})");
    std::atomic<bool> cancel{false};
    const auto res = guardedPostJson(hr, cancel);
    settle();
    QCOMPARE(srv.postLines(), 1);
    QCOMPARE(srv.completeRequests, 0);
    QVERIFY(res.networkError);
    const auto f = transportFailure(res);
    QVERIFY(f.has_value());
    QCOMPARE(f->kind, FailureKind::Network);
    QVERIFY(!failedBeforeSending(*f));
}

void TestQnamNoResend::providerReportsUncertainOutcome() {
    DropAfterBodyServer srv(DropAfterBodyServer::Drop::Close);
    OpenAiCompatibleProvider local(localFor(srv.url("/v1")));
    BudgetedProvider b(local, {}, {});
    const auto r = b.send(req());
    settle();
    QVERIFY(!r.ok);
    QCOMPARE(r.failure.code, std::string("net.uncertain_delivery"));
    QCOMPARE(srv.postLines(), 1);
    QCOMPARE(b.ledger().totals().attempts, 1);     // no retry by the budget layer
    QCOMPARE(b.ledger().totals().requestsSent, 1); // sent, outcome unknown (worst case charged)
    QVERIFY(b.ledger().attempts().back().sent);
}

void TestQnamNoResend::claudeReportsUncertainOutcome() {
    DropAfterBodyServer srv(DropAfterBodyServer::Drop::Close);
    ClaudeMessagesProvider claude(claudeFor(QString("http://127.0.0.1:%1").arg(srv.server.serverPort())));
    BudgetedProvider b(claude, {}, {});
    const auto r = b.send(req());
    settle();
    QVERIFY(!r.ok);
    QCOMPARE(r.failure.code, std::string("net.uncertain_delivery"));
    QCOMPARE(srv.postLines(), 1);
    QCOMPARE(b.ledger().totals().attempts, 1);
    QCOMPARE(b.ledger().totals().requestsSent, 1);
}

void TestQnamNoResend::refusedConnectionIsNotUncertain() {
    quint16 port = 0;
    {
        QTcpServer probe;
        QVERIFY(probe.listen(QHostAddress::LocalHost, 0));
        mg::ai::registerPlantedStandInPort(probe.serverPort());  // MG-3774: a planted stand-in, not a live model
        port = probe.serverPort();
    }  // closed: nothing listens on the port any more
    std::atomic<bool> cancel{false};
    const auto res = guardedPostJson(postTo(QString("http://127.0.0.1:%1/v1/chat/completions").arg(port)), cancel);
    QVERIFY(res.networkError);
    QVERIFY(!res.uploadComplete);
    const auto f = transportFailure(res);
    QVERIFY(f.has_value());
    QCOMPARE(f->code, std::string("net.unreachable"));
}

void TestQnamNoResend::completedExchangeStillWorks() {
    // A server that answers normally: the one-shot body changes nothing for a completed exchange.
    QTcpServer server;
    QVERIFY(server.listen(QHostAddress::LocalHost, 0));
    mg::ai::registerPlantedStandInPort(server.serverPort());  // MG-3774: a planted stand-in, not a live model
    int posts = 0;
    QObject::connect(&server, &QTcpServer::newConnection, &server, [&] {
        while (QTcpSocket* s = server.nextPendingConnection()) {
            auto buf = std::make_shared<QByteArray>();
            QObject::connect(s, &QTcpSocket::disconnected, s, &QObject::deleteLater);
            QObject::connect(s, &QTcpSocket::readyRead, s, [s, buf, &posts] {
                *buf += s->readAll();
                const int hdrEnd = buf->indexOf("\r\n\r\n");
                if (hdrEnd < 0) return;
                int cl = 0;
                for (const auto& line : buf->left(hdrEnd).split('\n'))
                    if (line.toLower().startsWith("content-length:")) cl = line.mid(15).trimmed().toInt();
                if (buf->size() < hdrEnd + 4 + cl) return;
                ++posts;
                const QByteArray body = R"({"ok":true})";
                s->write("HTTP/1.1 200 OK\r\nContent-Type: application/json\r\nContent-Length: " + QByteArray::number(body.size()) +
                         "\r\nConnection: close\r\n\r\n" + body);
                s->disconnectFromHost();
            });
        }
    });
    std::atomic<bool> cancel{false};
    const auto res = guardedPostJson(postTo(QString("http://127.0.0.1:%1/v1/chat/completions").arg(server.serverPort())), cancel);
    QCOMPARE(res.status, 200);
    QVERIFY(!res.networkError);
    QVERIFY(res.uploadComplete);
    QCOMPARE(res.body, QByteArray(R"({"ok":true})"));
    QVERIFY(!transportFailure(res).has_value());
    QCOMPARE(posts, 1);
}

void TestQnamNoResend::oneShotBodyContract() {
    std::unique_ptr<QIODevice> d(newOneShotUploadBody("abcdef"));
    QVERIFY(d->isOpen());
    QVERIFY(d->isReadable());
    QVERIFY(!d->isSequential());  // random access: QNAM uses it directly instead of buffering a resettable copy
    QVERIFY(!qobject_cast<QBuffer*>(d.get()));  // Qt would read a QBuffer's byte array directly and rewind it itself
    QCOMPARE(d->size(), 6);
    QVERIFY(d->reset());          // nothing read yet: rewinding is harmless
    QCOMPARE(d->read(2), QByteArray("ab"));
    QVERIFY(!d->reset());         // a byte left: never rewound again
    QVERIFY(!d->seek(0));
    QVERIFY(d->seek(4));          // forward is fine
    QCOMPARE(d->readAll(), QByteArray("ef"));
    QVERIFY(!d->reset());
}

void TestQnamNoResend::qtResendIsRefusedByOneShotBody_data() {
    QTest::addColumn<bool>("oneShot");
    QTest::newRow("control-qbuffer") << false;
    QTest::newRow("one-shot") << true;
}

// Discriminating check of the mechanism against Qt itself: Qt resends a POST on its own after a 401 challenge when
// credentials are available (QHttpNetworkConnectionChannel::handleStatus -> resetUploadData -> reset() on the upload
// device, the same rewind its reconnect path uses in _q_startNextRequest). With a plain QBuffer (the device Qt makes
// for post(request, QByteArray)) the POST arrives twice; with the one-shot body it arrives once and the reply ends
// with ContentReSendError. Test-only QNAM on 127.0.0.1; the product never answers authentication challenges.
void TestQnamNoResend::qtResendIsRefusedByOneShotBody() {
    QFETCH(bool, oneShot);
    QTcpServer server;
    QVERIFY(server.listen(QHostAddress::LocalHost, 0));
    mg::ai::registerPlantedStandInPort(server.serverPort());  // MG-3774: a planted stand-in, not a live model
    QByteArray raw;
    QObject::connect(&server, &QTcpServer::newConnection, &server, [&] {
        while (QTcpSocket* s = server.nextPendingConnection()) {
            auto buf = std::make_shared<QByteArray>();
            QObject::connect(s, &QTcpSocket::disconnected, s, &QObject::deleteLater);
            QObject::connect(s, &QTcpSocket::readyRead, s, [s, buf, &raw] {
                const QByteArray got = s->readAll();
                *buf += got;
                raw += got;
                for (;;) {
                    const int hdrEnd = buf->indexOf("\r\n\r\n");
                    if (hdrEnd < 0) return;
                    int cl = 0;
                    bool authorized = false;
                    for (const auto& line : buf->left(hdrEnd).split('\n')) {
                        if (line.toLower().startsWith("content-length:")) cl = line.mid(15).trimmed().toInt();
                        if (line.toLower().startsWith("authorization:")) authorized = true;
                    }
                    if (buf->size() < hdrEnd + 4 + cl) return;
                    buf->remove(0, hdrEnd + 4 + cl);
                    const QByteArray body = authorized ? QByteArray(R"({"ok":true})") : QByteArray(R"({"error":"auth"})");
                    const QByteArray head = authorized ? QByteArray("HTTP/1.1 200 OK\r\n")
                                                       : QByteArray("HTTP/1.1 401 Unauthorized\r\nWWW-Authenticate: Basic realm=\"t\"\r\n");
                    s->write(head + "Content-Type: application/json\r\nContent-Length: " + QByteArray::number(body.size()) + "\r\n\r\n" + body);
                }
            });
        }
    });
    QNetworkAccessManager nam;
    QObject::connect(&nam, &QNetworkAccessManager::authenticationRequired, &nam, [](QNetworkReply*, QAuthenticator* a) {
        a->setUser(QStringLiteral("test"));
        a->setPassword(QStringLiteral("not-a-secret"));
    });
    QNetworkRequest nreq(QUrl(QString("http://127.0.0.1:%1/v1/chat/completions").arg(server.serverPort())));
    nreq.setHeader(QNetworkRequest::ContentTypeHeader, QByteArray("application/json"));
    const QByteArray payload = R"({"model":"local-test-model"})";
    QIODevice* body = oneShot ? newOneShotUploadBody(payload) : static_cast<QIODevice*>(new QBuffer);
    if (!oneShot) {
        static_cast<QBuffer*>(body)->setData(payload);
        body->open(QIODevice::ReadOnly);
    }
    QNetworkReply* reply = nam.post(nreq, body);
    body->setParent(reply);
    QSignalSpy finished(reply, &QNetworkReply::finished);
    QVERIFY(finished.wait(5000));
    settle();
    const int posts = static_cast<int>(raw.count("POST /"));
    if (oneShot) {
        QCOMPARE(posts, 1);
        QCOMPARE(reply->error(), QNetworkReply::ContentReSendError);
    } else {
        QCOMPARE(posts, 2);  // Qt resent the POST by itself: the control shows the test can see a resend
        QCOMPARE(reply->error(), QNetworkReply::NoError);
    }
}

MG_QTEST_GUILESS_MAIN(test_qnam_no_resend, TestQnamNoResend)
#include "test_qnam_no_resend.moc"
