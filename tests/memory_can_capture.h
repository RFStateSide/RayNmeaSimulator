/*
 * RayNmeaSimulator - NMEA2000/NMEA0183 Marine Simulator
 *
 * Copyright (C) 2026 RF StateSide LLC
 *
 * This file is part of RayNmeaSimulator.
 *
 * RayNmeaSimulator is free software: you can redistribute it
 * and/or modify it under the terms of the GNU Affero General
 * Public License as published by the Free Software Foundation,
 * either version 3 of the License, or (at your option) any
 * later version.
 *
 * RayNmeaSimulator is distributed in the hope that it will
 * be useful, but WITHOUT ANY WARRANTY; without even the
 * implied warranty of MERCHANTABILITY or FITNESS FOR A
 * PARTICULAR PURPOSE. See the GNU Affero General Public
 * License for more details.
 *
 * You should have received a copy of the GNU Affero General
 * Public License along with RayNmeaSimulator.
 * If not, see <https://www.gnu.org/licenses/>.
 */

#pragma once
#include "nmea2000handler.h"
#include "transportcapabilities.h"

// The policy expectation must not silently follow a change to the Release gate.
#ifdef QT_DEBUG
static_assert(TransportCapabilities::experimentalActisenseTx);
#else
static_assert(!TransportCapabilities::experimentalActisenseTx);
#endif

// Exercise the application encoder independently of serial TX permission.
// Supplying this backend prevents SocketCanSession from opening an OS device.
class MemoryCanCapture final : public SocketCanBackend {
public:
    QList<tN2kMsg> messages;
    void configure(const SocketCanConfig &, std::function<void(const tN2kMsg &)>) override {}
    void service() override {}
    bool ready() const override { return true; }
    int openingError() const override { return 0; }
    bool send(const tN2kMsg &message) override { messages.append(message); return true; }
    bool close() override { return true; }
};
