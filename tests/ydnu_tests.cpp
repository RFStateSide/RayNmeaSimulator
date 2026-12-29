// Copyright (C) 2026 RF StateSide LLC
// SPDX-License-Identifier: AGPL-3.0-or-later
#include <QtTest>
#include <QAction>
#include <QCheckBox>
#include <QComboBox>
#include <QSpinBox>
#include <QScopeGuard>
#include <QMessageBox>
#include "enginerapid127488.h"
#include "generatorvesselmovement.h"
#include "maincontroller.h"
#include "applicationlog.h"
#include "appsettings.h"
#include "dialogsetup.h"
#include "mainwindow.h"
#include "transportcapabilities.h"

class MemoryYdnuPort final : public YdnuPort {
public:
    QByteArray input, output;
    QList<QByteArray> writes;
    bool ngt = false;
    bool isActisense(const QString &) const override { return ngt; }
    bool dtr = false, rejectDtr = false, shortWrite = false;
    bool setDtr(bool on) override { dtr = on && !rejectDtr; return !rejectDtr; }
    bool open(OpenMode mode) override { return QIODevice::open(mode | QIODevice::Unbuffered); }
    void close() override { input.clear(); QIODevice::close(); }
    qint64 bytesAvailable() const override { return input.size(); }
    void feed(const QByteArray &bytes) { input += bytes; emit readyRead(); }
protected:
    qint64 readData(char *data, qint64 size) override {
        const auto n = qMin(size, qint64(input.size()));
        memcpy(data, input.constData(), n);
        input.remove(0, n);
        return n;
    }
    qint64 writeData(const char *data, qint64 size) override {
        if (!dtr) return -1;
        if (shortWrite) --size;
        writes.append(QByteArray(data, size));
        output.append(data, size);
        return size;
    }
};

