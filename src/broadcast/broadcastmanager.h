// Modified for LifeTech DJ by LifeTech, November 2026 (GPL-2.0-or-later). See LIFETECH-CHANGES.md.
#pragma once

#include <QObject>
#include <functional>

#include "engine/sidechain/shoutconnection.h"
#include "preferences/broadcastsettings.h"
#include "preferences/usersettings.h"

class SoundManager;
class ControlPushButton;
class EngineNetworkStream;
class SettingsManager;

class BroadcastManager : public QObject {
    Q_OBJECT
  public:
    enum StatusCOStates {
        STATUSCO_UNCONNECTED = 0, // IDLE state, no error
        STATUSCO_CONNECTING = 1,  // 30 s max
        STATUSCO_CONNECTED = 2,   // On Air
        STATUSCO_FAILURE = 3,     // Happens when all connection fail
        STATUSCO_WARNING = 4      // Happens when at least one but not all fail
    };

    BroadcastManager(SettingsManager* pSettingsManager,
                     SoundManager* pSoundManager);
    ~BroadcastManager() override;

    // Returns true if the broadcast connection is enabled. Note this only
    // indicates whether the connection is enabled, not whether it is connected.
    bool isEnabled();

    // LifeTech DJ: asked each time broadcasting is switched on (ON AIR button,
    // Options menu, controllers) so the DJ picks which connection(s) to use.
    // It enables/disables the profiles and returns false if the DJ cancelled.
    void setConnectionChooser(std::function<bool()> chooser) {
        m_chooser = std::move(chooser);
    }
    // Switch on with the connections as they are (the choice was already made).
    void startWithoutAsking();

  public slots:
    // Set whether or not the Broadcast connection is enabled.
    void setEnabled(bool enabled);

  signals:
    void broadcastEnabled(bool);

  private slots:
    void slotControlEnabled(double v);
    void slotProfileAdded(BroadcastProfilePtr profile);
    void slotProfileRemoved(BroadcastProfilePtr profile);
    void slotProfilesChanged();
    void slotConnectionStatusChanged(int newState);

  private:
    bool addConnection(BroadcastProfilePtr profile);
    bool removeConnection(BroadcastProfilePtr profile);
    ShoutConnectionPtr findConnectionForProfile(BroadcastProfilePtr profile);

    UserSettingsPointer m_pConfig;
    BroadcastSettingsPointer m_pBroadcastSettings;
    QSharedPointer<EngineNetworkStream> m_pNetworkStream;

    ControlPushButton* m_pBroadcastEnabled;
    ControlObject* m_pStatusCO;
    std::function<bool()> m_chooser;
    bool m_skipChooser = false;
    bool m_choosing = false;
};
