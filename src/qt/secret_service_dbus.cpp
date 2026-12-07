// MG-989 keyring transport. On Linux builds with Qt D-Bus (MG_HAVE_QTDBUS) this is a client of the freedesktop Secret
// Service API (org.freedesktop.secrets on the session bus: a per-user local socket, no network). Every call is bounded
// by kSecretServiceTimeoutMs; unlock prompts are never run (a needed prompt is dismissed and reported as Locked); the
// secret moves in a "plain" session and local copies are zeroed. Elsewhere the backend always answers Unavailable.
#include "midigenesis/qt/credentials.h"

#if defined(MG_HAVE_QTDBUS) && !defined(_WIN32)
#include <QDBusArgument>
#include <QDBusConnection>
#include <QDBusMessage>
#include <QDBusMetaType>
#include <QDBusObjectPath>
#include <QDBusVariant>
#include <QList>
#include <QMap>
#include <QVariant>

namespace mg::qt::secret_service_dbus {
struct DbusSecret {
    QDBusObjectPath session;
    QByteArray parameters;
    QByteArray value;
    QString contentType;
};
inline QDBusArgument& operator<<(QDBusArgument& a, const DbusSecret& s) {
    a.beginStructure();
    a << s.session << s.parameters << s.value << s.contentType;
    a.endStructure();
    return a;
}
inline const QDBusArgument& operator>>(const QDBusArgument& a, DbusSecret& s) {
    a.beginStructure();
    a >> s.session >> s.parameters >> s.value >> s.contentType;
    a.endStructure();
    return a;
}
using StringMap = QMap<QString, QString>;
}  // namespace mg::qt::secret_service_dbus

Q_DECLARE_METATYPE(mg::qt::secret_service_dbus::DbusSecret)

namespace mg::qt {

namespace {
using secret_service_dbus::DbusSecret;
using secret_service_dbus::StringMap;
using PathList = QList<QDBusObjectPath>;

const QString kService = QStringLiteral("org.freedesktop.secrets");
const QString kServicePath = QStringLiteral("/org/freedesktop/secrets");
const QString kServiceIface = QStringLiteral("org.freedesktop.Secret.Service");
const QString kCollectionIface = QStringLiteral("org.freedesktop.Secret.Collection");
const QString kItemIface = QStringLiteral("org.freedesktop.Secret.Item");
const QString kSessionIface = QStringLiteral("org.freedesktop.Secret.Session");
const QString kPromptIface = QStringLiteral("org.freedesktop.Secret.Prompt");
const QString kNoPath = QStringLiteral("/");
const QString kIsLocked = QStringLiteral("org.freedesktop.Secret.Error.IsLocked");

void wipe(QByteArray& b) {
    if (!b.isEmpty()) b.fill('\0');
    b.clear();
}

SecretReply reply(SecretStatus s, QString detail = {}) {
    SecretReply r;
    r.status = s;
    r.detail = std::move(detail);
    return r;
}

class DbusSecretService final : public SecretServiceBackend {
public:
    DbusSecretService() {
        static const bool registered = [] {
            qDBusRegisterMetaType<DbusSecret>();
            qDBusRegisterMetaType<StringMap>();
            return true;
        }();
        (void)registered;
    }

    SecretReply lookup(const QString& target) override {
        QDBusConnection bus = QDBusConnection::sessionBus();
        if (!bus.isConnected()) return reply(SecretStatus::Unavailable, QStringLiteral("no session bus"));
        QString session;
        if (!openSession(bus, &session)) return reply(SecretStatus::Unavailable, error_);
        PathList items;
        SecretReply r = unlockedItems(bus, target, &items);
        if (r.status == SecretStatus::Ok) {
            if (items.isEmpty()) {
                r = reply(SecretStatus::NotFound);
            } else {
                QDBusMessage m = call(bus, items.first().path(), kItemIface, QStringLiteral("GetSecret"),
                                      {QVariant::fromValue(QDBusObjectPath(session))});
                if (!ok(m)) {
                    r = reply(m.errorName() == kIsLocked ? SecretStatus::Locked : SecretStatus::Failed, error_);
                } else {
                    DbusSecret s = qdbus_cast<DbusSecret>(m.arguments().value(0));
                    r = reply(SecretStatus::Ok);
                    r.secret = s.value;
                    wipe(s.value);
                }
            }
        }
        closeSession(bus, session);
        return r;
    }

