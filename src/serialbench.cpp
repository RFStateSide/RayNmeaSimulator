// Copyright (C) 2026 RF StateSide LLC
// SPDX-License-Identifier: AGPL-3.0-or-later
#include <QtGlobal>
#ifdef QT_DEBUG
#include "mainwindow.h"
#include "applicationlog.h"
#include "nmeadevicediscovery.h"
#include "nmeasenderworker.h"
#include "transportcapabilities.h"
#include <QApplication>
#include <QCheckBox>
#include <QFormLayout>
#include <QSpinBox>
#include <QVBoxLayout>

namespace {
class SerialBench final : public QDialog {
public:
    SerialBench(QWidget *parent, const QString &gateway, const QString &port,
                std::function<bool(int, int)> submit)
        : QDialog(parent), send(std::move(submit))
    {
        setObjectName("serialBench");
        setWindowTitle(tr("Serial engine test (Debug)"));
        setAttribute(Qt::WA_DeleteOnClose);
        auto *layout = new QVBoxLayout(this);
        auto *form = new QFormLayout;
        layout->addLayout(form);
        auto *device = new QLabel(gateway + "   " + port, this);
        device->setTextFormat(Qt::PlainText);
        form->addRow(tr("Gateway"), device);
        form->addRow(tr("Message"), new QLabel(tr("127488  Engine parameters, rapid update"), this));
        engine.setObjectName("benchInstance");
        engine.setRange(0, 1);
        rpm.setObjectName("benchRpm");
        rpm.setRange(0, 16000);
        rpm.setValue(1500);
        form->addRow(tr("Engine instance"), &engine);
        form->addRow(tr("RPM"), &rpm);
        const auto options = ApplicationLog::options();
        const bool recording = ApplicationLog::recording() && options.rawCan && options.tx && options.nmea2000;
        form->addRow(tr("Binary TX log"), new QLabel(recording ? tr("Recording at open")
            : tr("Off at open. See Tools > Application Log."), this));
        auto *warning = new QLabel(tr("Normal Sending stays stopped. Each run uses zero boost and trim. "
            "Inspect CANable before repeating. An NGT-1 may repeat traffic after Stop. "
            "Disconnect it physically if unexpected traffic continues."), this);
        warning->setWordWrap(true);
        layout->addWidget(warning);
        arm.setObjectName("benchArm");
        arm.setText(tr("Isolated bench confirmed. Authorize one run."));
        layout->addWidget(&arm);
        auto *buttons = new QHBoxLayout;
        layout->addLayout(buttons);
        once.setObjectName("benchOnce");
        five.setObjectName("benchFive");
        once.setText(tr("Send Once"));
        five.setText(tr("Send 5 at 1 Hz"));
        auto *close = new QPushButton(tr("Close"), this);
        for (auto *button : {&once, &five, close}) {
            button->setAutoDefault(false);
            buttons->addWidget(button);
        }
        result.setObjectName("benchResult");
        result.setText(tr("No requests sent. F12 cancels pending requests."));
        layout->addWidget(&result);
        layout->addWidget(new QLabel(tr("Accepted writes do not confirm CAN delivery."), this));
        timer.setSingleShot(true);
        timer.setTimerType(Qt::PreciseTimer);
        connect(&timer, &QTimer::timeout, this, &SerialBench::tick);
        connect(&arm, &QCheckBox::toggled, this, &SerialBench::refresh);
        connect(&once, &QPushButton::clicked, this, [this] { start(1); });
        connect(&five, &QPushButton::clicked, this, [this] { start(5); });
        connect(close, &QPushButton::clicked, this, &QDialog::reject);
        refresh();
    }

    void done(int code) override
    {
        timer.stop();
        remaining = 0;
        QDialog::done(code);
    }

private:
    void refresh()
    {
        const bool idle = remaining == 0;
        engine.setEnabled(idle);
        rpm.setEnabled(idle);
        arm.setEnabled(idle);
        once.setEnabled(idle && arm.isChecked());
        five.setEnabled(idle && arm.isChecked());
    }

    void start(int count)
    {
        if (remaining || !arm.isChecked()) return;
        remaining = count;
        requested = accepted = 0;
        arm.setChecked(false);
        tick();
    }

    void tick()
    {
        if (!remaining || !isVisible()) return;
        ++requested;
        const bool ok = send(engine.value(), rpm.value());
        if (!remaining) return; // A synchronous fault or Stop closed the dialog.
        if (ok) ++accepted;
        result.setText(tr("Requested %1    Accepted %2").arg(requested).arg(accepted)
                       + (ok ? QString() : tr("    Stopped: request failed.")));
        remaining = ok ? remaining - 1 : 0;
        if (remaining) timer.start(1000);
        else refresh();
    }

    std::function<bool(int, int)> send;
    QSpinBox engine, rpm;
    QCheckBox arm;
    QPushButton once, five;
    QLabel result;
    QTimer timer;
    int remaining = 0, requested = 0, accepted = 0;
};
} // namespace

void MainWindow::openSerialBench()
{
    if (serialBench) return;
    const bool ydnu = nmea2000InterfaceType == TransportCapabilities::ydnu;
    const auto ready = [this, ydnu] {
        return !stoppingSending && !sendingRequested && !nmeaSenderWorker->isSending()
            && applicationMode == Sender && !QApplication::arguments().contains("--no-nmea")
            && !nmea2000Handler->routeServiceActive() && !nmea2000Handler->deviceDiscovery()->busy()
            && nmea2000SendingReady()
            && (ydnu ? nmea2000InterfaceType == TransportCapabilities::ydnu
                     : nmea2000InterfaceType == "Actisense" && actisensePreamble == "0x94");
    };
    if (!ready()) {
        ShowStatusBarMessage(tr("Stop Sending. Select Generate and an open TX-enabled YDNU-02 or Actisense (0x94)."), 8000);
        return;
    }
    auto *session = nmea2000Handler->ydnu();
    auto *dialog = new SerialBench(this, ydnu ? session->transportName() : nmea2000InterfaceType,
        ydnu ? ydnuPort : actisensePort, [this, ready, ydnu, session](int index, int speed) {
            if (!serialBench || !ready()) return false;
            unsigned char instance = static_cast<unsigned char>(index);
            double rpm = speed, boost = 0;
            int trim = 0;
            if (ydnu) session->authorize(true);
            const bool ok = nmea2000Handler->SendPgn127488(instance, rpm, boost, trim);
            if (ydnu) session->finishDiagnosticWrite();
            return ok;
        });
    serialBench = dialog;
    connect(dialog, &QDialog::finished, this, [this, dialog] {
        // WA_DeleteOnClose is deferred. Disconnect before handler shutdown
        // can notify an already closed dialog after the worker is destroyed.
        disconnect(nmea2000Handler, nullptr, dialog, nullptr);
        serialBench = nullptr;
        updateSendingAvailability();
    });
    connect(nmea2000Handler, &Nmea2000Handler::TransmitError, dialog, &QDialog::reject);
    connect(nmea2000Handler, &Nmea2000Handler::InterfaceStateChanged, dialog, [dialog, ready] {
        if (!ready()) dialog->reject();
    });
    updateSendingAvailability();
    dialog->open();
}
#endif
