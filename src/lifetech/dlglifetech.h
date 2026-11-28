// LifeTech DJ (a modified version of Mixxx, https://mixxx.org)
// Copyright (C) 2026 LifeTech
// This program is free software; you can redistribute it and/or modify it under the terms of the
// GNU General Public License as published by the Free Software Foundation; either version 2 of the
// License, or (at your option) any later version. See the LICENSE file.
#pragma once

#include <QDialog>
#include <memory>

#include "lifetech/lifetechclient.h"

class BroadcastManager;
class QCheckBox;
class QLabel;
class QLineEdit;
class QListWidget;
class QPushButton;
class QStackedWidget;
class QTimer;

namespace lifetech {

// "Go Live" window: sign in with the LifeTech avatar name and panel password,
// tick the streams to broadcast to, press Go Live. Mixxx's own broadcast
// connections are filled in by Client, so there is nothing to type in.
class DlgLifeTech : public QDialog {
    Q_OBJECT
  public:
    DlgLifeTech(QWidget* parent,
            Client* pClient,
            std::shared_ptr<BroadcastManager> pBroadcastManager);

  signals:
    // "Use my own server": open Preferences → Live Broadcasting.
    void ownServerRequested();

  protected:
    void showEvent(QShowEvent* event) override;

  private slots:
    void slotSignIn();
    void slotSignedIn();
    void slotSignedOut(const QString& message);
    void slotFailed(const QString& message);
    void slotBusy(bool busy);
    void slotStreamsChanged();
    void slotSelectionChanged();
    void slotGoLive();
    void slotUpdateStatus();

  private:
    void showPage();
    bool isLive() const;
    QString statusText(const Stream& stream) const;

    Client* m_pClient;
    std::shared_ptr<BroadcastManager> m_pBroadcastManager;

    QStackedWidget* m_pPages;
    // sign-in page
    QLineEdit* m_pUsername;
    QLineEdit* m_pPassword;
    QPushButton* m_pSignIn;
    QLabel* m_pSignInMessage;
    // streams page
    QLabel* m_pAccount;
    QListWidget* m_pStreams;
    QLabel* m_pStreamsMessage;
    QPushButton* m_pRefresh;
    QPushButton* m_pSignOut;
    QPushButton* m_pGoLive;
    QTimer* m_pStatusTimer;
    bool m_filling = false;
};

} // namespace lifetech
