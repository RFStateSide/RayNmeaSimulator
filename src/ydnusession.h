// Copyright (C) 2026 RF StateSide LLC
// SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

#include <QSerialPort>
#include "N2kMsg.h"
#include "actisensecodec.h"

class YdnuPort : public QSerialPort {
public:
    virtual bool isActisense(const QString &path) const;
    virtual bool setDtr(bool enabled) { return setDataTerminalReady(enabled); }
};

class YdnuSession final : public QObject {
    Q_OBJECT
public:
    explicit YdnuSession(QObject *parent, YdnuPort *ownedPort = nullptr);
    ~YdnuSession() override;
    bool open(const QString &name, bool allowDebugNgtTx = false);
    void close();
    bool connected() const { return active && port->isOpen(); }
    bool canStart() const { return connected() && txAllowed; }
    QString transportName() const { return identity; }
    QString status() const { return state; }
    void authorize(bool enable);
#ifdef QT_DEBUG
    // Revoke immediately without purging the one frame just queued to Qt.
    void finishDiagnosticWrite() { authorized = false; }
#endif
    bool send(const tN2kMsg &msg);

signals:
    void received(const tN2kMsg &msg);
    void changed();
    void failed(const QString &reason);

private:
    void readFrames();
    bool fail(const QString &reason);
    void disconnectPort();
    YdnuPort *port;
    ActisenseCodec::Parser parser;
    QString identity;
    QString state = tr("YDNU-02 disconnected");
    bool active = false;
    bool txAllowed = false;
    bool authorized = false;
};
