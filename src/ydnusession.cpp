// Copyright (C) 2026 RF StateSide LLC
// SPDX-License-Identifier: AGPL-3.0-or-later
#include "ydnusession.h"
#include "transportcapabilities.h"
#include "applicationlog.h"
#include <QFileInfo>
#include <QSerialPortInfo>
#include <algorithm>

bool YdnuPort::isActisense(const QString &path) const
{
    const auto resolved = QFileInfo(path).canonicalFilePath();
    for (const auto &info : QSerialPortInfo::availablePorts()) {
        if (info.portName().compare(portName(), Qt::CaseInsensitive) != 0
            && (resolved.isEmpty() || resolved != info.systemLocation())) continue;
        if ((info.vendorIdentifier() == 0x0403 && info.productIdentifier() == 0xd9aa)
            || info.description().contains("Actisense", Qt::CaseInsensitive)
            || info.manufacturer().contains("Actisense", Qt::CaseInsensitive)) return true;
    }
    return false;
}

YdnuSession::YdnuSession(QObject *parent, YdnuPort *ownedPort)
    : QObject(parent), port(ownedPort ? ownedPort : new YdnuPort), identity(TransportCapabilities::ydnu)
{
    port->setParent(this);
    connect(port, &QSerialPort::readyRead, this, &YdnuSession::readFrames);
    connect(port, &QSerialPort::errorOccurred, this, [this](QSerialPort::SerialPortError error) {
        if (active && error != QSerialPort::NoError)
            fail(tr("Serial error: %1").arg(port->errorString()));
    });
}

YdnuSession::~YdnuSession() { disconnectPort(); }

void YdnuSession::disconnectPort()
{
    active = txAllowed = authorized = false;
    parser.reset();
    if (port->isOpen()) {
        port->setDtr(false);
        port->close();
    }
}

void YdnuSession::close()
{
    disconnectPort();
    state = tr("YDNU-02 disconnected");
    emit changed();
}

bool YdnuSession::fail(const QString &reason)
{
    disconnectPort();
    state = tr("YDNU-02: %1").arg(reason);
    emit failed(state);
    emit changed();
    return false;
}

bool YdnuSession::open(const QString &name, bool allowDebugNgtTx)
{
    disconnectPort();
    identity = TransportCapabilities::ydnu;
    if (name.trimmed().isEmpty() || name == "None")
        return fail(tr("Select a USB port in Setup."));
    port->setPortName(name);
    const bool actisense = port->isActisense(name);
    if (actisense && !TransportCapabilities::experimentalActisenseTx)
        return fail(tr("Actisense device detected. Select Actisense for receive-only operation."));
    if (!port->setBaudRate(115200) || !port->setDataBits(QSerialPort::Data8)
        || !port->setParity(QSerialPort::NoParity) || !port->setStopBits(QSerialPort::OneStop)
        || !port->setFlowControl(QSerialPort::NoFlowControl)
        || !port->open(QIODevice::ReadWrite) || !port->setDtr(true))
        return fail(tr("Cannot open port or assert DTR: %1").arg(port->errorString()));

    // YDNU-02 manual X, Table 1. Select N2K during AUTO detection without
    // issuing a persistent MODE command or changing the gateway SILENT flag.
    const auto activation = QByteArray::fromHex("1002a103110200491003");
    if (port->write(activation) != activation.size())
        return fail(tr("N2K activation write failed."));
    active = true;
    txAllowed = !actisense || allowDebugNgtTx;
    identity = actisense ? QStringLiteral("NGT-1 on YDNU-02 path (Debug)") : TransportCapabilities::ydnu;
    qInfo().noquote() << identity << "binary session opened, TX permitted:" << txAllowed;
    state = identity + (txAllowed ? tr(" port open (TX available)")
                               : tr(" port open (receive only)"));
    emit changed();
    return true;
}

void YdnuSession::authorize(bool enable)
{
    const bool revoke = authorized && !enable;
    authorized = enable && canStart();
    if (revoke && connected() && port->bytesToWrite() > 0)
        port->clear(QSerialPort::Output);
}

bool YdnuSession::send(const tN2kMsg &msg)
{
    if (!authorized || !canStart()) return false;
    static_assert(tN2kMsg::MaxDataLen == ActisenseCodec::MaxPayload);
    if (!msg.PGN || msg.PGN > 0x3ffffUL || msg.Priority > 7
        || msg.DataLen < 1 || msg.DataLen > tN2kMsg::MaxDataLen) return false;
    ActisenseCodec::Message request;
    request.priority = msg.Priority;
    request.pgn = msg.PGN;
    request.destination = msg.Destination;
    request.length = msg.DataLen;
    std::copy_n(msg.Data, msg.DataLen, request.data.begin());
    // Compact BST-94 request: the gateway supplies source and time.
    const auto frame = ActisenseCodec::encode(request, 0x94);
    if (port->bytesToWrite() > 16384) return fail(tr("Output backlog. Reconnect in Setup."));
    const auto size = static_cast<qint64>(frame.size);
    if (!size) return false;
    const auto *bytes = reinterpret_cast<const char *>(frame.bytes.data());
    const auto written = port->write(bytes, size);
#ifdef QT_DEBUG
    ApplicationLog::serialWrite(identity, msg.PGN, QByteArray::fromRawData(bytes, size), written);
#endif
    if (written != size) {
        if (active) fail(tr("Incomplete write. Reconnect in Setup."));
        return false;
    }
    return connected();
}

void YdnuSession::readFrames()
{
    char bytes[4096];
    while (connected() && port->bytesAvailable() > 0) {
        const auto count = port->read(bytes, sizeof bytes);
        if (count < 0 && active) fail(tr("Serial read failed."));
        if (count <= 0) return;
        ActisenseCodec::Message frame;
        for (qint64 i = 0; i < count && active; ++i) {
            if (!parser.feed(static_cast<unsigned char>(bytes[i]), frame) || !frame.length) continue;
            tN2kMsg msg;
            msg.Priority = frame.priority;
            msg.PGN = frame.pgn;
            msg.Destination = frame.destination;
            msg.Source = frame.source;
            msg.MsgTime = frame.timestamp;
            msg.DataLen = static_cast<int>(frame.length);
            std::copy_n(frame.data.begin(), frame.length, msg.Data);
            emit received(msg);
        }
    }
}
