// MG-513 exact tempo map and musical position: reference fixture probes (independently recomputed by
// the C++ oracle mg_oracle_tempo_map, tests/oracles/fileformat), rational round trips, invalid positions, overflow refusal, agreement of the
// existing double path, and rendered onsets that follow the tempo map (offline buffer evidence only).
#include "mg_test_main.h"
#include <QFile>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QtTest>
#include <cmath>
#include <stdexcept>

#include "midigenesis/core/score.h"
#include "midigenesis/core/time.h"
#include "midigenesis/export/audio.h"

using namespace mg;

namespace {
QJsonObject fixture() {
    QFile f(QStringLiteral(MG_FIXTURE_DIR) + "/tempo_map/reference_v1.json");
    if (!f.open(QIODevice::ReadOnly)) return {};
    return QJsonDocument::fromJson(f.readAll()).object();
}
TimeMap mapOf(const QJsonObject& c) {
    TimeMap m(c["ppq"].toInt());
    for (const auto& t : c["tempos"].toArray()) m.setTempoMicros(t.toObject()["tick"].toInteger(), std::uint32_t(t.toObject()["micros"].toInteger()));
    for (const auto& x : c["meters"].toArray()) m.setMeter(x.toObject()["bar"].toInt(), x.toObject()["num"].toInt(), x.toObject()["den"].toInt());
    return m;
}
}  // namespace

class TestTempoPosition : public QObject {
    Q_OBJECT
private slots:
    void fixtureProbes() {  // SC-001
        const auto fx = fixture();
        QCOMPARE(fx["schema"].toString(), QString("midigenesis.tempo_fixture"));
        QCOMPARE(fx["version"].toInt(), 1);
        int probes = 0, inverse = 0;
        for (const auto& cv : fx["cases"].toArray()) {
            const auto c = cv.toObject();
            const TimeMap m = mapOf(c);
            QVERIFY(m.validate().ok());
            for (const auto& pv : c["probes"].toArray()) {
                const auto p = pv.toObject();
                const Tick t = p["tick"].toInteger();
                const Rational us = m.tickToMicros(t);
                QVERIFY2(us == Rational(p["us_num"].toInteger(), p["us_den"].toInteger()),
                         qPrintable(c["name"].toString() + " tick " + QString::number(t)));
                QCOMPARE(QString::fromStdString(formatPosition(m.positionAt(t))), p["pos"].toString());
                auto back = m.tickAt(parsePosition(p["pos"].toString().toStdString()).value());
                QVERIFY(back.ok());
                QCOMPARE(back.value(), t);
                QCOMPARE(m.microsToTickExact(us), t);
                ++probes;
            }
            for (const auto& iv : c["inverse"].toArray()) {
                const auto q = iv.toObject();
                QCOMPARE(m.microsToTick(q["us"].toInteger()), Tick(q["tick"].toInteger()));
                ++inverse;
            }
        }
        QCOMPARE(probes, 35);
        QCOMPARE(inverse, 18);
    }

    void roundTripsOverTwentyBars() {  // SC-002 (exact rational; integer microseconds where the time is integral)
        for (const auto& cv : fixture()["cases"].toArray()) {
            const TimeMap m = mapOf(cv.toObject());
            const Tick end = m.barToTick(20);
            for (Tick t = 0; t <= end; ++t) {
                const Rational us = m.tickToMicros(t);
                QCOMPARE(m.microsToTickExact(us), t);
                if (us.den == 1) QCOMPARE(m.microsToTick(us.num), t);
                const MusicalPosition p = m.positionAt(t);
                QCOMPARE(m.tickAt(p).value(), t);
            }
        }
    }

    void doublePathAgreesWithinOneMicrosecond() {  // FR-005: existing functions unchanged, error bounded
        for (const auto& cv : fixture()["cases"].toArray()) {
            const TimeMap m = mapOf(cv.toObject());
            for (Tick t = 0; t <= m.barToTick(20); t += 7) QVERIFY(std::abs(m.tickToSeconds(t) * 1e6 - m.tickToMicros(t).toDouble()) < 1.0);
        }
    }

    void secondsToPositionFloors() {
        TimeMap m(480);
        m.setTempo(0, 120);
        m.setTempoMicros(960, 1000000);
        QCOMPARE(QString::fromStdString(formatPosition(m.positionAtSeconds(2.0))), QString("1.4.0"));
        QCOMPARE(QString::fromStdString(formatPosition(m.positionAtSeconds(1.999999))), QString("1.3.479"));
        QCOMPARE(QString::fromStdString(formatPosition(m.positionAtSeconds(-1.0))), QString("1.1.0"));
    }

