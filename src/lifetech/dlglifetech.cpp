// LifeTech DJ (a modified version of Mixxx, https://mixxx.org)
// Copyright (C) 2026 LifeTech
// This program is free software; you can redistribute it and/or modify it under the terms of the
// GNU General Public License as published by the Free Software Foundation; either version 2 of the
// License, or (at your option) any later version. See the LICENSE file.
#include "lifetech/dlglifetech.h"

#include <QDesktopServices>
#include <QFormLayout>
#include <QHBoxLayout>
#include <QLabel>
#include <QLineEdit>
#include <QListWidget>
#include <QPushButton>
#include <QStackedWidget>
#include <QTimer>
#include <QUrl>
#include <QVBoxLayout>

#include "broadcast/broadcastmanager.h"
#include "moc_dlglifetech.cpp"

namespace lifetech {

namespace {
const QString kPanelUrl = QStringLiteral("https://streams.lifetech.systems/");
constexpr int kIdRole = Qt::UserRole + 1;

QLabel* wrapLabel(const QString& text = QString()) {
    auto* pLabel = new QLabel(text);
    pLabel->setWordWrap(true);
    return pLabel;
}
} // namespace

DlgLifeTech::DlgLifeTech(QWidget* parent,
        Client* pClient,
        std::shared_ptr<BroadcastManager> pBroadcastManager)
        : QDialog(parent),
          m_pClient(pClient),
          m_pBroadcastManager(std::move(pBroadcastManager)),
          m_pStatusTimer(new QTimer(this)) {
    setWindowTitle(tr("LifeTech Go Live"));
    setMinimumWidth(640);

    m_pPages = new QStackedWidget(this);

    // ---- sign in -------------------------------------------------------------------------
    auto* pSignInPage = new QWidget;
    auto* pSignInLayout = new QVBoxLayout(pSignInPage);
    auto* pTitle = wrapLabel(QStringLiteral("<h2>%1</h2>").arg(tr("Sign in to LifeTech")));
    pSignInLayout->addWidget(pTitle);
    pSignInLayout->addWidget(wrapLabel(
            tr("Use your avatar name and your LifeTech panel password. Your streams are "
               "set up for you: no server, port or password to type in.")));
    auto* pForm = new QFormLayout;
    m_pUsername = new QLineEdit;
    m_pUsername->setPlaceholderText(tr("Avatar name"));
    m_pPassword = new QLineEdit;
    m_pPassword->setEchoMode(QLineEdit::Password);
    m_pPassword->setPlaceholderText(tr("Panel password"));
    pForm->addRow(tr("Avatar name"), m_pUsername);
    pForm->addRow(tr("Password"), m_pPassword);
    pSignInLayout->addLayout(pForm);
    m_pSignInMessage = wrapLabel();
    m_pSignInMessage->setStyleSheet(QStringLiteral("color: #e06c75;"));
    pSignInLayout->addWidget(m_pSignInMessage);
    auto* pHelp = wrapLabel(QStringLiteral("<a href=\"%1\">%2</a>")
                    .arg(kPanelUrl,
                            tr("No password yet, or forgot it? Open the LifeTech panel")));
    pHelp->setOpenExternalLinks(true);
    pSignInLayout->addWidget(pHelp);
    pSignInLayout->addWidget(wrapLabel(
            tr("Not with LifeTech? You don't need an account: LifeTech DJ works like Mixxx, "
               "and you can broadcast to your own Shoutcast or Icecast server.")));
    pSignInLayout->addStretch();
    m_pSignIn = new QPushButton(tr("Sign in"));
    m_pSignIn->setDefault(true);
    auto* pOwnServer = new QPushButton(tr("Use my own server"));
    auto* pSkip = new QPushButton(tr("Not now"));
    connect(pOwnServer, &QPushButton::clicked, this, [this]() {
        hide();
        emit ownServerRequested();
    });
    connect(pSkip, &QPushButton::clicked, this, &QDialog::reject);
    auto* pSignInButtons = new QHBoxLayout;
    pSignInButtons->addWidget(pSkip);
    pSignInButtons->addWidget(pOwnServer);
    pSignInButtons->addStretch();
    pSignInButtons->addWidget(m_pSignIn);
    pSignInLayout->addLayout(pSignInButtons);
    m_pPages->addWidget(pSignInPage);

    // ---- streams -------------------------------------------------------------------------
    auto* pStreamsPage = new QWidget;
    auto* pStreamsLayout = new QVBoxLayout(pStreamsPage);
    m_pAccount = wrapLabel();
    pStreamsLayout->addWidget(m_pAccount);
    pStreamsLayout->addWidget(wrapLabel(tr("Tick the streams to broadcast to, then press Go Live.")));
    m_pStreams = new QListWidget;
    m_pStreams->setSelectionMode(QAbstractItemView::NoSelection);
    m_pStreams->setMinimumHeight(180);
    pStreamsLayout->addWidget(m_pStreams);
    m_pStreamsMessage = wrapLabel();
    pStreamsLayout->addWidget(m_pStreamsMessage);
    auto* pStreamButtons = new QHBoxLayout;
    m_pSignOut = new QPushButton(tr("Sign out"));
    m_pRefresh = new QPushButton(tr("Refresh"));
    m_pGoLive = new QPushButton(tr("Go Live"));
    m_pGoLive->setMinimumWidth(140);
    pStreamButtons->addWidget(m_pSignOut);
    pStreamButtons->addWidget(m_pRefresh);
    pStreamButtons->addStretch();
    pStreamButtons->addWidget(m_pGoLive);
    pStreamsLayout->addLayout(pStreamButtons);
    m_pPages->addWidget(pStreamsPage);

    auto* pLayout = new QVBoxLayout(this);
    pLayout->addWidget(m_pPages);

    connect(m_pSignIn, &QPushButton::clicked, this, &DlgLifeTech::slotSignIn);
    connect(m_pPassword, &QLineEdit::returnPressed, this, &DlgLifeTech::slotSignIn);
    connect(m_pRefresh, &QPushButton::clicked, m_pClient, [this]() { m_pClient->refresh(true); });
    connect(m_pSignOut, &QPushButton::clicked, this, [this]() {
        if (isLive()) {
            m_pBroadcastManager->setEnabled(false);
        }
        m_pClient->signOut();
    });
    connect(m_pGoLive, &QPushButton::clicked, this, &DlgLifeTech::slotGoLive);
    connect(m_pStreams, &QListWidget::itemChanged, this, &DlgLifeTech::slotSelectionChanged);

    connect(m_pClient, &Client::signedIn, this, &DlgLifeTech::slotSignedIn);
    connect(m_pClient, &Client::signedOut, this, &DlgLifeTech::slotSignedOut);
    connect(m_pClient, &Client::failed, this, &DlgLifeTech::slotFailed);
    connect(m_pClient, &Client::busyChanged, this, &DlgLifeTech::slotBusy);
    connect(m_pClient, &Client::streamsChanged, this, &DlgLifeTech::slotStreamsChanged);
    if (m_pBroadcastManager) {
        connect(m_pBroadcastManager.get(),
                &BroadcastManager::broadcastEnabled,
                this,
                &DlgLifeTech::slotUpdateStatus);
    }
    connect(m_pStatusTimer, &QTimer::timeout, this, &DlgLifeTech::slotUpdateStatus);
    m_pStatusTimer->setInterval(1000);

    showPage();
}

void DlgLifeTech::showEvent(QShowEvent* event) {
    QDialog::showEvent(event);
    showPage();
    m_pStatusTimer->start();
    if (m_pClient->isSignedIn()) {
        m_pClient->refresh(); // pick up renewals and password changes
    } else {
        m_pUsername->setFocus();
    }
}

void DlgLifeTech::showPage() {
    const bool signedIn = m_pClient->isSignedIn();
    m_pPages->setCurrentIndex(signedIn ? 1 : 0);
    if (signedIn) {
        m_pAccount->setText(tr("Signed in as <b>%1</b>").arg(m_pClient->username().toHtmlEscaped()));
        slotStreamsChanged();
    } else if (m_pUsername->text().isEmpty()) {
        m_pUsername->setText(m_pClient->username());
    }
}

bool DlgLifeTech::isLive() const {
    return m_pBroadcastManager && m_pBroadcastManager->isEnabled();
}

void DlgLifeTech::slotSignIn() {
    if (m_pUsername->text().trimmed().isEmpty() || m_pPassword->text().isEmpty()) {
        m_pSignInMessage->setText(tr("Enter your avatar name and password."));
        return;
    }
    m_pSignInMessage->clear();
    m_pClient->signIn(m_pUsername->text(), m_pPassword->text());
}

void DlgLifeTech::slotSignedIn() {
    m_pPassword->clear();
    m_pSignInMessage->clear();
    showPage();
}

void DlgLifeTech::slotSignedOut(const QString& message) {
    if (isLive()) {
        m_pBroadcastManager->setEnabled(false);
    }
    showPage();
    m_pSignInMessage->setText(message);
}

void DlgLifeTech::slotFailed(const QString& message) {
    if (m_pClient->isSignedIn()) {
        m_pStreamsMessage->setText(message);
    } else {
        m_pSignInMessage->setText(message);
    }
}

void DlgLifeTech::slotBusy(bool busy) {
    m_pSignIn->setEnabled(!busy);
    m_pSignIn->setText(busy ? tr("Signing in…") : tr("Sign in"));
    m_pRefresh->setEnabled(!busy);
}

QString DlgLifeTech::statusText(const Stream& stream) const {
    if (!stream.usable) {
        return stream.reason.isEmpty() ? tr("Not available") : stream.reason;
    }
    const BroadcastProfilePtr profile = m_pClient->profileFor(stream);
    if (!profile || !profile->getEnabled() || !isLive()) {
        return QString();
    }
    switch (profile->connectionStatus()) {
    case BroadcastProfile::STATUS_CONNECTING:
        return tr("Connecting…");
    case BroadcastProfile::STATUS_CONNECTED:
        return tr("ON AIR");
    case BroadcastProfile::STATUS_FAILURE:
        return tr("Can't connect: another DJ or the AutoDJ may be on this stream, or the DJ "
                  "password was just changed (it is checked again within a minute).");
    default:
        return QString();
    }
}

void DlgLifeTech::slotStreamsChanged() {
    m_filling = true;
    m_pStreams->clear();
    const QStringList selected = m_pClient->selectedPorts();
    for (const Stream& stream : m_pClient->streams()) {
        auto* pItem = new QListWidgetItem(m_pStreams);
        pItem->setData(kIdRole, QString::number(stream.port));
        Qt::ItemFlags flags = Qt::ItemIsUserCheckable;
        if (stream.usable) {
            flags |= Qt::ItemIsEnabled;
        }
        pItem->setFlags(flags);
        const bool ticked = stream.usable && selected.contains(QString::number(stream.port));
        pItem->setCheckState(ticked ? Qt::Checked : Qt::Unchecked);
    }
    m_filling = false;
    if (m_pClient->isSignedIn() && m_pClient->streams().isEmpty()) {
        m_pStreamsMessage->setText(tr("No streams on this account yet. Buy one at a LifeTech "
                                      "terminal in Second Life."));
    } else {
        m_pStreamsMessage->clear();
    }
    slotUpdateStatus();
}

void DlgLifeTech::slotSelectionChanged() {
    if (m_filling) {
        return;
    }
    QStringList ids;
    for (int i = 0; i < m_pStreams->count(); ++i) {
        QListWidgetItem* pItem = m_pStreams->item(i);
        if (pItem->checkState() == Qt::Checked) {
            ids << pItem->data(kIdRole).toString();
        }
    }
    m_pClient->setSelectedPorts(ids);
    // While live this connects or disconnects that stream straight away.
    m_pClient->applyToBroadcastSettings();
    slotUpdateStatus();
}

void DlgLifeTech::slotGoLive() {
    if (!m_pBroadcastManager) {
        return;
    }
    if (isLive()) {
        m_pBroadcastManager->setEnabled(false);
        slotUpdateStatus();
        return;
    }
    if (m_pClient->selectedPorts().isEmpty()) {
        m_pStreamsMessage->setText(tr("Tick at least one stream first."));
        return;
    }
    m_pClient->applyToBroadcastSettings();
    // The streams were just ticked here, so ON AIR's "which stream?" isn't asked again.
    m_pBroadcastManager->startWithoutAsking();
    slotUpdateStatus();
}

void DlgLifeTech::slotUpdateStatus() {
    const bool live = isLive();
    m_pGoLive->setText(live ? tr("Stop broadcasting") : tr("Go Live"));
    m_pGoLive->setStyleSheet(live ? QStringLiteral("background:#c0392b; color:white; font-weight:bold;")
                                  : QStringLiteral("background:#27ae60; color:white; font-weight:bold;"));
    const QList<Stream>& streams = m_pClient->streams();
    int onAir = 0;
    m_filling = true; // setText() fires itemChanged, which isn't a tick or untick
    for (int i = 0; i < m_pStreams->count() && i < streams.size(); ++i) {
        const Stream& stream = streams.at(i);
        QString text = tr("Port %1 · %2 · %3 · %4 kbps")
                               .arg(QString::number(stream.port),
                                       stream.title,
                                       stream.serverType,
                                       QString::number(stream.bitrate));
        const QString status = statusText(stream);
        if (status == tr("ON AIR")) {
            ++onAir;
        }
        if (!status.isEmpty()) {
            text += QStringLiteral("  —  ") + status;
        }
        m_pStreams->item(i)->setText(text);
    }
    m_filling = false;
    if (live && m_pClient->isSignedIn()) {
        m_pAccount->setText(tr("Signed in as <b>%1</b> · on air on %2 stream(s)")
                        .arg(m_pClient->username().toHtmlEscaped(), QString::number(onAir)));
    } else if (m_pClient->isSignedIn()) {
        m_pAccount->setText(tr("Signed in as <b>%1</b>").arg(m_pClient->username().toHtmlEscaped()));
    }
}

} // namespace lifetech
