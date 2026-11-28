// LifeTech DJ (a modified version of Mixxx, https://mixxx.org)
// Copyright (C) 2026 LifeTech
// This program is free software; you can redistribute it and/or modify it under the terms of the
// GNU General Public License as published by the Free Software Foundation; either version 2 of the
// License, or (at your option) any later version. See the LICENSE file.
#include "lifetech/dlgchoosestreams.h"

#include <QDialog>
#include <QDialogButtonBox>
#include <QLabel>
#include <QListWidget>
#include <QMessageBox>
#include <QPushButton>
#include <QVBoxLayout>

#include "lifetech/lifetechclient.h"

namespace lifetech {

namespace {

const ConfigKey kSelectedKey(QStringLiteral("[LifeTech]"), QStringLiteral("Selected"));

QString labelFor(const BroadcastProfilePtr& profile) {
    if (Client::isLifeTechProfile(profile->getProfileName())) {
        const QString name = profile->getStreamName().trimmed();
        return QObject::tr("LifeTech · %1 · port %2")
                .arg(name.isEmpty() ? QObject::tr("stream") : name,
                        QString::number(profile->getPort()));
    }
    return QObject::tr("%1 · %2:%3 (your own server)")
            .arg(profile->getProfileName(),
                    profile->getHost().trimmed(),
                    QString::number(profile->getPort()));
}

void saveChoice(UserSettingsPointer pConfig,
        BroadcastSettingsPointer pBroadcastSettings,
        const QList<BroadcastProfilePtr>& candidates,
        const QList<bool>& wanted) {
    QStringList lifeTechPorts;
    for (int i = 0; i < candidates.size(); ++i) {
        const BroadcastProfilePtr& profile = candidates.at(i);
        profile->setEnabled(wanted.at(i));
        if (wanted.at(i) && Client::isLifeTechProfile(profile->getProfileName())) {
            lifeTechPorts << QString::number(profile->getPort());
        }
    }
    // Keep the LifeTech window's ticks in step with this choice.
    pConfig->setValue(kSelectedKey, lifeTechPorts.join(QChar(',')));
    pBroadcastSettings->saveAll();
}

} // namespace

bool chooseStreams(QWidget* parent,
        UserSettingsPointer pConfig,
        BroadcastSettingsPointer pBroadcastSettings,
        const std::function<void()>& openLifeTech,
        const std::function<void()>& openOwnServerSettings) {
    if (!pBroadcastSettings) {
        return true;
    }
    QList<BroadcastProfilePtr> candidates;
    const QList<BroadcastProfilePtr> profiles = pBroadcastSettings->profiles();
    for (const BroadcastProfilePtr& profile : profiles) {
        if (!profile->getHost().trimmed().isEmpty()) {
            candidates << profile;
        } else if (profile->getEnabled()) {
            // An empty connection could only fail with an error.
            profile->setEnabled(false);
        }
    }

    if (candidates.isEmpty()) {
        QMessageBox box(parent);
        box.setIcon(QMessageBox::Information);
        box.setWindowTitle(QObject::tr("Go live"));
        box.setText(QObject::tr("<b>There is no stream to broadcast to yet.</b>"));
        box.setInformativeText(QObject::tr(
                "LifeTech customers: sign in and your streams are set up for you.<br>"
                "Using your own Shoutcast or Icecast server: add it under Live Broadcasting."));
        QPushButton* pLifeTech = box.addButton(QObject::tr("Sign in to LifeTech"),
                QMessageBox::AcceptRole);
        QPushButton* pOwn = box.addButton(QObject::tr("Set up my own server"),
                QMessageBox::ActionRole);
        box.addButton(QMessageBox::Cancel);
        box.setDefaultButton(pLifeTech);
        box.exec();
        if (box.clickedButton() == pLifeTech && openLifeTech) {
            openLifeTech();
        } else if (box.clickedButton() == pOwn && openOwnServerSettings) {
            openOwnServerSettings();
        }
        return false;
    }

    if (candidates.size() == 1) {
        saveChoice(pConfig, pBroadcastSettings, candidates, {true});
        return true;
    }

    QDialog dialog(parent);
    dialog.setWindowTitle(QObject::tr("Go live"));
    dialog.setMinimumWidth(520);
    auto* pLayout = new QVBoxLayout(&dialog);
    auto* pTitle = new QLabel(QStringLiteral("<h3>%1</h3>")
                    .arg(QObject::tr("Which stream do you want to go live on?")));
    pLayout->addWidget(pTitle);
    pLayout->addWidget(new QLabel(QObject::tr("Tick one, or several to go live on them at once.")));
    auto* pList = new QListWidget;
    pList->setSelectionMode(QAbstractItemView::NoSelection);
    for (const BroadcastProfilePtr& profile : std::as_const(candidates)) {
        auto* pItem = new QListWidgetItem(labelFor(profile), pList);
        pItem->setFlags(Qt::ItemIsEnabled | Qt::ItemIsUserCheckable);
        pItem->setCheckState(profile->getEnabled() ? Qt::Checked : Qt::Unchecked);
    }
    const int rowHeight = qMax(pList->sizeHintForRow(0), 22);
    pList->setFixedHeight(qMin(rowHeight * static_cast<int>(candidates.size()) + 8, 320));
    pLayout->addWidget(pList);
    auto* pButtons = new QDialogButtonBox(QDialogButtonBox::Cancel);
    QPushButton* pGoLive = pButtons->addButton(QObject::tr("Go Live"), QDialogButtonBox::AcceptRole);
    pGoLive->setDefault(true);
    pGoLive->setStyleSheet(QStringLiteral(
            "QPushButton { background:#27ae60; color:white; font-weight:bold; }"
            "QPushButton:disabled { background:#95a5a6; color:#ecf0f1; }"));
    pLayout->addWidget(pButtons);

    auto updateButton = [pList, pGoLive]() {
        bool any = false;
        for (int i = 0; i < pList->count(); ++i) {
            any = any || pList->item(i)->checkState() == Qt::Checked;
        }
        pGoLive->setEnabled(any);
    };
    updateButton();
    QObject::connect(pList, &QListWidget::itemChanged, &dialog, updateButton);
    QObject::connect(pButtons, &QDialogButtonBox::accepted, &dialog, &QDialog::accept);
    QObject::connect(pButtons, &QDialogButtonBox::rejected, &dialog, &QDialog::reject);

    if (dialog.exec() != QDialog::Accepted) {
        return false;
    }
    QList<bool> wanted;
    for (int i = 0; i < pList->count(); ++i) {
        wanted << (pList->item(i)->checkState() == Qt::Checked);
    }
    saveChoice(pConfig, pBroadcastSettings, candidates, wanted);
    return true;
}

} // namespace lifetech
