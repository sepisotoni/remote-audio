#!/bin/sh
# Builds the Windows zip and Setup.exe. The driver download is pinned by SHA-256.
set -e
make windows
rm -rf build/package build/drv && mkdir -p build/package/driver build/drv
curl -sSfL -o build/driver.zip https://github.com/VirtualDrivers/Virtual-Audio-Driver/releases/download/25.7.14/Virtual.Audio.Driver.Signed.-.25.7.14.zip
echo "dd10560994de65a7e587fb8b93c0d7e9838292d9c3566a0976c2786d727292bd  build/driver.zip" | sha256sum -c -
unzip -q build/driver.zip -d build/drv
cp "build/drv/Virtual Audio Driver/"* build/package/driver/
cp build/win/ra-sender.exe build/win/ra-receiver.exe build/win/ra-driver.exe build/win/LANAudio.exe installer/setup.ps1 installer/uninstall.ps1 installer/host.ps1 installer/receiver.ps1 README.md build/package/
cp -r third_party build/package/
(cd build/package && zip -qr ../remote-audio-windows-x64.zip .)
makensis -V2 installer/setup.nsi