    SecretReply store(const QString& target, const QByteArray& secret) override {
        QDBusConnection bus = QDBusConnection::sessionBus();
        if (!bus.isConnected()) return reply(SecretStatus::Unavailable, QStringLiteral("no session bus"));
        QString session;
        if (!openSession(bus, &session)) return reply(SecretStatus::Unavailable, error_);
        SecretReply r = storeIn(bus, session, target, secret);
        closeSession(bus, session);
        return r;
    }

    SecretReply clear(const QString& target) override {
        QDBusConnection bus = QDBusConnection::sessionBus();
        if (!bus.isConnected()) return reply(SecretStatus::Unavailable, QStringLiteral("no session bus"));
        if (!serviceAnswers(bus)) return reply(SecretStatus::Unavailable, error_);
        PathList items;
        SecretReply r = unlockedItems(bus, target, &items);
        if (r.status != SecretStatus::Ok) return r;
        if (items.isEmpty()) return reply(SecretStatus::NotFound);
        for (const auto& item : items) {
            QDBusMessage m = call(bus, item.path(), kItemIface, QStringLiteral("Delete"), {});
            if (!ok(m)) return reply(m.errorName() == kIsLocked ? SecretStatus::Locked : SecretStatus::Failed, error_);
            const QString prompt = m.arguments().value(0).value<QDBusObjectPath>().path();
            if (!prompt.isEmpty() && prompt != kNoPath) {
                dismiss(bus, prompt);
                return reply(SecretStatus::Locked, QStringLiteral("deleting needs an interactive prompt"));
            }
        }
        return reply(SecretStatus::Ok);
    }

private:
    QString error_;

    QDBusMessage call(QDBusConnection& bus, const QString& path, const QString& iface, const QString& method, const QList<QVariant>& args) {
        QDBusMessage m = QDBusMessage::createMethodCall(kService, path, iface, method);
        m.setArguments(args);
        QDBusMessage r = bus.call(m, QDBus::Block, kSecretServiceTimeoutMs);
        error_ = ok(r) ? QString() : r.errorName() + QStringLiteral(": ") + r.errorMessage();
        return r;
    }
    static bool ok(const QDBusMessage& m) { return m.type() == QDBusMessage::ReplyMessage; }

    bool serviceAnswers(QDBusConnection& bus) {
        QString session;
        if (!openSession(bus, &session)) return false;
        closeSession(bus, session);
        return true;
    }
    bool openSession(QDBusConnection& bus, QString* session) {
        QDBusMessage m = call(bus, kServicePath, kServiceIface, QStringLiteral("OpenSession"),
                              {QStringLiteral("plain"), QVariant::fromValue(QDBusVariant(QString()))});
        if (!ok(m) || m.arguments().size() < 2) return false;
        *session = m.arguments().at(1).value<QDBusObjectPath>().path();
        return !session->isEmpty() && *session != kNoPath;
    }
    void closeSession(QDBusConnection& bus, const QString& session) {
        if (!session.isEmpty() && session != kNoPath) (void)call(bus, session, kSessionIface, QStringLiteral("Close"), {});
    }
    void dismiss(QDBusConnection& bus, const QString& prompt) { (void)call(bus, prompt, kPromptIface, QStringLiteral("Dismiss"), {}); }

    // Unlocks the given objects without running a prompt; false (Locked) when a prompt would be needed.
    bool unlockWithoutPrompt(QDBusConnection& bus, const PathList& objects, PathList* unlocked) {
        QDBusMessage m = call(bus, kServicePath, kServiceIface, QStringLiteral("Unlock"), {QVariant::fromValue(objects)});
        if (!ok(m) || m.arguments().size() < 2) return false;
        if (unlocked) *unlocked = qdbus_cast<PathList>(m.arguments().at(0));
        const QString prompt = m.arguments().at(1).value<QDBusObjectPath>().path();
        if (!prompt.isEmpty() && prompt != kNoPath) {
            dismiss(bus, prompt);
            return unlocked && !unlocked->isEmpty();
        }
        return true;
    }

