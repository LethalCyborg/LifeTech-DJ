// LifeTech DJ (a modified version of Mixxx, https://mixxx.org)
// Copyright (C) 2026 LifeTech
// This program is free software; you can redistribute it and/or modify it under the terms of the
// GNU General Public License as published by the Free Software Foundation; either version 2 of the
// License, or (at your option) any later version. See the LICENSE file.
#pragma once

#include <functional>

#include "preferences/broadcastsettings.h"
#include "preferences/usersettings.h"

class QWidget;

namespace lifetech {

// Asked when the DJ presses ON AIR: "Which stream do you want to go live on?"
// Lists every broadcast connection that has a server (LifeTech streams and the
// DJ's own connections), enables the ticked ones and disables the rest.
// With exactly one connection it is used without asking. With none, the DJ is
// offered the LifeTech sign-in or the Live Broadcasting preferences.
// Returns false if the DJ cancelled (nothing is switched on).
bool chooseStreams(QWidget* parent,
        UserSettingsPointer pConfig,
        BroadcastSettingsPointer pBroadcastSettings,
        const std::function<void()>& openLifeTech,
        const std::function<void()>& openOwnServerSettings);

} // namespace lifetech
