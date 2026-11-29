# LifeTech DJ: changes from Mixxx 2.5.6

LifeTech DJ is a modified version of [Mixxx](https://mixxx.org) 2.5.6 (source: https://github.com/mixxxdj/mixxx/tree/2.5.6),
made by LifeTech in November 2026 and distributed under the GNU General Public License, version 2 or (at your option)
any later version, like Mixxx itself (see `LICENSE` and `COPYING`). It is not made or endorsed by the Mixxx team.
"Mixxx" is a trademark of the Mixxx project and is used here only to say what LifeTech DJ is based on.

The complete source code of every LifeTech DJ release is in this repository: https://github.com/LethalCyborg/LifeTech-DJ
The full history of each change is in the git log. What was changed and why is described in
[packaging/lifetech/README.md](packaging/lifetech/README.md).

## Summary

- LifeTech sign-in: avatar name and LifeTech panel password; the DJ's LifeTech streams become broadcast connections.
- ON AIR asks which stream(s) to go live on; Preferences → LifeTech (account, streams, refresh, sign out).
- LifeTech name, icons, logos and installer artwork in place of the Mixxx ones; Help → Community Support goes to LifeTech.
- Messages that name the program say "LifeTech DJ" (2.5.6-lt2); mentions of the Mixxx manual, wiki, mapping engine and credits keep the Mixxx name.
- Separate settings folder and Windows installer ID, so it installs alongside Mixxx without touching it.
- Mixxx's GitHub workflows (which need the Mixxx team's accounts) replaced by one that builds the LifeTech installers.

## Files changed (each source file also carries a notice at the top)

- `.gitignore`
- `CMakeLists.txt`
- `packaging/wix/images/banner.bmp`
- `packaging/wix/images/dialog.bmp`
- `res/images/icons/128x128/apps/mixxx.png`
- `res/images/icons/256x256/apps/mixxx.png`
- `res/images/icons/32x32/apps/mixxx.png`
- `res/images/icons/512x512/apps/mixxx.png`
- `res/images/icons/64x64/apps/mixxx.png`
- `res/images/icons/ic_mixxx.ico`
- `res/images/icons/scalable/apps/mixxx.svg`
- `res/images/mixxx-icon-logo-christmas.svg`
- `res/images/mixxx-icon-logo-symbolic.svg`
- `res/images/mixxx_install_logo.bmp`
- `res/images/mixxx_logo.svg`
- `res/linux/org.mixxx.Mixxx.desktop`
- `res/skins/Deere/image/mixxx_logo.svg`
- `res/skins/LateNight/classic/style/mixxx_logo.svg`
- `res/skins/LateNight/classic/style/mixxx_logo_small.svg`
- `res/skins/LateNight/palemoon/style/mixxx_logo.svg`
- `res/skins/LateNight/palemoon/style/mixxx_logo_small.svg`
- `res/skins/Shade/style/mixxx-icon-logo-symbolic.png`
- `src/broadcast/broadcastmanager.cpp`
- `src/broadcast/broadcastmanager.h`
- `src/controllers/dlgcontrollerlearning.cpp`
- `src/controllers/dlgprefcontroller.cpp`
- `src/controllers/dlgprefcontrollers.cpp`
- `src/controllers/dlgprefcontrollersdlg.ui`
- `src/coreservices.cpp`
- `src/database/mixxxdb.cpp`
- `src/defs_urls.h`
- `src/dialog/dlgabout.cpp`
- `src/dialog/dlgaboutdlg.ui`
- `src/effects/presets/effectchainpresetmanager.cpp`
- `src/encoder/encoderfdkaac.cpp`
- `src/engine/sidechain/shoutconnection.cpp`
- `src/library/browse/browsetablemodel.cpp`
- `src/library/dlgtrackmetadataexport.cpp`
- `src/library/rekordbox/rekordboxfeature.cpp`
- `src/library/scanner/libraryscannerdlg.cpp`
- `src/mixxxmainwindow.cpp`
- `src/mixxxmainwindow.h`
- `src/musicbrainz/web/musicbrainzrecordingstask.cpp`
- `src/preferences/broadcastprofile.cpp`
- `src/preferences/broadcastsettings.cpp`
- `src/preferences/broadcastsettings.h`
- `src/preferences/broadcastsettingsmodel.cpp`
- `src/preferences/dialog/dlgprefbeatsdlg.ui`
- `src/preferences/dialog/dlgprefbroadcast.cpp`
- `src/preferences/dialog/dlgprefbroadcastdlg.ui`
- `src/preferences/dialog/dlgpreferences.cpp`
- `src/preferences/dialog/dlgpreferences.h`
- `src/preferences/dialog/dlgprefinterface.cpp`
- `src/preferences/dialog/dlgprefkeydlg.ui`
- `src/preferences/dialog/dlgpreflibrary.cpp`
- `src/preferences/dialog/dlgpreflibrarydlg.ui`
- `src/preferences/dialog/dlgprefmodplugdlg.ui`
- `src/preferences/dialog/dlgprefreplaygaindlg.ui`
- `src/preferences/dialog/dlgprefsound.cpp`
- `src/preferences/dialog/dlgprefsounddlg.ui`
- `src/preferences/dialog/dlgprefwaveformdlg.ui`
- `src/skin/legacy/tooltips.cpp`
- `src/test/broadcastprofile_test.cpp`
- `src/util/sandbox.cpp`
- `src/util/versionstore.cpp`
- `src/widget/wmainmenubar.cpp`
- `src/widget/wmainmenubar.h`
- `src/widget/wtrackmenu.cpp`

## Files added

- `LIFETECH-CHANGES.md` (this file; installed next to LICENSE)
- `.github/workflows/lifetech.yml`
- `packaging/lifetech/README.md`
- `packaging/lifetech/docker/Dockerfile`
- `packaging/lifetech/docker/debian_buildenv.sh`
- `packaging/lifetech/make_appimage.sh`
- `src/lifetech/dlgchoosestreams.cpp`
- `src/lifetech/dlgchoosestreams.h`
- `src/lifetech/dlglifetech.cpp`
- `src/lifetech/dlglifetech.h`
- `src/lifetech/dlgpreflifetech.cpp`
- `src/lifetech/dlgpreflifetech.h`
- `src/lifetech/lifetechclient.cpp`
- `src/lifetech/lifetechclient.h`

## Files removed

- `.github/workflows/build.yml`
- `.github/workflows/changelog.yml`
- `.github/workflows/checks.yml`
- `.github/workflows/develop.yml`
- `.github/workflows/download_cleanup.yml`
- `.github/workflows/flatpak.yml`
- `.github/workflows/git.yml`
- `.github/workflows/labeler.yml`
- `.github/workflows/pr-command.yml`
- `.github/workflows/pre-commit.yml`
- `.github/workflows/release.yml`
- `.github/workflows/stale.yml`
- `.github/workflows/sync_branches.yml`
