// Copyright (C) 2026 RF StateSide LLC
// SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

#include "NMEA2000.h"

// Open() can return true while the controller is still starting. Its final
// stage initializes the heartbeat to 60 s with a 10 s offset. Apply our period
// once, before parsing any group functions that could change it again.
inline void serviceCanNode(tNMEA2000 &node)
{
    if (!node.IsOpen()) {
        if (!node.Open() || !node.IsOpen()) return;
#if !defined(N2K_NO_HEARTBEAT_SUPPORT)
        node.SetHeartbeatIntervalAndOffset(30000, node.GetHeartbeatOffset());
#endif
    }
    node.ParseMessages();
}
