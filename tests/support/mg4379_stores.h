#pragma once
// MG-4379: the two places where settings are kept, for tests. A text file in a folder of its own, or (Windows only) a registry
// key made for this one test object, which is removed again. Never the person's settings.
#include <QCoreApplication>
#include <QFile>
#include <QSettings>
#include <QTemporaryDir>
#include <QtTest>
#include <memory>

namespace mgtest {

class Store4379 {
public:
    static void rows() {
        QTest::addColumn<bool>("registry");
        QTest::newRow("text file") << false;
#ifdef Q_OS_WIN
        QTest::newRow("registry") << true;
#endif
    }
    explicit Store4379(bool registry) : registry_(registry) {
        static int next = 0;
        place_ = registry ? QStringLiteral("HKEY_CURRENT_USER\\Software\\MidiGenesisTests\\mg4379-%1-%2").arg(QCoreApplication::applicationPid()).arg(++next)
                          : dir_.filePath("settings.ini");
    }
    ~Store4379() {
        if (!registry_) return;
        QSettings s(place_, QSettings::NativeFormat);
        s.clear();  // everything under this test's own key
        s.sync();
        QSettings parent(QStringLiteral("HKEY_CURRENT_USER\\Software\\MidiGenesisTests"), QSettings::NativeFormat);
        parent.remove(place_.section('\\', -1));
    }
    Store4379(const Store4379&) = delete;
    Store4379& operator=(const Store4379&) = delete;

    std::unique_ptr<QSettings> open() const {
        return std::make_unique<QSettings>(place_, registry_ ? QSettings::NativeFormat : QSettings::IniFormat);
    }
    void lose(const QString& key) const {
        const auto s = open();
        QVERIFY2(s->contains(key), qPrintable("precondition: " + key + " is stored"));
        s->remove(key);
        s->sync();
        QVERIFY(!open()->contains(key));
    }
    void put(const QString& key, const QVariant& v) const {
        const auto s = open();
        s->setValue(key, v);
        s->sync();
    }
    static void write(const QString& file, const QByteArray& text) {
        QFile f(file);
        QVERIFY(f.open(QIODevice::WriteOnly | QIODevice::Truncate));
        QCOMPARE(f.write(text), text.size());
    }
    static QByteArray read(const QString& file) {
        QFile f(file);
        return f.open(QIODevice::ReadOnly) ? f.readAll() : QByteArray();
    }

private:
    bool registry_;
    QTemporaryDir dir_;
    QString place_;
};

}  // namespace mgtest
