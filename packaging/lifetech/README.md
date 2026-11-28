# LifeTech DJ

LifeTech DJ is [Mixxx](https://mixxx.org) 2.5.6 with a LifeTech sign-in: DJs sign in with their avatar name
and LifeTech panel password, tick their streams and press **Go Live**. The broadcast settings (server, port,
type, mount, DJ password, bitrate) come from the LifeTech panel, so nothing has to be typed in, and several
streams can be live at once.

It is free software under the GNU GPL v2 or later, like Mixxx. "Mixxx" is a trademark of the Mixxx project;
LifeTech DJ is not made or endorsed by the Mixxx team.

## What is changed from Mixxx 2.5.6

- `src/lifetech/` (new): the sign-in client and the Go Live window.
  - Talks to `https://streams.lifetech.systems/api/broadcaster/v1/` (`login`, `streams`, `logout`).
  - Keeps only a token, never the password. Signing out, or signing the computer out from the panel's
    Account page, removes the LifeTech connections and their DJ passwords.
  - Each stream becomes a broadcast connection named `LifeTech <port>`. The connections are refreshed
    whenever the window opens, so renewals and password changes are picked up.
  - Your own manual connections (Options → Preferences → Live Broadcasting) keep working alongside them.
- `src/widget/wmainmenubar.*`, `src/mixxxmainwindow.*`: the **LifeTech → Go Live on My Streams…** menu
  (Ctrl+Shift+L). The sign-in is offered once on the very first start and is optional ("Not now",
  "Use my own server"): without an account LifeTech DJ works like Mixxx.
- ON AIR asks **"Which stream do you want to go live on?"** (`src/lifetech/dlgchoosestreams.*`, hooked in
  `src/broadcast/broadcastmanager.*`). It lists LifeTech streams and the DJ's own connections, remembers
  the last choice, and goes straight live when there is only one. It can be switched off in Preferences.
- **Preferences → LifeTech** (`src/lifetech/dlgpreflifetech.*`): account, Sign in / Refresh streams /
  Sign out, the streams ON AIR pre-ticks, the ON AIR question on/off, and a link to Live Broadcasting.
- `src/preferences/broadcastsettings*`: the `LifeTech <port>` connections are hidden from Preferences →
  Live Broadcasting, and its Apply/OK never brings them back or overwrites them (e.g. after signing out).
- `src/preferences/dialog/dlgprefinterface.cpp`: the menu bar stays visible by default.
- `src/preferences/broadcastsettings.*`: public add/remove of a connection, used by the sign-in.
- Branding:
  - The name is LifeTech DJ, with the LifeTech icons and splash image.
  - Settings are kept in `~/.lifetech-dj/` (Linux) and `%LOCALAPPDATA%\LifeTech DJ` (Windows), so a normal
    Mixxx install is left alone.
  - The Windows installer has its own upgrade GUID, so it never replaces Mixxx.
- `.github/workflows/lifetech.yml`: free GitHub Actions builds of the Windows `.msi` and the Linux
  AppImage. Mixxx's own workflows, which need the Mixxx team's secrets, are removed.

## Building

- **Windows and Linux:** run the **LifeTech DJ** workflow in the GitHub Actions tab. The files are under
  the run's Artifacts. Pushing a tag such as `v2.5.6-lt1` also attaches them to a release.
- **Linux, locally:** build in the Docker image from `packaging/lifetech/docker`:
  ```bash
  docker build -t lifetech-dj-build packaging/lifetech/docker
  docker run --rm -v "$PWD":/src -w /src lifetech-dj-build bash -c \
    'cmake -S . -B build-docker -G Ninja -DQT6=ON -DBROADCAST=ON -DBUILD_TESTING=OFF -DCMAKE_BUILD_TYPE=RelWithDebInfo && cmake --build build-docker'
  ```

For testing against a local panel, set `[LifeTech] ApiUrl` in `~/.lifetech-dj/mixxx.cfg`
(e.g. `http://localhost:3300`).

## Releasing (as done for v2.5.6-lt1)

1. Run the **LifeTech DJ** workflow on `main` and download both artifacts (`gh run download <id>`).
2. Test them: the Windows `.msi` installs and starts (it was checked under Wine; check on real Windows too), and the
   AppImage runs on a clean distro and goes live.
3. Tag the commit that was built (`git tag -a v2.5.6-ltN <sha>`) and push the tag. The tag also starts the workflow;
   cancel that run, since the tested files are used.
4. Rename the files `LifeTech-DJ-<version>-Windows-x64.msi` / `LifeTech-DJ-<version>-Linux-x86_64.AppImage`, make
   `SHA256SUMS.txt`, and `gh release create <tag> ...` with those three files.
5. Update the website's download section (see `site/README.md` in the LifeTech Streams project).

Distribution rules followed (Mixxx trademark policy https://mixxx.org/trademark/ and the GPL): distinct name, no Mixxx
logo as branding, "based on Mixxx" only descriptively, original credits and copyright notices kept, change notices
in modified files plus LIFETECH-CHANGES.md, LICENSE/COPYING shipped in both packages, full source public at each
release tag, and support questions sent to LifeTech rather than the Mixxx team.
