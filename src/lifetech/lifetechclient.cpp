// LifeTech DJ (a modified version of Mixxx, https://mixxx.org)
// Copyright (C) 2026 LifeTech
// This program is free software; you can redistribute it and/or modify it under the terms of the
// GNU General Public License as published by the Free Software Foundation; either version 2 of the
// License, or (at your option) any later version. See the LICENSE file.
#include "lifetech/lifetechclient.h"

#include <QApplication>
#include <QDateTime>
#include <QEventLoop>
#include <QHostInfo>
#include <QTimer>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QNetworkAccessManager>
#include <QNetworkReply>
#include <QNetworkRequest>
#include <QSysInfo>

#include "broadcast/defs_broadcast.h"
#include "moc_lifetechclient.cpp"
#include "recording/defs_recording.h"
#include "util/logger.h"
#include "util/versionstore.h"

namespace lifetech {

namespace {

const mixxx::Logger kLogger("LifeTech");

const QString kGroup = QStringLiteral("[LifeTech]");
const ConfigKey kApiUrlKey(kGroup, QStringLiteral("ApiUrl"));
const ConfigKey kTokenKey(kGroup, QStringLiteral("Token"));
const ConfigKey kUsernameKey(kGroup, QStringLiteral("Username"));
const ConfigKey kSelectedKey(kGroup, QStringLiteral("Selected"));
const ConfigKey kAskOnAirKey(kGroup, QStringLiteral("AskOnAir"));

const QString kDefaultApiUrl = QStringLiteral("https://streams.lifetech.systems");
const QString kProfilePrefix = QStringLiteral("LifeTech ");
constexpr int kTimeoutMs = 20000;

QString deviceName() {
    QString host = QHostInfo::localHostName();
    if (host.isEmpty()) {
        host = QSysInfo::machineHostName();
    }
    return QStringLiteral("%1 on %2").arg(VersionStore::applicationName(), host);
}

} // namespace

Client::Client(UserSettingsPointer pConfig,
        BroadcastSettingsPointer pBroadcastSettings,
        QObject* parent)
        : QObject(parent),
          m_pConfig(pConfig),
          m_pBroadcastSettings(pBroadcastSettings),
          m_pNetwork(new QNetworkAccessManager(this)) {
}

bool Client::isSignedIn() const {
    return !m_pConfig->getValueString(kTokenKey).isEmpty();
}

QString Client::username() const {
    return m_pConfig->getValueString(kUsernameKey);
}

QStringList Client::selectedPorts() const {
    QStringList ports;
    const QStringList saved =
            m_pConfig->getValueString(kSelectedKey).split(QChar(','), Qt::SkipEmptyParts);
    for (const QString& entry : saved) {
        bool isNumber = false;
        entry.toInt(&isNumber);
        if (isNumber) {
            ports << entry;
            continue;
        }
        // Early test builds saved stream ids instead of ports.
        for (const Stream& stream : m_streams) {
            if (stream.id == entry) {
                ports << QString::number(stream.port);
            }
        }
    }
    return ports;
}

void Client::setSelectedPorts(const QStringList& ports) {
    m_pConfig->setValue(kSelectedKey, ports.join(QChar(',')));
}

bool Client::askOnAir() const {
    return m_pConfig->getValue(kAskOnAirKey, true);
}

void Client::setAskOnAir(bool ask) {
    m_pConfig->setValue(kAskOnAirKey, ask);
}

QString Client::profileNameFor(int port) {
    return kProfilePrefix + QString::number(port);
}

bool Client::isLifeTechProfile(const QString& profileName) {
    return profileName.startsWith(kProfilePrefix);
}

BroadcastProfilePtr Client::profileFor(const Stream& stream) const {
    return m_pBroadcastSettings ? m_pBroadcastSettings->profileByName(profileNameFor(stream.port))
                                : BroadcastProfilePtr();
}

QString Client::apiUrl(const QString& action) const {
    QString base = m_pConfig->getValue(kApiUrlKey, kDefaultApiUrl).trimmed();
    while (base.endsWith(QChar('/'))) {
        base.chop(1);
    }
    return base + QStringLiteral("/api/broadcaster/v1/") + action;
}

QNetworkReply* Client::post(const QString& action, const QByteArray& body, bool withToken) {
    if (m_pPending) {
        m_pPending->abort();
    }
    QNetworkRequest request{QUrl(apiUrl(action))};
    request.setHeader(QNetworkRequest::ContentTypeHeader, QStringLiteral("application/json"));
    request.setHeader(QNetworkRequest::UserAgentHeader,
            QStringLiteral("LifeTechDJ/%1").arg(VersionStore::version()));
    request.setTransferTimeout(kTimeoutMs);
    if (withToken) {
        request.setRawHeader("Authorization",
                "Bearer " + m_pConfig->getValueString(kTokenKey).toUtf8());
    }
    QNetworkReply* pReply = m_pNetwork->post(request, body);
    m_pPending = pReply;
    emit busyChanged(true);
    return pReply;
}

void Client::signIn(const QString& username, const QString& password) {
    const QJsonObject body{
            {QStringLiteral("username"), username.trimmed()},
            {QStringLiteral("password"), password},
            {QStringLiteral("device"), deviceName()},
    };
    QNetworkReply* pReply = post(QStringLiteral("login"),
            QJsonDocument(body).toJson(QJsonDocument::Compact),
            false);
    connect(pReply, &QNetworkReply::finished, this, [this, pReply]() {
        handleReply(pReply, true);
    });
}

void Client::refresh(bool recheck) {
    if (!isSignedIn()) {
        return;
    }
    QNetworkReply* pReply = post(QStringLiteral("streams"),
            recheck ? QByteArrayLiteral("{\"recheck\":true}") : QByteArrayLiteral("{}"),
            true);
    connect(pReply, &QNetworkReply::finished, this, [this, pReply]() {
        handleReply(pReply, false);
    });
}

void Client::refreshAndWait(int timeoutMs) {
    if (!isSignedIn()) {
        return;
    }
    QEventLoop loop;
    QTimer::singleShot(timeoutMs, &loop, &QEventLoop::quit);
    connect(this, &Client::busyChanged, &loop, [&loop](bool busy) {
        if (!busy) {
            loop.quit();
        }
    });
    QApplication::setOverrideCursor(Qt::WaitCursor);
    refresh(true);
    if (m_pPending) {
        loop.exec(QEventLoop::ExcludeUserInputEvents);
    }
    QApplication::restoreOverrideCursor();
}

void Client::slotConnectionStatusChanged(int status) {
    if (status != BroadcastProfile::STATUS_FAILURE || !isSignedIn() || m_pPending) {
        return;
    }
    const qint64 now = QDateTime::currentMSecsSinceEpoch();
    if (now - m_lastFailureRefreshMs < 60000) {
        return;
    }
    m_lastFailureRefreshMs = now;
    kLogger.info() << "A LifeTech connection failed; checking for a changed DJ password";
    refresh(true);
}

void Client::signOut() {
    if (isSignedIn()) {
        // Tell the panel to forget this computer; no need to wait for the answer.
        QNetworkReply* pReply = post(QStringLiteral("logout"), QByteArrayLiteral("{}"), true);
        connect(pReply, &QNetworkReply::finished, pReply, &QObject::deleteLater);
        m_pPending = nullptr;
        emit busyChanged(false);
    }
    clearAccount();
    emit signedOut(QString());
}

void Client::clearAccount() {
    m_pConfig->setValue(kTokenKey, QString());
    m_streams.clear();
    if (m_pBroadcastSettings) {
        // Remove the LifeTech connections, which hold the DJ passwords.
        const QList<BroadcastProfilePtr> profiles = m_pBroadcastSettings->profiles();
        for (const BroadcastProfilePtr& profile : profiles) {
            if (isLifeTechProfile(profile->getProfileName())) {
                m_pBroadcastSettings->removeProfile(profile->getProfileName());
            }
        }
    }
    emit streamsChanged();
}

void Client::handleReply(QNetworkReply* pReply, bool isSignIn) {
    pReply->deleteLater();
    if (m_pPending == pReply) {
        m_pPending = nullptr;
    }
    emit busyChanged(false);
    if (pReply->error() == QNetworkReply::OperationCanceledError) {
        return;
    }

    const int status = pReply->attribute(QNetworkRequest::HttpStatusCodeAttribute).toInt();
    const QJsonObject json = QJsonDocument::fromJson(pReply->readAll()).object();
    const QString message = json.value(QStringLiteral("message")).toString();

    if (json.value(QStringLiteral("signedOut")).toBool()) {
        kLogger.info() << "The panel signed this computer out";
        clearAccount();
        emit signedOut(message);
        return;
    }
    if (!json.value(QStringLiteral("ok")).toBool()) {
        if (!message.isEmpty()) {
            emit failed(message);
        } else if (pReply->error() != QNetworkReply::NoError && status == 0) {
            emit failed(tr("Can't reach LifeTech. Check your internet connection and try again."));
        } else {
            emit failed(tr("Something went wrong (error %1). Try again in a minute.").arg(status));
        }
        return;
    }

    if (isSignIn) {
        m_pConfig->setValue(kTokenKey, json.value(QStringLiteral("token")).toString());
    }
    m_pConfig->setValue(kUsernameKey, json.value(QStringLiteral("username")).toString());
    parseStreams(json.value(QStringLiteral("streams")).toArray());
    if (isSignIn) {
        // First sign-in on this computer: with a single usable stream, tick it. With several,
        // tick none, so the DJ picks where to go live (ON AIR asks).
        if (selectedPorts().isEmpty()) {
            QStringList ports;
            for (const Stream& stream : std::as_const(m_streams)) {
                if (stream.usable) {
                    ports << QString::number(stream.port);
                }
            }
            if (ports.size() == 1) {
                setSelectedPorts(ports);
            }
        }
        emit signedIn(username());
    }
    applyToBroadcastSettings();
    emit streamsChanged();
}

void Client::parseStreams(const QJsonArray& list) {
    m_streams.clear();
    for (const QJsonValue& value : list) {
        const QJsonObject o = value.toObject();
        Stream s;
        s.id = o.value(QStringLiteral("id")).toString();
        s.port = o.value(QStringLiteral("port")).toInt();
        s.title = o.value(QStringLiteral("title")).toString();
        s.serverType = o.value(QStringLiteral("serverType")).toString();
        s.protocol = o.value(QStringLiteral("protocol")).toString();
        s.host = o.value(QStringLiteral("host")).toString();
        s.mount = o.value(QStringLiteral("mount")).toString();
        s.login = o.value(QStringLiteral("login")).toString();
        s.password = o.value(QStringLiteral("password")).toString();
        s.bitrate = o.value(QStringLiteral("bitrate")).toInt(128);
        s.autoDj = o.value(QStringLiteral("autoDj")).toBool();
        s.usable = o.value(QStringLiteral("usable")).toBool();
        s.reason = o.value(QStringLiteral("reason")).toString();
        if (s.id.isEmpty() || s.port <= 0) {
            continue;
        }
        m_streams.append(s);
    }
    kLogger.info() << "Account has" << m_streams.size() << "stream(s)";
}

void Client::applyToBroadcastSettings() {
    if (!m_pBroadcastSettings) {
        return;
    }
    const QStringList selected = selectedPorts();
    QStringList wanted;

    for (const Stream& stream : std::as_const(m_streams)) {
        if (!stream.usable) {
            continue;
        }
        const QString name = profileNameFor(stream.port);
        wanted << name;
        BroadcastProfilePtr profile = m_pBroadcastSettings->profileByName(name);
        if (!profile) {
            profile = BroadcastProfilePtr(new BroadcastProfile(name));
            if (!m_pBroadcastSettings->addAndSaveProfile(profile)) {
                kLogger.warning() << "Can't add a connection for port" << stream.port
                                  << "(Mixxx allows" << BROADCAST_MAX_CONNECTIONS << ")";
                continue;
            }
        }
        const bool icecast = stream.protocol == QStringLiteral("icecast2");
        profile->setHost(stream.host);
        profile->setPort(stream.port);
        profile->setServertype(icecast ? BROADCAST_SERVER_ICECAST2 : BROADCAST_SERVER_SHOUTCAST);
        profile->setLogin(icecast ? stream.login : QString());
        profile->setMountPoint(icecast ? stream.mount : QString());
        profile->setPassword(stream.password);
        profile->setFormat(ENCODING_MP3);
        profile->setBitrate(stream.bitrate);
        profile->setChannels(2);
        profile->setStreamName(stream.title);
        profile->setStreamPublic(false);
        profile->setEnableMetadata(true);
        profile->setEnableReconnect(true);
        profile->setEnabled(selected.contains(QString::number(stream.port)));
        connect(profile.data(),
                &BroadcastProfile::connectionStatusChanged,
                this,
                &Client::slotConnectionStatusChanged,
                Qt::UniqueConnection);
    }

    const QList<BroadcastProfilePtr> profiles = m_pBroadcastSettings->profiles();
    for (const BroadcastProfilePtr& profile : profiles) {
        const QString name = profile->getProfileName();
        if (isLifeTechProfile(name)) {
            // Connections for streams that are gone, expired or suspended.
            if (!wanted.contains(name)) {
                m_pBroadcastSettings->removeProfile(name);
            }
        } else if (profile->getEnabled() && profile->getHost().trimmed().isEmpty()) {
            // Mixxx's empty starter connection ("Connection 1") would only fail with an error.
            profile->setEnabled(false);
        }
    }
    m_pBroadcastSettings->saveAll();
}

} // namespace lifetech
