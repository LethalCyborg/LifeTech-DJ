// Modified for LifeTech DJ by LifeTech, November 2026 (GPL-2.0-or-later). See LIFETECH-CHANGES.md.
#pragma once

#include <QMap>
#include <QSharedPointer>
#include <QString>

#include "preferences/usersettings.h"
#include "preferences/broadcastprofile.h"

class BroadcastSettingsModel;

class BroadcastSettings : public QObject {
  Q_OBJECT

  public:
    BroadcastSettings(UserSettingsPointer pConfig, QObject* parent = nullptr);

    bool saveProfile(BroadcastProfile* profile);
    void saveAll();
    QList<BroadcastProfilePtr> profiles();
    BroadcastProfilePtr profileAt(int index);

    void applyModel(BroadcastSettingsModel* pModel);

    // LifeTech DJ: connections named "LifeTech <port>" belong to the LifeTech sign-in. They are
    // hidden from Preferences → Live Broadcasting, whose Apply/OK must never bring back or
    // overwrite them (e.g. after signing out, which removes them and their DJ passwords).
    static bool isManagedByLifeTech(const QString& profileName) {
        return profileName.startsWith(QStringLiteral("LifeTech "));
    }

    // LifeTech DJ: the connections that the LifeTech sign-in creates and keeps up to date (src/lifetech).
    BroadcastProfilePtr profileByName(const QString& profileName) const {
        return m_profiles.value(profileName);
    }
    bool addAndSaveProfile(BroadcastProfilePtr profile);
    void removeProfile(const QString& profileName);

  signals:
    void profileAdded(BroadcastProfilePtr profile);
    void profileRemoved(BroadcastProfilePtr profile);
    void profileRenamed(const QString& oldName, BroadcastProfilePtr profile);
    void profilesChanged();

  private slots:
    void onProfileNameChanged(const QString& oldName, const QString& newName);
    void onConnectionStatusChanged(int newStatus);

  private:
    void loadProfiles();
    bool addProfile(BroadcastProfilePtr profile);

    QString filePathForProfile(const BroadcastProfile& profile);
    QString filePathForProfile(const QString& profileName);
    bool deleteFileForProfile(const BroadcastProfile& profile);
    QString getProfilesFolder();

    void loadLegacySettings(BroadcastProfilePtr profile);

    // Pointer to config object
    UserSettingsPointer m_pConfig;
    QMap<QString, BroadcastProfilePtr> m_profiles;
};

typedef QSharedPointer<BroadcastSettings> BroadcastSettingsPointer;