    void invalidPositionsAndInputs() {
        TimeMap m(480);
        m.setMeter(1, 7, 8);
        QCOMPARE(QString::fromStdString(m.tickAt({1, 7, 0}).error().code), QString("time.bad_position"));    // beat >= 7
        QCOMPARE(QString::fromStdString(m.tickAt({1, 0, 240}).error().code), QString("time.bad_position"));  // tick >= eighth
        QCOMPARE(QString::fromStdString(m.tickAt({-1, 0, 0}).error().code), QString("time.bad_position"));
        QCOMPARE(QString::fromStdString(m.tickAt({0, 0, -1}).error().code), QString("time.bad_position"));
        QVERIFY(!parsePosition("0.1.0").ok());
        QVERIFY(!parsePosition("1.1").ok());
        QVERIFY(!parsePosition("1.x.0").ok());
        QVERIFY(!parsePosition("1.1.0junk").ok());
        QCOMPARE(parsePosition(" 3.1.0 ").value(), (MusicalPosition{2, 0, 0}));
        QVERIFY_THROWS_EXCEPTION(std::invalid_argument, m.tickToMicros(-1));
        QVERIFY_THROWS_EXCEPTION(std::invalid_argument, m.positionAt(-5));
        QCOMPARE(m.microsToTick(-10), Tick(0));
    }

    void overflowIsRefused() {
        TimeMap m(1);
        m.setTempoMicros(0, 16'777'215u);
        QVERIFY_THROWS_EXCEPTION(std::overflow_error, m.tickToMicros(Tick(1) << 60));
        QVERIFY(m.tickToMicros(Tick(1) << 20).num > 0);  // large but representable
    }

    void renderOnsetFollowsTempoMap() {  // SC-003: offline buffer evidence, not listening evidence
        Composition c;
        c.timeMap.setTempo(0, 120);
        c.timeMap.setTempoMicros(960, 1000000);  // 60 BPM from beat 3
        Track t; t.id = c.allocateId(); t.role = TrackRole::Piano; t.program = 0;
        t.notes.push_back({c.allocateId(), 1441, 480, 69, 100});  // after the change: exactly 6006250/3 us
        c.tracks.push_back(t);
        audio::RenderOptions o;
        o.limiter = false;
        auto buf = audio::render(c, o);
        QVERIFY(buf.ok());
        const Rational us = c.timeMap.tickToMicros(1441);
        const double exactSample = us.toDouble() * 1e-6 * o.sampleRate;
        std::size_t first = buf.value().frames();
        for (std::size_t i = 0; i < buf.value().frames(); ++i)
            if (buf.value().samples[i * 2] != 0.0f || buf.value().samples[i * 2 + 1] != 0.0f) { first = i; break; }
        QVERIFY(first < buf.value().frames());
        QVERIFY2(double(first) >= std::floor(exactSample) - 1.0, qPrintable(QString("first %1 exact %2").arg(first).arg(exactSample)));
        QVERIFY2(double(first) <= exactSample + 50.0, qPrintable(QString("first %1 exact %2").arg(first).arg(exactSample)));
        // FR-007 on the buffer itself: the sound's own rise takes the same number of samples wherever the note stands, so the
        // same note at the start of the song shows it, and without it the onset is within one sample of the exact time.
        Composition atStart = c;
        atStart.tracks[0].notes[0].start = 0;
        const auto early = audio::render(atStart, o);
        QVERIFY(early.ok());
        std::size_t rise = early.value().frames();
        for (std::size_t i = 0; i < early.value().frames(); ++i)
            if (early.value().samples[i * 2] != 0.0f || early.value().samples[i * 2 + 1] != 0.0f) { rise = i; break; }
        QVERIFY2(std::abs(double(first) - double(rise) - exactSample) <= 1.0, qPrintable(QString("first %1 rise %2 exact %3").arg(first).arg(rise).arg(exactSample)));
        // the scheduled start sample is within one sample of the exact time
        const double scheduled = std::llround(c.timeMap.tickToSeconds(1441) * o.sampleRate);
        QVERIFY(std::abs(scheduled - exactSample) <= 1.0);
    }
};

MG_QTEST_APPLESS_MAIN(test_tempo_position, TestTempoPosition)
#include "test_tempo_position.moc"