    // Ok with the unlocked items carrying {application, target} (possibly none); Locked when only locked items exist
    // and they cannot be unlocked without a prompt; Failed on a bus error.
    SecretReply unlockedItems(QDBusConnection& bus, const QString& target, PathList* items) {
        StringMap attrs;
        attrs.insert(QStringLiteral("application"), QString::fromLatin1(kSecretServiceApplication));
        attrs.insert(QStringLiteral("target"), target);
        QDBusMessage m = call(bus, kServicePath, kServiceIface, QStringLiteral("SearchItems"), {QVariant::fromValue(attrs)});
        if (!ok(m) || m.arguments().size() < 2) return reply(SecretStatus::Failed, error_);
        *items = qdbus_cast<PathList>(m.arguments().at(0));
        const PathList locked = qdbus_cast<PathList>(m.arguments().at(1));
        if (items->isEmpty() && !locked.isEmpty()) {
            PathList now;
            if (!unlockWithoutPrompt(bus, locked, &now) || now.isEmpty())
                return reply(SecretStatus::Locked, QStringLiteral("the keyring item is locked"));
            *items = now;
        }
        return reply(SecretStatus::Ok);
    }

    SecretReply storeIn(QDBusConnection& bus, const QString& session, const QString& target, const QByteArray& secret) {
        QDBusMessage alias = call(bus, kServicePath, kServiceIface, QStringLiteral("ReadAlias"), {QStringLiteral("default")});
        if (!ok(alias)) return reply(SecretStatus::Unavailable, error_);
        const QString collection = alias.arguments().value(0).value<QDBusObjectPath>().path();
        if (collection.isEmpty() || collection == kNoPath) return reply(SecretStatus::Unavailable, QStringLiteral("no default keyring collection"));
        if (!unlockWithoutPrompt(bus, {QDBusObjectPath(collection)}, nullptr))
            return reply(SecretStatus::Locked, QStringLiteral("the default keyring collection is locked"));

        StringMap attrs;
        attrs.insert(QStringLiteral("application"), QString::fromLatin1(kSecretServiceApplication));
        attrs.insert(QStringLiteral("target"), target);
        QVariantMap props;
        props.insert(QStringLiteral("org.freedesktop.Secret.Item.Label"), target);
        props.insert(QStringLiteral("org.freedesktop.Secret.Item.Attributes"), QVariant::fromValue(attrs));
        DbusSecret s;
        s.session = QDBusObjectPath(session);
        s.value = secret;
        s.contentType = QStringLiteral("text/plain");
        QDBusMessage m = call(bus, collection, kCollectionIface, QStringLiteral("CreateItem"),
                              {props, QVariant::fromValue(s), QVariant(true)});
        wipe(s.value);
        if (!ok(m)) return reply(m.errorName() == kIsLocked ? SecretStatus::Locked : SecretStatus::Failed, error_);
        const QString item = m.arguments().value(0).value<QDBusObjectPath>().path();
        const QString prompt = m.arguments().value(1).value<QDBusObjectPath>().path();
        if (item.isEmpty() || item == kNoPath) {
            if (!prompt.isEmpty() && prompt != kNoPath) {
                dismiss(bus, prompt);
                return reply(SecretStatus::Locked, QStringLiteral("storing needs an interactive prompt"));
            }
            return reply(SecretStatus::Failed, QStringLiteral("the keyring created no item"));
        }
        return reply(SecretStatus::Ok);
    }
};
}  // namespace

std::shared_ptr<SecretServiceBackend> makeSecretServiceBackend() { return std::make_shared<DbusSecretService>(); }

}  // namespace mg::qt

#else

namespace mg::qt {

namespace {
class UnavailableSecretService final : public SecretServiceBackend {
public:
    SecretReply lookup(const QString&) override { return unavailable(); }
    SecretReply store(const QString&, const QByteArray&) override { return unavailable(); }
    SecretReply clear(const QString&) override { return unavailable(); }

private:
    static SecretReply unavailable() {
        SecretReply r;
        r.status = SecretStatus::Unavailable;
        r.detail = QStringLiteral("no Secret Service client in this build");
        return r;
    }
};
}  // namespace

std::shared_ptr<SecretServiceBackend> makeSecretServiceBackend() { return std::make_shared<UnavailableSecretService>(); }

}  // namespace mg::qt

#endif
