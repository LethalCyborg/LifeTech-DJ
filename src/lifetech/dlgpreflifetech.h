// LifeTech DJ (a modified version of Mixxx, https://mixxx.org)
// Copyright (C) 2026 LifeTech
// This program is free software; you can redistribute it and/or modify it under the terms of the
// GNU General Public License as published by the Free Software Foundation; either version 2 of the
// License, or (at your option) any later version. See the LICENSE file.
#pragma once

#include "preferences/dialog/dlgpreferencepage.h"

class QCheckBox;
class QLabel;
class QListWidget;
class QPushButton;

namespace lifetech {

class Client;

// Preferences → LifeTech: who is signed in, the account's streams (tick the
// ones ON AIR uses), Refresh, Sign in / Sign out, and whether ON AIR asks which
// stream to use. Signing in is optional: without it LifeTech DJ works like Mixxx.
class DlgPrefLifeTech : public DlgPreferencePage {
    Q_OBJECT
  public:
    DlgPrefLifeTech(QWidget* pParent, Client* pClient);

  signals:
    void signInRequested();
    void ownServerRequested();

  public slots:
    void slotUpdate() override;
    void slotApply() override;
    void slotResetToDefaults() override;

  private slots:
    void slotRefreshView();
    void slotSelectionChanged();

  private:
    Client* m_pClient;
    QLabel* m_pAccount;
    QListWidget* m_pStreams;
    QLabel* m_pMessage;
    QPushButton* m_pSignIn;
    QPushButton* m_pRefresh;
    QPushButton* m_pSignOut;
    QCheckBox* m_pAskOnAir;
    bool m_filling = false;
};

} // namespace lifetech
