// Copyright (C) 2026 RF StateSide LLC
// SPDX-License-Identifier: AGPL-3.0-or-later
#include <QtTest>
#include "rawcanprotocol.h"

// Advance the actual NMEA2000 scheduler without waiting for wall-clock time.
static uint32_t tick = 100;
#ifdef Q_OS_LINUX
#include <time.h>
extern "C" int __real_clock_gettime(clockid_t, timespec *);
extern "C" int __wrap_clock_gettime(clockid_t id, timespec *ts)
{
    if (id != CLOCK_MONOTONIC) return __real_clock_gettime(id, ts);
    ts->tv_sec = tick / 1000;
    ts->tv_nsec = (tick % 1000) * 1000000;
    return 0;
}
#else
extern "C" uint32_t millis() { return tick; }
#endif

class CanHeartbeatTests : public QObject {
    Q_OBJECT
private slots:
    void activeNodeAndReconnect()
    {
        // Raw CAN sessions construct a fresh core on each connection.
        for (int connection = 0; connection < 2; ++connection) {
            RawCanProtocol node(true, 1234, 44);
            QList<QByteArray> beats;
            node.write = [&](quint32 id, quint8 len, const unsigned char *data) {
                if (((id >> 8) & 0x1ffff) == 126993)
                    beats.append(QByteArray(reinterpret_cast<const char *>(data), len));
                return true;
            };
            ++tick;
            node.service();
            QVERIFY(!node.IsOpen());
            tick += 201;
            node.service();
            QVERIFY(node.IsOpen());
            QCOMPARE(node.GetHeartbeatInterval(), 30000u);
            QCOMPARE(node.GetHeartbeatOffset(), 10000u);
            const auto opened = tick;
            tick += 300;
            node.service();
            QVERIFY(node.ready());
            for (int sequence = 0; sequence < 3; ++sequence) {
                tick = opened + 10000 + sequence * 30000 - 1;
                node.service();
                QCOMPARE(beats.size(), sequence);
                tick += 2;
                node.service();
                QCOMPARE(beats.size(), sequence + 1);
                const auto &data = beats.last();
                QCOMPARE(data.size(), 8);
                QCOMPARE(quint8(data[0]) | (quint8(data[1]) << 8), 30000);
                QCOMPARE(quint8(data[2]), sequence);
            }
            // Later group-function updates must survive normal polling.
            node.SetHeartbeatIntervalAndOffset(45000, 5000);
            node.service();
            QCOMPARE(node.GetHeartbeatInterval(), 45000u);
            QCOMPARE(node.GetHeartbeatOffset(), 5000u);
        }
    }

    void listenOnlyStaysSilent()
    {
        RawCanProtocol listener(false, 5678, 45);
        ++tick;
        listener.service();
        tick += 201;
        listener.service();
        QVERIFY(listener.IsOpen());
        for (int i = 0; i < 90; ++i) {
            tick += 1000;
            listener.service();
        }
        QCOMPARE(listener.blocked, 0u);
    }
};
QTEST_GUILESS_MAIN(CanHeartbeatTests)
#include "can_heartbeat_tests.moc"
