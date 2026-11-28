// LifeTech DJ (a modified version of Mixxx, https://mixxx.org)
// Copyright (C) 2026 LifeTech
// This program is free software; you can redistribute it and/or modify it under the terms of the
// GNU General Public License as published by the Free Software Foundation; either version 2 of the
// License, or (at your option) any later version. See the LICENSE file.
#pragma once

#include <QJsonArray>
#include <QList>
#include <QObject>
#include <QPointer>
#include <QString>

#include "preferences/broadcastsettings.h"
#include "preferences/usersettings.h"

class QNetworkAccessManager;
class QNetworkReply;

namespace lifetech {

// One stream of the signed-in account, as the LifeTech panel sends it
// (panel: imports/api/server/broadcaster.js).
struct Stream {
    QString id;
    int port = 0;
    QString title;
    QString serverType; // as the panel shows it: ShoutCast, ShoutCast2, IceCast
    QString protocol;   // what Mixxx speaks: "shoutcast" or "icecast2"
    QString host;
    QString mount;
    QString login;
    QString password;
    int bitrate = 128;
    bool autoDj = false;
    bool usable = false;
    QString reason; // why it can't be used (expired, suspended)
};

// Signs in to the LifeTech panel with the avatar name and panel password, keeps
// only the token it gets back, and turns the account's streams into Mixxx
// broadcast connections named "LifeTech <port>".
class Client : public QObject {
    Q_OBJECT
  public:
    Client(UserSettingsPointer pConfig,
            BroadcastSettingsPointer pBroadcastSettings,
            QObject* parent = nullptr);

    bool isSignedIn() const;
    QString username() const;
    const QList<Stream>& streams() const {
        return m_streams;
    }

    // Ports of the streams ticked to go live on (also set by the ON AIR picker).
    QStringList selectedPorts() const;
    void setSelectedPorts(const QStringList& ports);

    // Whether pressing ON AIR asks which stream(s) to use (default yes).
    bool askOnAir() const;
    void setAskOnAir(bool ask);

    // The connection Mixxx uses for this stream (null if not set up).
    BroadcastProfilePtr profileFor(const Stream& stream) const;

    static QString profileNameFor(int port);
    static bool isLifeTechProfile(const QString& profileName);

    // Fetches the streams again and waits (up to timeoutMs) for the answer, so a password
    // changed in the panel or in MediaCP is picked up right before going live.
    void refreshAndWait(int timeoutMs);

  public slots:
    void signIn(const QString& username, const QString& password);
    // recheck: also ask the panel to re-read the DJ passwords from MediaCP right now.
    void refresh(bool recheck = false);
    void signOut();
    // Creates/updates the LifeTech connections from the stream list: the
    // selected, usable streams are enabled, the rest disabled; connections for
    // streams the account no longer has are removed.
    void applyToBroadcastSettings();

  signals:
    void busyChanged(bool busy);
    void signedIn(const QString& username);
    void signedOut(const QString& message);
    void streamsChanged();
    void failed(const QString& message);

  private slots:
    // A LifeTech connection failed: the DJ password may have changed, so fetch it again
    // (at most once a minute); the connection then retries with the new one.
    void slotConnectionStatusChanged(int status);

  private:
    QString apiUrl(const QString& action) const;
    QNetworkReply* post(const QString& action, const QByteArray& body, bool withToken);
    void handleReply(QNetworkReply* pReply, bool isSignIn);
    void parseStreams(const QJsonArray& list);
    void clearAccount();

    UserSettingsPointer m_pConfig;
    BroadcastSettingsPointer m_pBroadcastSettings;
    QNetworkAccessManager* m_pNetwork;
    QList<Stream> m_streams;
    QPointer<QNetworkReply> m_pPending;
    qint64 m_lastFailureRefreshMs = 0;
};

} // namespace lifetech
