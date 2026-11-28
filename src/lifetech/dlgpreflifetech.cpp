// LifeTech DJ (a modified version of Mixxx, https://mixxx.org)
// Copyright (C) 2026 LifeTech
// This program is free software; you can redistribute it and/or modify it under the terms of the
// GNU General Public License as published by the Free Software Foundation; either version 2 of the
// License, or (at your option) any later version. See the LICENSE file.
#include "lifetech/dlgpreflifetech.h"

#include <QCheckBox>
#include <QHBoxLayout>
#include <QLabel>
#include <QListWidget>
#include <QPushButton>
#include <QVBoxLayout>

#include "lifetech/lifetechclient.h"
#include "moc_dlgpreflifetech.cpp"

namespace lifetech {

namespace {
const QString kPanelUrl = QStringLiteral("https://streams.lifetech.systems/");
constexpr int kPortRole = Qt::UserRole + 1;
} // namespace

DlgPrefLifeTech::DlgPrefLifeTech(QWidget* pParent, Client* pClient)
        : DlgPreferencePage(pParent),
          m_pClient(pClient) {
    auto* pLayout = new QVBoxLayout(this);

    auto* pTitle = new QLabel(QStringLiteral("<h3>%1</h3>").arg(tr("LifeTech account")));
    pLayout->addWidget(pTitle);
    m_pAccount = new QLabel;
    m_pAccount->setWordWrap(true);
    m_pAccount->setOpenExternalLinks(true);
    pLayout->addWidget(m_pAccount);

    auto* pAccountButtons = new QHBoxLayout;
    m_pSignIn = new QPushButton(tr("Sign in…"));
    m_pRefresh = new QPushButton(tr("Refresh streams"));
    m_pSignOut = new QPushButton(tr("Sign out"));
    pAccountButtons->addWidget(m_pSignIn);
    pAccountButtons->addWidget(m_pRefresh);
    pAccountButtons->addWidget(m_pSignOut);
    pAccountButtons->addStretch();
    pLayout->addLayout(pAccountButtons);

    auto* pStreamsTitle = new QLabel(QStringLiteral("<h3>%1</h3>").arg(tr("My streams")));
    pLayout->addWidget(pStreamsTitle);
    auto* pHint = new QLabel(tr("Ticked streams are pre-selected when you press ON AIR."));
    pHint->setWordWrap(true);
    pLayout->addWidget(pHint);
    m_pStreams = new QListWidget;
    m_pStreams->setSelectionMode(QAbstractItemView::NoSelection);
    m_pStreams->setMinimumHeight(160);
    pLayout->addWidget(m_pStreams);
    m_pMessage = new QLabel;
    m_pMessage->setWordWrap(true);
    pLayout->addWidget(m_pMessage);

    auto* pOnAirTitle = new QLabel(QStringLiteral("<h3>%1</h3>").arg(tr("ON AIR button")));
    pLayout->addWidget(pOnAirTitle);
    m_pAskOnAir = new QCheckBox(
            tr("Ask which stream to go live on when I press ON AIR (when there is more than one)"));
    pLayout->addWidget(m_pAskOnAir);

    auto* pOwnTitle = new QLabel(QStringLiteral("<h3>%1</h3>").arg(tr("Your own server")));
    pLayout->addWidget(pOwnTitle);
    auto* pOwn = new QLabel(
            tr("You don't need a LifeTech account. To broadcast to your own Shoutcast or "
               "Icecast server, add it under Live Broadcasting; it shows up in the ON AIR "
               "list next to any LifeTech streams."));
    pOwn->setWordWrap(true);
    pLayout->addWidget(pOwn);
    auto* pOwnButtons = new QHBoxLayout;
    auto* pOwnButton = new QPushButton(tr("Open Live Broadcasting"));
    pOwnButtons->addWidget(pOwnButton);
    pOwnButtons->addStretch();
    pLayout->addLayout(pOwnButtons);
    pLayout->addStretch();

    connect(m_pSignIn, &QPushButton::clicked, this, &DlgPrefLifeTech::signInRequested);
    connect(pOwnButton, &QPushButton::clicked, this, &DlgPrefLifeTech::ownServerRequested);
    connect(m_pRefresh, &QPushButton::clicked, this, [this]() {
        m_pMessage->setText(tr("Refreshing…"));
        m_pClient->refresh(true);
    });
    connect(m_pSignOut, &QPushButton::clicked, m_pClient, &Client::signOut);
    connect(m_pStreams, &QListWidget::itemChanged, this, &DlgPrefLifeTech::slotSelectionChanged);
    connect(m_pClient, &Client::streamsChanged, this, &DlgPrefLifeTech::slotRefreshView);
    connect(m_pClient, &Client::signedIn, this, &DlgPrefLifeTech::slotRefreshView);
    connect(m_pClient, &Client::signedOut, this, [this](const QString& message) {
        slotRefreshView();
        m_pMessage->setText(message);
    });
    connect(m_pClient, &Client::failed, this, [this](const QString& message) {
        m_pMessage->setText(message);
    });
    connect(m_pClient, &Client::busyChanged, this, [this](bool busy) {
        m_pRefresh->setEnabled(!busy && m_pClient->isSignedIn());
    });

    slotUpdate();
}

void DlgPrefLifeTech::slotUpdate() {
    m_pAskOnAir->setChecked(m_pClient->askOnAir());
    slotRefreshView();
    if (m_pClient->isSignedIn() && m_pClient->streams().isEmpty()) {
        m_pClient->refresh(); // first look at the page this session
    }
}

void DlgPrefLifeTech::slotApply() {
    m_pClient->setAskOnAir(m_pAskOnAir->isChecked());
}

void DlgPrefLifeTech::slotResetToDefaults() {
    m_pAskOnAir->setChecked(true);
}

void DlgPrefLifeTech::slotRefreshView() {
    const bool signedIn = m_pClient->isSignedIn();
    if (signedIn) {
        m_pAccount->setText(tr("Signed in as <b>%1</b>. Manage your streams in the "
                               "<a href=\"%2\">LifeTech panel</a>.")
                        .arg(m_pClient->username().toHtmlEscaped(), kPanelUrl));
    } else {
        m_pAccount->setText(tr("Not signed in. LifeTech customers: sign in and your streams are "
                               "set up for you."));
    }
    m_pSignIn->setVisible(!signedIn);
    m_pRefresh->setVisible(signedIn);
    m_pSignOut->setVisible(signedIn);

    m_filling = true;
    m_pStreams->clear();
    const QStringList selected = m_pClient->selectedPorts();
    for (const Stream& stream : m_pClient->streams()) {
        QString text = tr("Port %1 · %2 · %3 · %4 kbps")
                               .arg(QString::number(stream.port),
                                       stream.title,
                                       stream.serverType,
                                       QString::number(stream.bitrate));
        if (!stream.usable) {
            text += QStringLiteral("  —  ") +
                    (stream.reason.isEmpty() ? tr("Not available") : stream.reason);
        }
        auto* pItem = new QListWidgetItem(text, m_pStreams);
        pItem->setData(kPortRole, QString::number(stream.port));
        Qt::ItemFlags flags = Qt::ItemIsUserCheckable;
        if (stream.usable) {
            flags |= Qt::ItemIsEnabled;
        }
        pItem->setFlags(flags);
        const bool ticked = stream.usable && selected.contains(QString::number(stream.port));
        pItem->setCheckState(ticked ? Qt::Checked : Qt::Unchecked);
    }
    m_filling = false;
    m_pStreams->setEnabled(signedIn);
    if (signedIn && m_pClient->streams().isEmpty()) {
        m_pMessage->setText(tr("No streams loaded yet. Press Refresh streams."));
    } else {
        m_pMessage->clear();
    }
}

void DlgPrefLifeTech::slotSelectionChanged() {
    if (m_filling) {
        return;
    }
    QStringList ports;
    for (int i = 0; i < m_pStreams->count(); ++i) {
        QListWidgetItem* pItem = m_pStreams->item(i);
        if (pItem->checkState() == Qt::Checked) {
            ports << pItem->data(kPortRole).toString();
        }
    }
    m_pClient->setSelectedPorts(ports);
    m_pClient->applyToBroadcastSettings();
}

} // namespace lifetech