class YdnuTests : public QObject {
    Q_OBJECT
    const QByteArray activation = QByteArray::fromHex("1002a103110200491003");
    const QByteArray position = QByteArray::fromHex("100293130601f801ff96040302010840420f0080841e00001003");
    QTemporaryDir profile;
    void configureMemoryPort() {
        AppSettings s(APP_COMPANY, APP_NAME);
        s.clear();
        s.setValue("Nmea2000/Nmea2000Enabled", true);
        s.setValue("Nmea2000/InterfaceType", TransportCapabilities::ydnu);
        s.setValue("Nmea2000/YdnuPort", "memory");
        s.setValue("Vessel/NumEngines", 2);
    }
private slots:
    void initTestCase() {
        QVERIFY(profile.isValid());
        qputenv("RAYNMEA_TEST_HOME", profile.path().toUtf8());
        qputenv("RAYNMEA_TEST_CREDENTIALS", "1");
    }
    void ngtIdentityPolicy() {
        auto *port = new MemoryYdnuPort;
        port->ngt = true;
        YdnuSession session(nullptr, port);
        tN2kMsg msg;
        msg.SetPGN(127488);
        msg.Priority = 2;
        for (int i = 0; i < 8; ++i) msg.AddByte(0);
#ifdef QT_NO_DEBUG
        QVERIFY(!session.open("memory", true));
        session.authorize(true);
        QVERIFY(!session.send(msg));
        QVERIFY(!port->isOpen() && port->output.isEmpty());
#else
        QVERIFY(session.open("memory"));
        QVERIFY(!session.canStart());
        session.authorize(true);
        QVERIFY(!session.send(msg));
        QCOMPARE(port->output, activation);
        port->output.clear();
        QVERIFY(session.open("memory", true));
        QVERIFY(session.status().contains("NGT-1"));
        QVERIFY(session.transportName().contains("NGT-1"));
        QVERIFY(!session.send(msg));
        QCOMPARE(port->output, activation);
        session.authorize(true);
        QVERIFY(session.send(msg));
        QVERIFY(port->output.startsWith(activation + QByteArray::fromHex("100294")));
#endif
    }
    void receiveAndRecover() {
        auto *port = new MemoryYdnuPort;
        Nmea2000Handler h(nullptr, nullptr, nullptr, {}, port);
        h.SetInterfaceType(TransportCapabilities::ydnu);
        h.setMode(Viewer);
        QSignalSpy received(&h, &Nmea2000Handler::RcvdPgn);
        QVERIFY(h.ydnu()->open("memory"));
        QCOMPARE(port->output, activation);
        QVERIFY(h.ydnu()->canStart());
        auto bad = position;
        bad[7] ^= 1;
        port->feed(bad + position.left(7));
        QCOMPARE(received.size(), 0);
        port->feed(position.mid(7));
        QCOMPARE(received.size(), 1);
        QCOMPARE(received.first().at(2).toString(), QString("150"));
        port->feed(position.left(7));
        emit port->errorOccurred(QSerialPort::ResourceError);
        QVERIFY(!port->dtr && !port->isOpen());
        QVERIFY(h.ydnu()->open("memory"));
        port->feed(position.mid(7));
        QCOMPARE(received.size(), 1);
        h.SetInterfaceType("Actisense");
        QVERIFY(!port->dtr && !port->isOpen());
        QCOMPARE(port->output, activation + activation);
    }
    void longFrameAndEscaping() {
        auto *port = new MemoryYdnuPort;
        YdnuSession session(nullptr, port);
        QVERIFY(session.open("memory", false));
        int count = 0;
        connect(&session, &YdnuSession::received, this, [&](const tN2kMsg &msg) {
            ++count;
            QCOMPARE(msg.PGN, 129540UL);
            QCOMPARE(msg.Source, 150);
            QCOMPARE(msg.DataLen, 207);
            QCOMPARE(msg.Data[206], 0x10);
        });
        // Independent wire fixture with a 207-byte stuffed payload.
        QByteArray body = QByteArray::fromHex("93da0604fa01ff9604030201cf");
        body.append(QByteArray(207, char(0x10)));
        unsigned char checksum = 0;
        for (auto byte : body) checksum -= static_cast<unsigned char>(byte);
        body.append(char(checksum));
        body.replace(QByteArray::fromHex("10"), QByteArray::fromHex("1010"));
        const auto wire = QByteArray::fromHex("1002") + body + QByteArray::fromHex("1003");
        for (const char byte : wire) port->feed(QByteArray(1, byte));
        QCOMPARE(count, 1);
    }
    void engineRequests() {
        auto *port = new MemoryYdnuPort;
        Nmea2000Handler h(nullptr, nullptr, nullptr, {}, port);
        h.SetInterfaceType(TransportCapabilities::ydnu);
        h.setMode(Sender);
        auto send = [&h](unsigned char instance, double rpm) {
            double boost = 0;
            int trim = 0;
            return h.SendPgn127488(instance, rpm, boost, trim);
        };
        QVERIFY(h.ydnu()->open("memory"));
        QVERIFY(!send(0, 1645));
        h.ydnu()->authorize(true);
        QVERIFY(send(0, 1645));
        QVERIFY(send(1, 2219));
        QCOMPARE(port->output, activation + QByteArray::fromHex(
            "1002940e0200f201ff0800b419000000ffff971003"
            "1002940e0200f201ff0801ac22000000ffff951003"));
        port->output.clear();
        unsigned char instance = 1;
        double oil = 100000, temp = 350, voltage = 14, fuel = 3, hours = 10, load = 40, torque = 20;
        tN2kEngineDiscreteStatus1 status1{};
        tN2kEngineDiscreteStatus2 status2{};
        QVERIFY(h.SendPgn127489(instance, oil, temp, temp, voltage, fuel, hours,
                                 oil, oil, load, torque, status1, status2));
        // 26 payload bytes, compact six-byte header and engine instance 1.
        QVERIFY(port->output.startsWith(QByteArray::fromHex("100294200201f201ff1a01")));
        h.setMode(Viewer);
        h.setMode(Sender);
        QVERIFY(!send(0, 1645));
        h.ydnu()->authorize(true);
        port->shortWrite = true;
        QVERIFY(!send(0, 1645));
        QVERIFY(!port->isOpen());
    }
    void simultaneousManualEngines_data() {
        QTest::addColumn<bool>("reverse");
        QTest::newRow("port-first") << false;
        QTest::newRow("starboard-first") << true;
    }
    void simultaneousManualEngines() {
        QFETCH(bool, reverse);
        configureMemoryPort();
        auto *port = new MemoryYdnuPort;
        MainWindow w(nullptr, nullptr, nullptr, nullptr, {}, port);
        w.show();
        auto *controller = w.findChild<MainController*>();
        auto *sender = w.findChild<NmeaSenderWorker*>();
        auto *start = w.findChild<QAction*>("actionStart_Sending");
        QVERIFY(controller && sender && start);
        QTest::failOnWarning(QRegularExpression("GeneratorEngine widget is null.*"));
        for (int i = 0; i < 2; ++i) {
            QTimer::singleShot(0, &w, [number = reverse ? 2-i : i+1] {
                auto *dialog = qobject_cast<QDialog*>(QApplication::activeModalWidget());
                QVERIFY(dialog);
                auto *spin = dialog->findChild<QSpinBox*>();
                QVERIFY(spin);
                spin->setValue(number);
                dialog->accept();
                QTimer::singleShot(0, qApp, [] {
                    auto *message = qobject_cast<QMessageBox*>(QApplication::activeModalWidget());
                    QVERIFY(message);
                    message->done(QMessageBox::No);
                });
            });
            controller->addWidgetAsComboboxTextChanged("127488", "Engine Rapid", "Propulsion");
        }
        const auto engines = w.findChildren<EngineRapid127488*>();
        QCOMPARE(engines.size(), 2);
        for (auto *engine : engines) engine->setEngineSpeed(engine->EngineInstance() ? 2219 : 1645);
        const auto first = QByteArray::fromHex("1002940e0200f201ff0800b419000000ffff971003");
        const auto second = QByteArray::fromHex("1002940e0200f201ff0801ac22000000ffff951003");
        const QByteArray pair = reverse ? second + first : first + second;
        QCOMPARE(port->output, activation);
        start->trigger();
        QVERIFY(sender->isSending());
        QVERIFY(!controller->setTransmissionInterval(engines.first()->Id(), 500));
        QTRY_VERIFY(port->output.size() >= activation.size() + 3 * pair.size());
        QTest::keyClick(&w, Qt::Key_F12);
        QVERIFY(!sender->isSending());
        const auto frames = port->output.mid(activation.size());
        QCOMPARE(frames, pair.repeated(frames.size() / pair.size()));
    }
    void movingDefaultTransmission() {
        configureMemoryPort();
        auto *port = new MemoryYdnuPort;
        MainWindow w(nullptr, nullptr, nullptr, nullptr, {}, port);
        auto *controller = w.findChild<MainController*>();
        QVERIFY(controller && controller->loadLayoutFromJson(":/defaults/defaultLayout.json"));
        auto *movement = w.findChild<GeneratorVesselMovement*>();
        QVERIFY(movement);
        movement->setLatitude(58.77959);
        movement->setLongitude(10.);
        auto *manual = movement->findChild<QCheckBox*>("checkBoxManualMovementEnabled");
        QVERIFY(manual);
        manual->click();
        QVERIFY(manual->isChecked());
        movement->setTransmissionGear(N2kTG_Forward);
        movement->setThrottlePosition(40);
        auto *start = w.findChild<QAction*>("actionStart_Sending");
        QVERIFY(start && start->isEnabled());
        start->trigger();
        QTRY_VERIFY(movement->Latitude() != 58.77959);
        QTRY_VERIFY(port->output.count(QByteArray::fromHex("1002940e0200f201ff08")) >= 6);
        QTest::keyClick(&w, Qt::Key_F12);
        QVERIFY(!start->isChecked());
        QSet<QByteArray> positions;
        QSet<int> instances;
        for (const auto &frame : port->writes) {
            if (frame == activation) continue;
            QVERIFY(frame.startsWith(QByteArray::fromHex("1002")));
            QVERIFY(frame.endsWith(QByteArray::fromHex("1003")));
            auto body = frame.mid(2, frame.size() - 4);
            body.replace(QByteArray::fromHex("1010"), QByteArray::fromHex("10"));
            quint8 checksum = 0;
            for (char b : body) checksum += quint8(b);
            QCOMPARE(checksum, 0);
            QVERIFY(body.size() >= 9);
            QCOMPARE(quint8(body[0]), 0x94);
            QCOMPARE(body.size(), quint8(body[7]) + 9);
            const int pgn = quint8(body[3]) | (quint8(body[4]) << 8) | (quint8(body[5]) << 16);
            if (pgn == 129025) positions.insert(body.mid(8, 8));
            if (pgn == 127488) instances.insert(quint8(body.at(8)));
        }
        QVERIFY(positions.size() > 1);
        QCOMPARE(instances, QSet<int>({0, 1}));
    }
    void initializationAndLimits() {
        auto *port = new MemoryYdnuPort;
        YdnuSession session(nullptr, port);
        port->rejectDtr = true;
        QVERIFY(!session.open("memory", true));
        QVERIFY(!port->isOpen() && port->output.isEmpty());
        port->rejectDtr = false;
        port->shortWrite = true;
        QVERIFY(!session.open("memory", true));
        port->shortWrite = false;
        QVERIFY(session.open("memory", false));
        tN2kMsg msg;
        msg.SetPGN(127489);
        msg.Priority = 2;
        msg.AddByte(0x10);
        QVERIFY(!session.send(msg));
        session.authorize(true);
        QVERIFY(session.send(msg));
        QVERIFY(session.open("memory"));
        QVERIFY(!session.send(msg));
        session.authorize(true);
        port->output.clear();
        for (int i = 1; i < tN2kMsg::MaxDataLen; ++i) msg.AddByte(0x10);
        QVERIFY(session.send(msg));
        QVERIFY(port->output.contains(QByteArray(446, char(0x10))));
        msg.DataLen = 0;
        QVERIFY(!session.send(msg));
    }
    void serialBench() {
        {
            AppSettings s(APP_COMPANY, APP_NAME);
            s.clear();
            s.setValue("Nmea2000/Nmea2000Enabled", true);
            s.setValue("Nmea2000/InterfaceType", TransportCapabilities::ydnu);
            s.setValue("Nmea2000/YdnuPort", "memory");
        }
        auto *port = new MemoryYdnuPort;
        MainWindow w(nullptr, nullptr, nullptr, nullptr, {}, port);
        w.show();
        auto *action = w.findChild<QAction *>("actionSerialBench");
        QCOMPARE(port->output, activation);
        port->output.clear();
        QTemporaryDir logs;
        QVERIFY(logs.isValid());
        QVERIFY(ApplicationLog::initialize(logs.path()));
        const auto shutdown = qScopeGuard([] { ApplicationLog::shutdown(); });
        ApplicationLog::configure({});
        QVERIFY(ApplicationLog::startTraffic());
        QTRY_VERIFY(ApplicationLog::recording());
#ifdef QT_DEBUG
        QVERIFY(action);
        auto *start = w.findChild<QAction *>("actionStart_Sending");
        action->trigger();
        auto *dialog = w.findChild<QDialog *>("serialBench");
        QVERIFY(dialog && dialog->isVisible());
        QVERIFY(!start->isEnabled());
        auto *arm = dialog->findChild<QCheckBox *>("benchArm");
        auto *once = dialog->findChild<QPushButton *>("benchOnce");
        auto *five = dialog->findChild<QPushButton *>("benchFive");
        auto *rpm = dialog->findChild<QSpinBox *>("benchRpm");
        auto *engine = dialog->findChild<QSpinBox *>("benchInstance");
        QVERIFY(arm && once && five && rpm && engine);
        QVERIFY(!once->isEnabled() && !five->isEnabled());
        QVERIFY(port->output.isEmpty());
        rpm->setValue(1645);
        arm->click();
        once->click();
        const auto first = QByteArray::fromHex("1002940e0200f201ff0800b419000000ffff971003");
        QCOMPARE(port->output, first);
        QVERIFY(!arm->isChecked() && !once->isEnabled());
        QVERIFY(!start->isChecked());
        QVERIFY(ApplicationLog::flush());
        QFile file(ApplicationLog::filePath(true));
        QVERIFY(file.open(QIODevice::ReadOnly));
        int serial = 0, logical = 0;
        while (!file.atEnd()) {
            const auto row = QJsonDocument::fromJson(file.readLine()).object();
            if (row["kind"] == "nmea2000-message") ++logical;
            if (row["kind"] != "serial-write") continue;
            ++serial;
            QCOMPARE(row["frame_hex"].toString().toLatin1(), first.toHex());
            QCOMPARE(row["accepted_bytes"].toInt(), 21);
            QCOMPARE(row["pgn"].toInt(), 127488);
        }
        QCOMPARE(serial, 1);
        QCOMPARE(logical, 1);
        auto config = ApplicationLog::options();
        config.rawCan = false;
        ApplicationLog::configure(config);
        engine->setValue(1);
        rpm->setValue(2219);
        const auto second = QByteArray::fromHex("1002940e0200f201ff0801ac22000000ffff951003");
        arm->click();
        five->click();
        QVERIFY(!rpm->isEnabled() && !arm->isEnabled());
        QCOMPARE(port->output, first + second);
        QTRY_VERIFY_WITH_TIMEOUT(arm->isEnabled(), 6500);
        QCOMPARE(port->output, first + second.repeated(5));
        QVERIFY(ApplicationLog::flush());
        QVERIFY(!file.readAll().contains("serial-write"));
        arm->click();
        five->click();
        QTest::keyClick(dialog, Qt::Key_F12);
        QTest::qWait(1200);
        QCOMPARE(port->output, first + second.repeated(6));
        QVERIFY(start->isEnabled() && !start->isChecked());
        action->trigger();
        dialog = w.findChild<QDialog *>("serialBench");
        QVERIFY(dialog);
        dialog->findChild<QCheckBox *>("benchArm")->click();
        config.rawCan = true;
        ApplicationLog::configure(config);
        port->shortWrite = true;
        dialog->findChild<QPushButton *>("benchFive")->click();
        QVERIFY(!port->isOpen() && !dialog->isVisible());
        QVERIFY(ApplicationLog::flush());
        const auto failed = file.readAll();
        QVERIFY(failed.contains("short-write"));
        QVERIFY(failed.contains("\"accepted_bytes\":20"));
        const auto stopped = port->output;
        QTest::qWait(1100);
        QCOMPARE(port->output, stopped);
#else
        QVERIFY(!action);
        auto *h = w.findChild<Nmea2000Handler *>();
        w.findChild<QAction *>("actionStart_Sending")->trigger();
        QVERIFY(h->sendTestPgn129026());
        QVERIFY(ApplicationLog::flush());
        QFile file(ApplicationLog::filePath(true));
        QVERIFY(file.open(QIODevice::ReadOnly));
        const auto data = file.readAll();
        QVERIFY(data.contains("nmea2000-message"));
        QVERIFY(!data.contains("serial-write"));
#endif
    }
    void setupStartStop() {
        {
            AppSettings s(APP_COMPANY, APP_NAME);
            s.clear();
            s.setValue("Nmea2000/Nmea2000Enabled", true);
            s.setValue("Nmea2000/InterfaceType", TransportCapabilities::ydnu);
            s.setValue("Nmea2000/YdnuPort", "memory");
            s.setValue("Nmea2000/YdnuTx", false); // Legacy profiles need no opt-in.
            s.setValue("Nmea2000/ActisensePort", "other");
        }
        auto *port = new MemoryYdnuPort;
        MainWindow w(nullptr, nullptr, nullptr, nullptr, {}, port);
        w.show();
        auto *start = w.findChild<QAction *>("actionStart_Sending");
        auto *h = w.findChild<Nmea2000Handler *>();
        QCOMPARE(port->output, activation);
        QVERIFY(start->isEnabled() && !start->isChecked());
        QVERIFY(!h->sendTestPgn129026());
        w.findChild<QAction *>("actionOpen_Setup_Form")->trigger();
        auto *setup = w.findChild<DialogSetup *>();
        QCOMPARE(setup->findChild<QComboBox *>("ydnuPort")->currentText(), QString("memory"));
        QVERIFY(!setup->findChild<QCheckBox *>("ydnuTx"));
#ifdef QT_DEBUG
        auto *ngt = setup->findChild<QCheckBox *>("ydnuDebugNgtTx");
        QVERIFY(ngt && !ngt->isChecked());
#else
        QVERIFY(!setup->findChild<QCheckBox *>("ydnuDebugNgtTx"));
#endif
        QVERIFY(QMetaObject::invokeMethod(setup, "on_pushButtonSave_clicked"));
        QVERIFY(start->isEnabled() && !start->isChecked());
        QCOMPARE(port->output, activation + activation);
        start->trigger();
        QVERIFY(start->isChecked());
        QVERIFY(h->sendTestPgn129026());
        const auto sent = port->output;
        QTest::keyClick(&w, Qt::Key_F12);
        QVERIFY(!start->isChecked());
        QVERIFY(!h->sendTestPgn129026());
        QCOMPARE(port->output, sent);
        AppSettings saved(APP_COMPANY, APP_NAME);
        QCOMPARE(saved.value("Nmea2000/ActisensePort").toString(), QString("other"));
    }
};
QTEST_MAIN(YdnuTests)
#include "ydnu_tests.moc"
