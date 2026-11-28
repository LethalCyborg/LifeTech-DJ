#!/usr/bin/env bash
# Turns a finished Linux build into one LifeTech_DJ-<version>-x86_64.AppImage file that runs on most
# distributions without installing anything. Uses the free linuxdeploy tools.
#   packaging/lifetech/make_appimage.sh <build dir>
set -euo pipefail

BUILD_DIR="$(cd "${1:-build}" && pwd)"
SRC_DIR="$(cd "$(dirname "$0")/../.." && pwd)"
WORK="${BUILD_DIR}/appimage"
APPDIR="${WORK}/AppDir"
rm -rf "${APPDIR}"
mkdir -p "${WORK}"

# Install the build into the AppDir (prefix /usr, as configured).
DESTDIR="${APPDIR}" cmake --install "${BUILD_DIR}"

# The tools (downloaded from the linuxdeploy project's GitHub releases).
cd "${WORK}"
for tool in linuxdeploy-x86_64.AppImage linuxdeploy-plugin-qt-x86_64.AppImage; do
    if [ ! -x "${tool}" ]; then
        repo=${tool%-x86_64.AppImage}
        curl -fsSL -o "${tool}" "https://github.com/linuxdeploy/${repo}/releases/download/continuous/${tool}"
        chmod +x "${tool}"
    fi
done

# Qt 6 from the system packages.
export QMAKE="$(command -v qmake6 || echo /usr/lib/qt6/bin/qmake)"
export EXTRA_QT_MODULES="svg;sql;opengl;qml;quick;network;printsupport;concurrent"
export APPIMAGE_EXTRACT_AND_RUN=1 # works in containers without FUSE

VERSION="$(git -C "${SRC_DIR}" describe --tags --always 2>/dev/null || echo dev)"
export LINUXDEPLOY_OUTPUT_VERSION="${VERSION}"

DESKTOP="$(find "${APPDIR}/usr/share/applications" -name '*.desktop' | head -1)"
# Mixxx's launcher line runs it through `sh -c "pasuspender -- mixxx || mixxx"`; inside the AppImage it must
# name the program itself (and PulseAudio suspending isn't needed).
sed -i -e 's|^Exec=.*|Exec=mixxx %F|' -e '/^TryExec=/d' "${DESKTOP}"
ICON="${SRC_DIR}/res/images/icons/256x256/apps/mixxx.png"
cp "${ICON}" "${WORK}/org.mixxx.Mixxx.png"

./linuxdeploy-x86_64.AppImage \
    --appdir "${APPDIR}" \
    --executable "${APPDIR}/usr/bin/mixxx" \
    --desktop-file "${DESKTOP}" \
    --icon-file "${WORK}/org.mixxx.Mixxx.png" \
    --plugin qt \
    --output appimage

# linuxdeploy names the file after the desktop entry ("LifeTech_DJ-<version>-x86_64.AppImage").
mv -f "${WORK}"/LifeTech_DJ-*.AppImage "${SRC_DIR}/"
ls -la "${SRC_DIR}"/LifeTech_DJ-*.AppImage
