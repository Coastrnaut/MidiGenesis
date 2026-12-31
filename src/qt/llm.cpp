// MG-062 loopback OpenAI-compatible client, MG-063 model profiles, MG-167 provider contract, MG-168 guarded transport.
#include "midigenesis/qt/llm.h"

#include "midigenesis/ai/budget.h"
#include "midigenesis/ai/grammar_decoding.h"
#include "midigenesis/ai/live_call_guard.h"
#include "midigenesis/core/jobs.h"
#include "midigenesis/ai/resilience.h"
#include "midigenesis/core/project.h"  // MG-1369: sha256Hex
#include "midigenesis/ai/toolloop.h"  // MG-1954: toolArgumentsFailure
#include "midigenesis/qt/credentials.h"
#include "midigenesis/qt/transport_counters.h"

#include <QDateTime>
#include <QElapsedTimer>
#include <QEventLoop>
#include <QHostAddress>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QNetworkAccessManager>
#include <QNetworkProxy>
#include <QNetworkReply>
#include <QNetworkRequest>
#include <QTcpSocket>
#include <QTimer>

#include <algorithm>
#include <chrono>
#include <cstring>
#if QT_CONFIG(ssl)
#include <QSslConfiguration>
#include <QSslSocket>
#endif

namespace mg::qt {

Result<QUrl> validateLoopbackUrl(const QString& url) {
    NetworkSettings local;
    local.mode = NetworkMode::LocalOnly;
    auto d = evaluateEndpoint(url, local);
    if (!d.allowed) return Result<QUrl>::fail(d.code.toStdString(), d.code.toStdString() + ": " + d.reason.toStdString());
    return d.url;
}

#if QT_CONFIG(ssl)
// MG-170: TLS settings for every HTTPS provider request: peer verification on, TLS 1.2 or later.
QSslConfiguration providerTlsConfiguration() {
    QSslConfiguration c = QSslConfiguration::defaultConfiguration();
    c.setPeerVerifyMode(QSslSocket::VerifyPeer);
    c.setProtocol(QSsl::TlsV1_2OrLater);
    return c;
}
#endif

namespace {
// RP-179 (C12-R3): a request body Qt can read only once, so a billable POST is never written twice.
// Qt's HTTP/1.1 channel may resend the current request by itself when the connection drops while it writes the
// request or waits for the reply (QHttpNetworkConnectionChannel::_q_error, RemoteHostClosedError, up to 3
// reconnect attempts, no check of the method), on a fresh connection too, and after a 401/407 challenge it can answer.
// There is no QNetworkRequest attribute that turns this off. Before every resend Qt rewinds the upload device
// (QHttpNetworkConnectionChannel::resetUploadData, called from QHttpNetworkConnectionPrivate::_q_startNextRequest and
// handleStatus; forwarded to this device through QNetworkReplyHttpImpl::resetUploadDataSlot and
// QNonContiguousByteDeviceIoDeviceImpl::reset -> QIODevice::reset()). When the rewind fails Qt finishes the reply
// with QNetworkReply::ContentReSendError ("the request needed to be sent again, but this failed") instead of resending.
// So once any byte was read, reset() and backward seeks fail. A plain QIODevice, not a QBuffer: Qt reads a QBuffer's
// byte array directly (QNonContiguousByteDeviceFactory special case) and would rewind it itself. Random access (not
// sequential), so QNAM does not buffer a copy. Checked against qtbase 6.8.3 (CI) and 6.11.1 (local).
class OneShotBody final : public QIODevice {
public:
    explicit OneShotBody(const QByteArray& data) : data_(data) { open(QIODevice::ReadOnly | QIODevice::Unbuffered); }
    bool isSequential() const override { return false; }
    qint64 size() const override { return data_.size(); }
    bool reset() override { return !started_ && QIODevice::reset(); }
    bool seek(qint64 to) override { return (!started_ || to >= pos()) && QIODevice::seek(to); }

protected:
    qint64 readData(char* out, qint64 maxSize) override {
        const qint64 at = pos();
        const qint64 n = std::min<qint64>(maxSize, data_.size() - at);
        if (n <= 0) return 0;
        std::memcpy(out, data_.constData() + at, static_cast<size_t>(n));
        started_ = true;
        return n;
    }
    qint64 writeData(const char*, qint64) override { return -1; }

private:
    QByteArray data_;
    bool started_ = false;
};
}  // namespace

QIODevice* newOneShotUploadBody(const QByteArray& body, QObject* parent) {
    auto* d = new OneShotBody(body);
    d->setParent(parent);
    return d;
}

namespace {
// MAC-TEST-038: an HTTP/1.1 response read from one plain connection. complete: the whole body is there (by
// Content-Length, the last chunk, or the end of a close-delimited body at EOF); bad: not a valid response.
struct PlainHttpResponse {
    bool headersDone = false, complete = false, bad = false;
    int status = 0;
    std::map<QByteArray, QByteArray> headers;
    QByteArray body;
};

PlainHttpResponse parsePlainHttpResponse(const QByteArray& raw, bool atEof) {
    PlainHttpResponse p;
    qsizetype start = 0;
    for (;;) {
        const qsizetype end = raw.indexOf("\r\n\r\n", start);
        if (end < 0) {
            p.bad = atEof;
            return p;
        }
        const QList<QByteArray> lines = raw.mid(start, end - start).split('\n');
        const QList<QByteArray> parts = lines.value(0).trimmed().split(' ');
        bool ok = false;
        const int st = parts.size() >= 2 && parts[0].startsWith("HTTP/1.") ? parts[1].toInt(&ok) : 0;
        if (!ok || st < 100 || st > 999) {
            p.bad = true;
            return p;
        }
        start = end + 4;
        if (st < 200) continue;  // interim 1xx response: the final one follows
        p.status = st;
        p.headersDone = true;
        for (qsizetype i = 1; i < lines.size(); ++i) {
            const QByteArray l = lines[i].trimmed();
            const qsizetype c = l.indexOf(':');
            if (c > 0) p.headers[l.left(c).trimmed().toLower()] = l.mid(c + 1).trimmed();
        }
        break;
    }
    const QByteArray rest = raw.mid(start);
    const auto header = [&](const char* n) {
        const auto it = p.headers.find(n);
        return it == p.headers.end() ? QByteArray() : it->second;
    };
    if (p.status == 204 || p.status == 304) {
        p.complete = true;
        return p;
    }
    if (header("transfer-encoding").toLower().contains("chunked")) {
        QByteArray body;
        qsizetype at = 0;
        for (;;) {
            const qsizetype le = rest.indexOf("\r\n", at);
            if (le < 0) {
                p.bad = atEof;
                return p;
            }
            QByteArray field = rest.mid(at, le - at);
            if (const qsizetype semi = field.indexOf(';'); semi >= 0) field.truncate(semi);
            bool ok = false;
            const qint64 n = field.trimmed().toLongLong(&ok, 16);
            if (!ok || n < 0) {
                p.bad = true;
                return p;
            }
            if (n == 0) {  // last chunk; trailers are ignored
                p.body = body;
                p.complete = true;
                return p;
            }
            if (rest.size() < le + 2 + n + 2) {
                p.bad = atEof;
                return p;
            }
            body += rest.mid(le + 2, n);
            at = le + 2 + n + 2;
        }
    }
    if (const QByteArray cl = header("content-length"); !cl.isEmpty()) {
        bool ok = false;
        const qint64 n = cl.toLongLong(&ok);
        if (!ok || n < 0) {
            p.bad = true;
        } else if (rest.size() >= n) {
            p.body = rest.left(n);
            p.complete = true;
        } else {
            p.bad = atEof;  // the connection closed before the whole body arrived
        }
        return p;
    }
    p.body = rest;
    p.complete = atEof;
    return p;
}

// MAC-TEST-038: the GET of a plain-http (local) endpoint, e.g. GET /v1/models, over exactly one TCP connection
// attempt. QNetworkAccessManager resends an idempotent GET by itself (QHttpNetworkConnectionChannel, up to 3
// reconnects after the connection drops; measured on Qt 6.11.1: 3 connections for one GET to a server that accepts
// and closes), there is no request attribute that turns this off, and on Qt 6.8.3 (macos-ci) a GET to a refused
// loopback port waited the whole limit (FailureKind::Timeout) while a POST failed at once. Here a refused or dropped
// connection ends the request at its first socket error: never retried, never resent, no proxy, no other address
// than the one the policy admitted. HTTPS stays on QNetworkAccessManager (certificate checks, MG-170); the networking
// policy, resolved-address checks, timeout, cancellation and size bound are the same as for every other request.
// MG-4227: while a call runs, the person's current settings are read again about every 250 ms (not more often: each
// read opens the settings afresh). A refusal ends the call that is already running, the local ones included.
class LiveNetworkWatch {
public:
    explicit LiveNetworkWatch(const GuardedHttpRequest& r) : r_(r) { since_.start(); }
    // True when the call must end now. cancelAsked: this program cancelled it. Offline chosen in this window does that too, so
    // the current settings are read at once: when they refuse the call, the person reads that refusal and not only "cancelled".
    // An answer that is complete by then is kept (FR-010): it is paid for.
    bool ends(GuardedHttpResult& out, bool cancelAsked, bool complete) {
        if (!cancelAsked) return !complete && since_.elapsed() >= 250 && refused(out);
        GuardedHttpResult now;
        if (!refused(now)) {
            out.cancelled = true;
            return true;
        }
        if (complete) return false;
        out.liveRefusal = now.liveRefusal;
        return true;
    }

private:
    bool refused(GuardedHttpResult& out) {
        if (!r_.liveNetwork) return false;
        since_.restart();
        const PolicyDecision d = evaluateAtSendTime(r_.url, r_.network, r_.liveNetwork);
        if (d.allowed) return false;
        out.liveRefusal = d;
        return true;
    }
    const GuardedHttpRequest& r_;
    QElapsedTimer since_;
};

// MG-1357: the timing figures in order, never past the total: connectMs <= firstByteMs <= elapsedMs.
void clampTransportTiming(GuardedHttpResult& out) {
    if (out.firstByteMs && *out.firstByteMs > out.elapsedMs) out.firstByteMs = out.elapsedMs;
    if (out.connectMs && *out.connectMs > out.elapsedMs) out.connectMs = out.elapsedMs;
    if (out.connectMs && out.firstByteMs && *out.connectMs > *out.firstByteMs) out.connectMs = out.firstByteMs;
    if (!out.connectMs && out.firstByteMs) out.connectMs = out.firstByteMs;  // an answer means the connection was there
}

void plainHttpGet(const GuardedHttpRequest& r, const std::atomic<bool>& cancel, GuardedHttpResult& out) {
    const QUrl& url = out.decision.url;
    QByteArray target = url.path(QUrl::FullyEncoded).toUtf8();
    if (target.isEmpty()) target = "/";
    if (url.hasQuery()) target += "?" + url.query(QUrl::FullyEncoded).toUtf8();
    const QByteArray host = url.host(QUrl::FullyEncoded).toUtf8();
    QByteArray request = "GET " + target + " HTTP/1.1\r\nHost: " + (host.contains(':') ? "[" + host + "]" : host) +
                         (url.port() >= 0 ? ":" + QByteArray::number(url.port()) : QByteArray()) +
                         "\r\nAccept: application/json\r\nConnection: close\r\n";
    for (const auto& [name, value] : r.headers) request += name + ": " + value + "\r\n";
    request += "\r\n";

    QTcpSocket socket;
    socket.setProxy(QNetworkProxy::NoProxy);  // the admitted endpoint itself, never a proxy
    out.withoutProxy = socket.proxy().type() == QNetworkProxy::NoProxy;
    QByteArray raw;
    PlainHttpResponse parsed;
    bool done = false, eof = false;
    QEventLoop loop;
    const auto stop = [&] {
        done = true;
        loop.quit();
    };
    QTimer deadline, poll, idle;
    deadline.setSingleShot(true);
    idle.setSingleShot(true);
    QObject::connect(&deadline, &QTimer::timeout, &loop, [&] { out.timedOut = true; stop(); });
    QObject::connect(&idle, &QTimer::timeout, &loop, [&] { out.timedOut = out.idleTimedOut = true; stop(); });
    LiveNetworkWatch live(r);  // MG-4227
    QObject::connect(&poll, &QTimer::timeout, &loop, [&] {
        const bool cancelAsked = cancel.load() || (r.shouldCancel && r.shouldCancel());
        if (live.ends(out, cancelAsked, done)) stop();  // an answer that is complete is kept
    });
    QElapsedTimer timer;
    QObject::connect(&socket, &QTcpSocket::connected, &loop, [&] {
        if (!out.connectMs) out.connectMs = timer.elapsed();  // MG-1357
        out.getSent = socket.write(request) > 0;
    });
    QObject::connect(&socket, &QTcpSocket::readyRead, &loop, [&] {
        if (!out.firstByteMs) out.firstByteMs = timer.elapsed();  // MG-1357
        if (done) return;
        raw += socket.readAll();
        if (r.idleTimeoutMs > 0) idle.start(r.idleTimeoutMs);
        if (raw.size() > r.maxResponseBytes + 65536) { out.tooLarge = true; stop(); return; }  // body bound plus headers
        parsed = parsePlainHttpResponse(raw, false);
        if (parsed.complete || parsed.bad) stop();
    });
    QObject::connect(&socket, &QTcpSocket::disconnected, &loop, [&] { eof = true; stop(); });
    QObject::connect(&socket, &QAbstractSocket::errorOccurred, &loop, [&](QAbstractSocket::SocketError e) {
        if (e == QAbstractSocket::RemoteHostClosedError) eof = true;  // judged by what arrived before the close
        else if (out.errorString.isEmpty()) out.errorString = socket.errorString();
        stop();
    });
    timer.start();
    socket.connectToHost(url.host(), static_cast<quint16>(url.port(80)));
    deadline.start(r.timeoutMs);
    poll.start(25);
    if (r.idleTimeoutMs > 0) idle.start(r.idleTimeoutMs);
    if (!done) loop.exec();
    out.elapsedMs = timer.elapsed();
    clampTransportTiming(out);  // MG-1357
    if (!out.timedOut && !out.cancelled && !out.tooLarge) {
        raw += socket.readAll();
        parsed = parsePlainHttpResponse(raw, eof);
    }
    socket.abort();
    if (parsed.headersDone) {
        out.status = parsed.status;
        out.headers = parsed.headers;
    }
    if (out.timedOut || out.cancelled || out.tooLarge) return;
    if (parsed.body.size() > r.maxResponseBytes) {
        out.tooLarge = true;
        return;
    }
    if (parsed.complete && !parsed.bad) {
        out.body = parsed.body;
        return;
    }
    out.networkError = true;
    if (out.errorString.isEmpty())
        out.errorString = parsed.bad && !eof ? QStringLiteral("the reply is not a valid HTTP response")
                                             : QStringLiteral("the connection closed before the whole reply arrived");
}
}  // namespace

// MG-168: the single guarded HTTP transport shared by every provider adapter.
bool requestLeft(const GuardedHttpResult& r) {
    return r.decision.allowed && (r.status != 0 || r.uploadStarted || r.uploadComplete || r.resendRefused);
}

namespace {
// MG-1358: a 3xx answer is never followed; its target is judged with the same network rules (no lookup, no connection),
// so the refusal names where the redirect pointed and why that host is or is not allowed.
void judgeRedirect(const GuardedHttpRequest& r, GuardedHttpResult& out) {
    if (out.status < 300 || out.status >= 400) return;
    const auto it = out.headers.find(QByteArray("location"));
    if (it == out.headers.end() || it->second.trimmed().isEmpty()) return;
    const QUrl target = QUrl(r.url).resolved(QUrl::fromEncoded(it->second.trimmed()));
    out.redirectTarget = target.host();  // lower case (QUrl); a trailing dot is dropped as the policy does
    while (out.redirectTarget.endsWith(QLatin1Char('.'))) out.redirectTarget.chop(1);
    out.redirectDecision = evaluateAtSendTime(target.toString(QUrl::FullyEncoded), r.network, r.liveNetwork);  // MG-2335
}

// MG-3774: the live-call guard of the transport (Claude API, compatible HTTPS, LM Studio, local listing and detection).
bool refuseLiveCall(GuardedHttpResult& out) {
    const std::string host = out.decision.url.host().toStdString();
    const int port = out.decision.url.port(out.decision.url.scheme().compare(QStringLiteral("https"), Qt::CaseInsensitive) == 0 ? 443 : 80);
    const auto refusal = mg::ai::liveCallRefusal(mg::ai::classifyHttpRoute(host), host + ":" + std::to_string(port),
                                                 mg::ai::isPlantedHttpTarget(host, port));
    if (!refusal) return false;
    out.decision.allowed = false;
    out.decision.code = QString::fromStdString(refusal->code);
    out.decision.reason = QString::fromStdString(refusal->message);
    return true;
}

// With the live-call switch on, the one remote request that may start: one with a planted resolver (tests), over HTTPS,
// whose proxy is itself a planted loopback stand-in. Such a proxy never forwards, so nothing leaves this computer.
bool goesToPlantedProxy(const QNetworkProxy& proxy) {
    return proxy.type() == QNetworkProxy::HttpProxy && mg::ai::isPlantedHttpTarget(proxy.hostName().toStdString(), proxy.port());
}
bool mayUsePlantedProxy(const PolicyDecision& decision) {
    return !requestGoesDirect(decision) && decision.url.scheme().compare(QStringLiteral("https"), Qt::CaseInsensitive) == 0 &&
           goesToPlantedProxy(QNetworkProxy::applicationProxy());
}
}  // namespace

GuardedHttpResult guardedPostJson(const GuardedHttpRequest& r, const std::atomic<bool>& cancel) {
    detail::countTransportAttempt();  // MG-292: every call, including those the policy refuses
    GuardedHttpResult out;
    out.timeoutMs = r.timeoutMs;
    // MG-547: never on the UI thread (autocreator.md section 4); refused before any policy, lookup or network object.
    if (jobs::onUiThread()) {
        out.decision.allowed = false;
        out.decision.code = QStringLiteral("net.ui_thread");
        out.decision.reason = QStringLiteral("provider requests run in background jobs, never on the window's thread");
        return out;
    }
    // MG-139: the networking policy is evaluated here as well, before any network object exists.
    // MG-2335: and judged again against the person's current settings before every request (every tool round).
    out.decision = evaluateAtSendTime(r.url, r.network, r.liveNetwork);
    if (!out.decision.allowed) return out;
    out.skipsProxy = requestGoesDirect(out.decision);  // MG-4072
    // MG-2334: the request goes only to the address the consent was given for, before any lookup or network object.
    if (!r.checkedOrigin.isEmpty() && !sameOrigin(r.checkedOrigin, out.decision.url.toString())) {
        out.decision.allowed = false;
        out.decision.code = QStringLiteral("net.unchecked_destination");
        out.decision.reason = QStringLiteral("the request would go to %1, but consent was given for %2; nothing was sent")
                                  .arg(hostAndPort(out.decision.url.toString()), hostAndPort(r.checkedOrigin));
        return out;
    }
    // MG-3774: with MG_NO_LIVE_CALLS=1 no live model is reached: refused before the system name lookup and before any
    // network object, unless the target is a planted loopback stand-in. A request with a planted resolver (tests) keeps
    // its resolved-address checks first, so their refusal codes are unchanged.
    const bool literalHost = QHostAddress().setAddress(out.decision.url.host());
    const bool plantedResolver = !literalHost && static_cast<bool>(r.resolver);
    if (!plantedResolver && refuseLiveCall(out)) return out;
    // MG-170: host names are resolved and every address checked before any connection (DNS rebinding / SSRF).
    if (!literalHost) {
        const HostResolver resolve = r.resolver ? r.resolver : systemHostResolver();
        out.decision = checkResolvedAddresses(out.decision, resolve(out.decision.url.host()));
        if (!out.decision.allowed) return out;
        // MG-4227: a name lookup can take seconds; Offline chosen meanwhile refuses the request before any connection.
        if (r.liveNetwork)
            if (const PolicyDecision now = evaluateAtSendTime(r.url, r.network, r.liveNetwork); !now.allowed) {
                out.decision = now;
                return out;
            }
    }
    const bool plantedProxyOnly = plantedResolver && mg::ai::noLiveCalls() && mayUsePlantedProxy(out.decision);
    if (plantedResolver && !plantedProxyOnly && refuseLiveCall(out)) return out;
    detail::countNetworkObject();  // MG-292: only after the policy and the resolved-address checks
    // MAC-TEST-038: a plain-http GET (local model listing and detection) uses one connection attempt, never resent.
    if (r.method == "GET" && !r.onChunk && out.decision.url.scheme().compare(QStringLiteral("http"), Qt::CaseInsensitive) == 0) {
        plainHttpGet(r, cancel, out);
        judgeRedirect(r, out);
        return out;
    }
    QNetworkAccessManager nam;
    nam.setRedirectPolicy(QNetworkRequest::ManualRedirectPolicy);  // MG-139 FR-007: redirects are never followed
    // MG-1196, MG-4072: a request to this computer or to an approved LAN server goes to the admitted endpoint itself, never
    // through a system or application proxy (as plainHttpGet); approved remote hosts keep the proxy settings of this computer.
    if (out.skipsProxy) nam.setProxy(QNetworkProxy::NoProxy);
    // The request was let through only for its planted proxy: judged again on the proxy this manager will really use, so a
    // request that skips the proxy is refused here, before anything is sent.
    if (plantedProxyOnly && !goesToPlantedProxy(nam.proxy().type() == QNetworkProxy::DefaultProxy ? QNetworkProxy::applicationProxy() : nam.proxy()) &&
        refuseLiveCall(out))
        return out;
    out.withoutProxy = nam.proxy().type() == QNetworkProxy::NoProxy;
    QNetworkRequest nreq(out.decision.url);
    for (const auto& [name, value] : r.headers) nreq.setRawHeader(name, value);
    nreq.setTransferTimeout(r.timeoutMs);
#if QT_CONFIG(ssl)
    // MG-170: certificate verification is always enforced; there is no bypass.
    if (out.decision.url.scheme().compare(QStringLiteral("https"), Qt::CaseInsensitive) == 0) nreq.setSslConfiguration(providerTlsConfiguration());
#endif
    QElapsedTimer timer;
    timer.start();
    // MG-178: GET (model listing) or POST; any other verb is refused before anything is sent.
    if (r.method != "POST" && r.method != "GET") {
        out.decision.allowed = false;
        out.decision.code = "net.method";
        out.decision.reason = "only GET and POST are used for providers";
        return out;
    }
    QNetworkReply* reply = nullptr;
    if (r.method == "GET") {
        reply = nam.get(nreq);
    } else {
        // RP-179: never resent by Qt (see OneShotBody); the body lives as long as the reply.
        QIODevice* body = newOneShotUploadBody(r.body);
        reply = nam.post(nreq, body);
        body->setParent(reply);
    }
    QEventLoop loop;
    QTimer deadline;
    deadline.setSingleShot(true);
    QTimer poll;
    QObject::connect(reply, &QNetworkReply::finished, &loop, &QEventLoop::quit);
    // MG-4260 (lead, 2026-12-23): without a reader, the bytes that came are taken before an abort drops them, up to the
    // bound, so that a broken, timed-out, cancelled or too large answer can be shown as far as it came.
    auto keepArrived = [&] {
        if (r.onChunk) return;
        const qint64 room = r.maxResponseBytes - out.body.size();
        if (room > 0) out.body += reply->read(room);
    };
    QObject::connect(&deadline, &QTimer::timeout, &loop, [&] { out.timedOut = true; keepArrived(); reply->abort(); });
    LiveNetworkWatch live(r);  // MG-4227
    QObject::connect(&poll, &QTimer::timeout, &loop, [&] {
        const bool cancelAsked = cancel.load() || (r.shouldCancel && r.shouldCancel());
        if (live.ends(out, cancelAsked, reply->isFinished())) {  // MG-4227: an answer that is complete is kept
            keepArrived();
            reply->abort();
        }
    });
    if (r.method == "GET") QObject::connect(reply, &QNetworkReply::requestSent, &loop, [&] { out.getSent = true; });
    // MG-1357: the connection accepted the request (TLS done, first body bytes taken, or a GET written), and the first
    // answer byte (its headers), on the clock of elapsedMs.
    auto connected = [&] {
        if (!out.connectMs) out.connectMs = timer.elapsed();
    };
    QObject::connect(reply, &QNetworkReply::requestSent, &loop, connected);
    QObject::connect(reply, &QNetworkReply::encrypted, &loop, connected);
    QObject::connect(reply, &QNetworkReply::metaDataChanged, &loop, [&] {
        if (!out.firstByteMs) out.firstByteMs = timer.elapsed();
    });
    // MG-175: streaming reader with an idle bound; 2xx bytes go to onChunk, error bodies are collected (bounded).
    QTimer idle;
    idle.setSingleShot(true);
    QObject::connect(&idle, &QTimer::timeout, &loop, [&] { out.timedOut = out.idleTimedOut = true; reply->abort(); });
    auto pump = [&] {
        if (out.timedOut || out.cancelled || out.tooLarge || out.stoppedByReader) return;
        const QByteArray chunk = reply->readAll();
        if (chunk.isEmpty()) return;
        if (r.idleTimeoutMs > 0) idle.start(r.idleTimeoutMs);
        out.streamedBytes += chunk.size();
        if (out.streamedBytes > r.maxResponseBytes) { out.tooLarge = true; reply->abort(); return; }
        const int st = reply->attribute(QNetworkRequest::HttpStatusCodeAttribute).toInt();
        if (st >= 200 && st < 300) {
            if (!r.onChunk(chunk)) { out.stoppedByReader = true; reply->abort(); }
        } else {
            out.body += chunk;
        }
    };
    if (r.onChunk) {
        QObject::connect(reply, &QNetworkReply::readyRead, &loop, pump);
        if (r.idleTimeoutMs > 0) idle.start(r.idleTimeoutMs);
    }
    // RP-179: uploadProgress(sent, total) with sent == total means the whole body was handed to the connection.
    QObject::connect(reply, &QNetworkReply::uploadProgress, &loop, [&](qint64 sent, qint64 total) {
        if (sent > 0 && !out.connectMs) out.connectMs = timer.elapsed();  // MG-1357
        if (sent > 0) out.uploadStarted = true;
        if (total > 0 && sent >= total) out.uploadComplete = true;
    });
    QObject::connect(reply, &QNetworkReply::downloadProgress, &loop, [&](qint64 received, qint64) {
        if (received > r.maxResponseBytes) { out.tooLarge = true; keepArrived(); reply->abort(); }
    });
    deadline.start(r.timeoutMs);
    poll.start(25);
    if (!reply->isFinished()) loop.exec();
    out.elapsedMs = timer.elapsed();
    clampTransportTiming(out);  // MG-1357
    out.status = reply->attribute(QNetworkRequest::HttpStatusCodeAttribute).toInt();
    for (const auto& [name, value] : reply->rawHeaderPairs()) out.headers[name.toLower()] = value;
    if (r.onChunk) pump();  // bytes that arrived together with the end of the reply
    // MG-4260 (lead, 2026-12-23): without a reader the bytes that came are kept also after a timeout, a cancel or a body
    // that is too large, up to the bound, so that a caller can show them as far as they came; the failure is decided by
    // the flags as before (transportFailure looks at them first).
    else out.body += reply->readAll();
    if (out.body.size() > r.maxResponseBytes) { out.tooLarge = true; out.body.truncate(static_cast<qsizetype>(r.maxResponseBytes)); }
    out.networkError = reply->error() != QNetworkReply::NoError && !out.stoppedByReader;
    // RP-179: Qt wanted to resend after the connection dropped and the one-shot body refused: bytes were already sent.
    out.resendRefused = reply->error() == QNetworkReply::ContentReSendError;
    out.errorString = reply->errorString();
    reply->deleteLater();
    judgeRedirect(r, out);
    return out;
}

std::optional<mg::ai::ProviderFailure> transportFailure(const GuardedHttpResult& r) {
    using mg::ai::FailureKind;
    using mg::ai::makeFailure;
    if (!r.decision.allowed)
        return makeFailure(r.decision.code == "net.offline" ? FailureKind::Offline : FailureKind::PolicyRefused, r.decision.code.toStdString(),
                           r.decision.reason.toStdString());
    if (r.liveRefusal) {  // MG-4227: stopped while running; never resent
        // A request whose body had already left may have been processed and charged: the unknown-outcome path (as RP-179),
        // recorded as sent with the worst-case cost, never resent, the live refusal named.
        if (r.uploadComplete || r.uploadStarted || r.resendRefused || r.status != 0)
            return makeFailure(FailureKind::Network, "net.uncertain_delivery",
                               r.liveRefusal->reason.toStdString() + " (" + r.liveRefusal->code.toStdString() +
                                   "); the request had already been sent and may be charged; the call was stopped and is not resent");
        // A GET (a model list, the key check) costs nothing, but the person never reads that nothing was sent when it had left.
        return makeFailure(r.liveRefusal->code == "net.offline" ? FailureKind::Offline : FailureKind::PolicyRefused, r.liveRefusal->code.toStdString(),
                           r.liveRefusal->reason.toStdString() +
                               (r.getSent ? "; the call that was running was stopped; its request may already have been sent"
                                          : "; the call that was running was stopped before anything was sent"));
    }
    if (r.cancelled) return makeFailure(FailureKind::Cancelled, "provider.cancelled", "cancelled");
    if (r.idleTimedOut) return makeFailure(FailureKind::Timeout, "provider.stream_idle", "no data received from the stream in time; the answer is not complete");
    if (r.timedOut) return makeFailure(FailureKind::Timeout, "provider.timeout", "timeout after " + std::to_string(r.timeoutMs) + " ms");
    if (r.tooLarge) return makeFailure(FailureKind::MalformedResponse, "response.malformed", "response too large", r.status);
    if (r.status >= 300 && r.status < 400) {
        // MG-1358: name the target host and its policy decision (hosts only; never the key or the body).
        std::string target;
        if (r.redirectDecision)
            target = " (to " + (r.redirectTarget.isEmpty() ? std::string("an invalid address") : r.redirectTarget.toStdString()) + ", " +
                     (r.redirectDecision->allowed ? std::string("allowed by the network policy") : r.redirectDecision->code.toStdString()) + ")";
        return makeFailure(FailureKind::PolicyRefused, "net.redirect",
                           "HTTP " + std::to_string(r.status) + " redirect refused" + target + "; redirects are never followed", r.status);
    }
    if (r.status >= 400) return std::nullopt;  // provider-specific error parsing
    // RP-179 (C12-R3): the body was sent in full and no reply status arrived: the provider may have processed (and
    // charged) the request. Kind Network keeps the MG-832 unknown-outcome path: recorded as sent with the worst-case
    // cost, held for the person (workspace class Ambiguous), never resent automatically, no switch of provider.
    if (r.networkError && (r.uploadComplete || r.resendRefused) && r.status == 0)
        return makeFailure(FailureKind::Network, "net.uncertain_delivery",
                           "the connection was lost after the request was sent; outcome uncertain (may be charged); not resent: " +
                               r.errorString.toStdString());
    if (r.networkError) return makeFailure(FailureKind::Network, "net.unreachable", "offline or unreachable: " + r.errorString.toStdString());
    return std::nullopt;
}

std::string rateLimitPlace(const QString& address, const QString& key, const QString& model) {
    return sha256Hex((address.trimmed() + QLatin1Char('\n') + key.trimmed() + QLatin1Char('\n') + model.trimmed()).toStdString());
}

std::optional<mg::ai::RateLimitReading> rateLimitFrom(const GuardedHttpResult& res, const QString& address, const QString& key, const QString& model) {
    std::map<std::string, std::string> limits;
    for (const auto& [name, value] : res.headers)
        if (name.startsWith("anthropic-ratelimit-") || name.startsWith("x-ratelimit-")) limits[name.toStdString()] = value.left(128).toStdString();
    if (limits.empty()) return std::nullopt;
    std::int64_t now = QDateTime::currentMSecsSinceEpoch();
    if (const auto it = res.headers.find("date"); it != res.headers.end())
        if (const auto said = QDateTime::fromString(QString::fromLatin1(it->second).trimmed(), Qt::RFC2822Date); said.isValid()) now = said.toMSecsSinceEpoch();
    auto reading = mg::ai::parseRateLimitHeaders(limits, now);
    if (reading) reading->place = rateLimitPlace(address, key, model);
    return reading;
}

std::optional<mg::ai::ProviderFailure> compatibleFailure(const GuardedHttpResult& res) {
    if (auto f = transportFailure(res)) return f;
    if (res.status < 400) return std::nullopt;
    // MG-177: typed failure from the status and the conventional error object {"error":{"message","type","code"}}
    // (some servers send {"error":"text"}); retry-after and x-should-retry are honoured.
    auto header = [&](const char* n) { auto it = res.headers.find(n); return it == res.headers.end() ? QByteArray() : it->second; };
    QString type, code, message;
    const auto edoc = QJsonDocument::fromJson(res.body);
    if (edoc.isObject()) {
        const QJsonValue ev = edoc.object().value(QStringLiteral("error"));  // a value, not a ref into a temporary
        if (ev.isObject()) {
            const auto eo = ev.toObject();
            message = eo["message"].toString();
            type = eo["type"].toString();
            code = eo["code"].isString() ? eo["code"].toString() : QString();
        } else if (ev.isString()) {
            message = ev.toString();
        }
    }
    const QByteArray sr = header("x-should-retry").trimmed().toLower();
    const std::optional<bool> shouldRetry = sr == "true" ? std::optional<bool>(true) : sr == "false" ? std::optional<bool>(false) : std::nullopt;
    bool ok = false;
    const int secs = header("retry-after").trimmed().toInt(&ok);
    return mg::ai::classifyHttpError(res.status, type.left(64).toStdString(), code.left(64).toStdString(), message.toStdString(),
                                     ok && secs >= 0 && secs <= 3600 ? secs * 1000 : -1, shouldRetry);
}

OpenAiCompatibleProvider::OpenAiCompatibleProvider(LlmEndpointConfig cfg) : cfg_(std::move(cfg)) {}

std::string OpenAiCompatibleProvider::name() const { return "openai-compatible@" + hostAndPort(cfg_.baseUrl).toStdString(); }

namespace {
using mg::ai::FailureKind;
using mg::ai::makeFailure;

bool hostIsLoopback(const QString& url) {
    const QString h = QUrl(url).host().toLower();
    if (h == "localhost") return true;
    QHostAddress a;
    return a.setAddress(h) && a.isLoopback();
}

QJsonValue toQJson(const Json& j) {
    const auto doc = QJsonDocument::fromJson(QByteArray::fromStdString("[" + j.dump() + "]"));
    return doc.array().isEmpty() ? QJsonValue() : doc.array().at(0);
}
}  // namespace

bool endpointIsLoopback(const QString& url) { return hostIsLoopback(url); }

QByteArray buildChatCompletionsBody(const mg::ai::StructuredRequest& req, const QString& model, double temperature, double topP) {
    QJsonArray messages;
    if (!req.system.empty()) messages.append(QJsonObject{{"role", "system"}, {"content", QString::fromStdString(req.system)}});
    for (const auto& t : req.turns) {
        // MG-174: OpenAI-compatible tool turns (assistant tool_calls, then one "tool" message per result).
        if (!t.toolCalls.empty()) {
            QJsonArray calls;
            for (const auto& c : t.toolCalls)
                calls.append(QJsonObject{{"id", QString::fromStdString(c.id)}, {"type", "function"},
                                         {"function", QJsonObject{{"name", QString::fromStdString(c.name)}, {"arguments", QString::fromStdString(c.input.dump())}}}});
            messages.append(QJsonObject{{"role", "assistant"}, {"content", QString::fromStdString(t.text)}, {"tool_calls", calls}});
            continue;
        }
        for (const auto& r : t.toolResults)
            messages.append(QJsonObject{{"role", "tool"}, {"tool_call_id", QString::fromStdString(r.toolUseId)},
                                        {"content", QString::fromStdString(r.isError ? "Error: " + r.content : r.content)}});
        if (!t.text.empty() || t.toolResults.empty())
            messages.append(QJsonObject{{"role", QString::fromStdString(t.role)}, {"content", QString::fromStdString(t.text)}});
    }
    QJsonObject body{{"model", model},
                     {"messages", messages},
                     {"temperature", temperature},
                     {"top_p", topP},
                     {"max_tokens", req.maxTokens},
                     {"stream", false}};
    if (!req.tools.empty()) {
        QJsonArray tools;
        for (const auto& t : req.tools)
            tools.append(QJsonObject{{"type", "function"},
                                     {"function", QJsonObject{{"name", QString::fromStdString(t.name)},
                                                              {"description", QString::fromStdString(t.description)},
                                                              {"parameters", toQJson(t.inputSchema)}}}});
        body["tools"] = tools;
    }
    // MG-625: local reasoning control (only when set; a server that ignores the fields behaves as before).
    if (req.reasoning == "off") body["chat_template_kwargs"] = QJsonObject{{"enable_thinking", false}};
    else if (!req.reasoning.empty()) body["reasoning_effort"] = QString::fromStdString(req.reasoning);
    if (req.outputSchema)
        body["response_format"] = QJsonObject{{"type", "json_schema"},
                                              {"json_schema", QJsonObject{{"name", "output"}, {"strict", true}, {"schema", toQJson(*req.outputSchema)}}}};
    if (req.grammar) body["grammar"] = QString::fromStdString(req.grammar->text);  // MG-1254: only when the option attached one
    return QJsonDocument(body).toJson(QJsonDocument::Compact);
}

mg::ai::ProviderCapabilities OpenAiCompatibleProvider::capabilities() const {
    // MG-486: requiresConsent follows the explicit consent policy (loopback exempt unless the user requires consent).
    auto c = mg::ai::applyConsentPolicy(mg::ai::localCompatibleCapabilities(!hostIsLoopback(cfg_.baseUrl)), cfg_.consentPolicy);
    c.maxOutputTokens = cfg_.maxTokens > 0 ? cfg_.maxTokens : 0;
    c.toolUse = cfg_.supportsTools;                    // MG-178
    c.structuredOutput = cfg_.supportsStructuredOutput;  // MG-178
    c.grammarConstrained = cfg_.supportsGrammar && hostIsLoopback(cfg_.baseUrl);  // MG-1254 FR-007: only on this computer
    if (c.grammarConstrained) c.grammarFormat = mg::ai::kGrammarFormatGbnf;
    return c;
}

// MG-1356: every result carries the time spent reading the optional bearer token (0 when none was read), so the
// latency timers outside the adapter can leave the lookup out.
mg::ai::StructuredResponse OpenAiCompatibleProvider::send(const mg::ai::StructuredRequest& req) {
    keyReadMs_ = 0;
    handedOver_ = false;
    connectMs_.reset();
    firstByteMs_.reset();
    rateLimit_.reset();
    auto r = sendOnce(req);
    r.rateLimit = rateLimit_;  // MG-1369: also of a refused or an unreadable answer
    r.credentialReadMs = keyReadMs_;
    r.transportConnectMs = connectMs_;  // MG-1357
    r.transportFirstByteMs = firstByteMs_;
    r.sentEffort = handedOver_ ? req.reasoning : std::string();  // MG-2620: the reasoning value the body carried
    return r;
}

// The counts and the name of the model in an answer or in an error.
void OpenAiCompatibleProvider::readUsageAndModel(const QJsonObject& root, mg::ai::StructuredResponse& out) {
    if (root["usage"].isObject()) {
        const auto u = root["usage"].toObject();
        // MG-5240: -1 for a missing count, a negative one, a fraction, a text or null. A question has at least one input token, so
        // an input count of 0 is none either. One count alone is kept (worstCaseWith), but then the usage isn't given.
        const auto count = [](const QJsonValue& v) { return std::max<std::int64_t>(v.toInteger(-1), -1); };
        const std::int64_t input = count(u["prompt_tokens"]), output = count(u["completion_tokens"]);
        const std::int64_t reasoning = count(u["completion_tokens_details"].toObject()["reasoning_tokens"]);
        out.usage.inputTokens = std::max<std::int64_t>(input, 0);
        out.usage.outputTokens = std::max<std::int64_t>(output, 0);
        out.usage.reasoningTokens = std::max<std::int64_t>(reasoning, 0);  // MG-178
        out.usage.reasoningReported = reasoning >= 0;                      // MG-1293: a breakdown was reported
        out.usage.reported = input >= 1 && output >= 0;
    }
    out.model = root["model"].toString().toStdString();  // MG-3798: empty when the server names none
    if (!out.model.empty()) last_.model = QString::fromStdString(out.model);
}

mg::ai::StructuredResponse OpenAiCompatibleProvider::sendOnce(const mg::ai::StructuredRequest& req) {
    using namespace mg::ai;
    // MG-139: the networking policy is evaluated before any network object exists.
    const auto decision = evaluateEndpoint(cfg_.baseUrl, cfg_.network);
    if (!decision.allowed)
        return failedResponse(*this, makeFailure(decision.code == "net.offline" ? FailureKind::Offline : FailureKind::PolicyRefused,
                                                 decision.code.toStdString(), decision.reason.toStdString()));
    // MG-625: only the documented reasoning settings are sent.
    if (!validReasoningSetting(req.reasoning))
        return failedResponse(*this, makeFailure(FailureKind::InvalidRequest, "compatible.reasoning_invalid",
                                                 "the reasoning setting must be empty, off, low, medium or high; nothing was sent"));
    // MG-178: bounded timeout (large local models need minutes for a first token, never unbounded waits).
    if (cfg_.timeoutMs > kMaxCompatibleTimeoutMs)
        return failedResponse(*this, makeFailure(FailureKind::InvalidRequest, "compatible.timeout_range",
                                                 "the request timeout exceeds the 15 minute maximum; nothing was sent"));
    // Unsupported tools/schemas (capability flags) are refused here, before sending.
    if (auto f = validateRequest(req, capabilities())) return failedResponse(*this, *f);
    // MG-171/MG-486: an endpoint that needs consent under the policy (another computer, or loopback under "require") is
    // contacted only with the user's affirmative consent.
    if (capabilities().requiresConsent && (!cfg_.consent || !cfg_.consent()))
        return failedResponse(*this, makeFailure(FailureKind::ConsentRequired, "consent.required", "allow network use for this destination and model first; nothing was sent"));
    // MG-178: the model always comes from the request or the user's selection; there is no built-in default.
    const QString model = req.model.empty() ? cfg_.model.trimmed() : QString::fromStdString(req.model);
    if (model.isEmpty())
        return failedResponse(*this, makeFailure(FailureKind::InvalidRequest, "compatible.model_missing",
                                                 "no model is selected; choose one from the server's model list; nothing was sent"));
    // MG-178: a request that cannot fit the configured context window is refused before sending (pessimistic estimate).
    if (cfg_.contextTokens > 0 && estimateInputTokensUpperBound(req) + req.maxTokens > cfg_.contextTokens)
        return failedResponse(*this, makeFailure(FailureKind::ContextExhausted, "context.exceeds_configured",
                                                 "the estimated input (" + std::to_string(estimateInputTokensUpperBound(req)) + " tokens) plus the output limit (" +
                                                     std::to_string(req.maxTokens) + ") exceeds the configured context length (" +
                                                     std::to_string(cfg_.contextTokens) + "); nothing was sent"));
    if (cancelled_) return failedResponse(*this, makeFailure(FailureKind::Cancelled, "provider.cancelled", "cancelled before request"));
    QUrl url = decision.url;
    url.setPath(url.path().endsWith('/') ? url.path() + "chat/completions" : url.path() + "/chat/completions");
    GuardedHttpRequest hr;
    hr.url = url.toString();
    hr.network = cfg_.network;
    hr.liveNetwork = cfg_.liveNetwork;  // MG-2335
    hr.checkedOrigin = cfg_.checkedOrigin;  // MG-2334
    hr.timeoutMs = cfg_.timeoutMs;
    hr.headers = {{"content-type", "application/json"}};
    hr.resolver = cfg_.resolver;
    // MG-178: optional bearer token, read on demand and scrubbed from every failure text.
    const auto keyReadStart = std::chrono::steady_clock::now();
    std::optional<QString> token = cfg_.apiToken ? cfg_.apiToken() : std::nullopt;
    keyReadMs_ = std::chrono::duration_cast<std::chrono::milliseconds>(std::chrono::steady_clock::now() - keyReadStart).count();
    if (token && !token->trimmed().isEmpty()) hr.headers.push_back({"authorization", "Bearer " + token->trimmed().toUtf8()});
    else token.reset();
    auto scrub = [&token](StructuredResponse r) {
        r.failure.message = scrubFailureMessage(r.failure.message, token ? QStringList{token->trimmed()} : QStringList{});  // MG-1080
        return r;
    };
    hr.body = buildChatCompletionsBody(req, model, cfg_.temperature, cfg_.topP);  // MG-179: shared with the payload preview
    // MG-487: exact payload binding, the last check before transmission (no connection on refusal).
    if (cfg_.payloadGate)
        if (auto f = cfg_.payloadGate(hr.body, hr.url)) {
            hr.headers.clear();
            return scrub(failedResponse(*this, *f));
        }
    const auto res = guardedPostJson(hr, cancelled_);
    hr.headers.clear();
    handedOver_ = true;  // MG-2620
    rateLimit_ = rateLimitFrom(res, cfg_.baseUrl, token.value_or(QString()), model);  // MG-1369
    if (cfg_.onTransport) cfg_.onTransport(hr.body, requestLeft(res));  // MG-1196
    last_.elapsedMs = res.elapsedMs;
    connectMs_ = res.connectMs;  // MG-1357
    firstByteMs_ = res.firstByteMs;
    last_.httpStatus = res.status;
    const int status = res.status;
    if (auto f = compatibleFailure(res)) {
        if (res.status >= 400) {  // MG-5240: a usage in the body of an error never lowers what is booked, so it doesn't count as given
            StructuredResponse said;
            readUsageAndModel(QJsonDocument::fromJson(res.body).object(), said);
            f->usage = said.usage;
            f->usage.reported = false;
        }
        return scrub(failedResponse(*this, *f));
    }
    const QByteArray& data = res.body;
    StructuredResponse out;
    // MG-5240: a whole answer that is refused keeps its counts, but not as a given usage: the higher of them and the worst case is booked.
    auto refused = [&](ProviderFailure f) {
        f.usage = out.usage;
        f.usage.reported = false;
        auto r = failedResponse(*this, std::move(f));
        r.model = out.model;  // MG-5239 FR-030: it costs this model's price all the same
        r.refusedText = answerForThePerson(out);  // MG-5293 FR-007a: what could be read of it
        return r;
    };
    auto malformed = [&](const std::string& m) { return refused(makeFailure(FailureKind::MalformedResponse, "response.malformed", m, status)); };
    QJsonParseError pe;
    const auto doc = QJsonDocument::fromJson(data, &pe);
    if (pe.error != QJsonParseError::NoError || !doc.isObject()) return malformed("invalid JSON response");
    const auto root = doc.object();
    readUsageAndModel(root, out);
    const auto choices = root["choices"].toArray();
    if (choices.isEmpty() || !choices[0].isObject()) return malformed("no choices in response");
    const auto choice = choices[0].toObject();
    const auto msg = choice["message"].toObject();
    // MG-178: only the answer content is read; a reasoning model's hidden "reasoning_content" is ignored on purpose
    // (privacy and size) and never returned, logged or stored.
    out.text = msg["content"].toString().toStdString();
    for (const auto& v : msg["tool_calls"].toArray()) {
        const auto tc = v.toObject();
        const auto fn = tc["function"].toObject();
        const std::string raw = fn["arguments"].toString().toStdString();
        auto args = Json::parse(raw);
        if (!args) {  // MG-1954: the shared rule tells an argument cut off by the output limit from a malformed one
            const std::string finish = choice["finish_reason"].toString().toStdString();
            const std::string tool = fn["name"].toString().toStdString();
            auto r = refused(toolArgumentsFailure(stopReasonFromFinishReason(finish), finish, "response.malformed",
                                                  "tool call arguments are not valid JSON", tool, status));
            mg::ai::addToolCallWords(r.refusedText, tool, raw);
            return r;
        }
        out.toolCalls.push_back({tc["id"].toString().toStdString(), fn["name"].toString().toStdString(), args.value()});
    }
    if (auto f = validateToolCalls(out.toolCalls)) return refused(std::move(*f));
    out.stopReasonRaw = choice["finish_reason"].toString().toStdString();
    out.stopReason = stopReasonFromFinishReason(out.stopReasonRaw);
    out.requestId = root["id"].toString().toStdString();
    out.providerName = name();
    out.providerKind = ProviderKind::LocalCompatible;
    out.isMock = false;
    out.ok = true;
    return normalizeResponse(std::move(out), !req.tools.empty());  // MG-177, MG-1366
}

mg::ai::ProviderResponse OpenAiCompatibleProvider::complete(const std::string& system, const std::string& user) {
    mg::ai::StructuredRequest req;
    req.model = cfg_.model.toStdString();
    req.system = system;
    req.turns = {{"user", user}};
    req.maxTokens = cfg_.maxTokens > 0 ? cfg_.maxTokens : 1;
    const auto r = send(req);
    mg::ai::ProviderResponse out;
    out.ok = r.ok;
    out.text = r.text;
    out.model = r.ok && !r.model.empty() ? r.model : cfg_.model.toStdString();
    out.error = r.ok ? std::string() : mg::ai::describeFailure(r.failure);
    return out;
}

Result<std::vector<ModelProfile>> parseModelProfiles(const QByteArray& json) {
    using R = Result<std::vector<ModelProfile>>;
    QJsonParseError pe;
    auto doc = QJsonDocument::fromJson(json, &pe);
    if (pe.error != QJsonParseError::NoError || !doc.isObject()) return R::fail("profiles.bad_json", "profiles file is not a JSON object");
    std::vector<ModelProfile> out;
    for (const auto& v : doc.object()["profiles"].toArray()) {
        auto o = v.toObject();
        ModelProfile p;
        p.id = o["id"].toString();
        p.family = o["family"].toString();
        p.displayName = o["displayName"].toString(p.id);
        p.contextTokens = o["contextTokens"].toInt(8192);
        p.temperature = o["temperature"].toDouble(0.7);
        p.topP = o["topP"].toDouble(0.9);
        p.maxTokens = o["maxTokens"].toInt(2048);
        p.notes = o["notes"].toString();
        if (p.id.isEmpty() || p.contextTokens <= 0 || p.maxTokens <= 0 || p.temperature < 0 || p.temperature > 2 || p.topP <= 0 || p.topP > 1)
            return R::fail("profiles.invalid", "profile '" + p.id.toStdString() + "' has invalid fields");
        out.push_back(p);
    }
    if (out.empty()) return R::fail("profiles.empty", "no profiles defined");
    return out;
}

LlmEndpointConfig applyProfile(LlmEndpointConfig cfg, const ModelProfile& p) {
    cfg.temperature = p.temperature;
    cfg.topP = p.topP;
    cfg.maxTokens = p.maxTokens;
    if (cfg.model.isEmpty()) cfg.model = p.id;
    return cfg;
}

}  // namespace mg::qt
