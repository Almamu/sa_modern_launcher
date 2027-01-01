#!/bin/bash
set -euo pipefail
app=sa_modern_launcher.app
prefix="sa_modern_launcher-$VERSION-macos-$ARCH"
mkdir -p dist build/dmg
payload=
for mode in portable installed; do
  stage="$PWD/build/deploy-$mode"
  cmake -S . -B "build/$mode" -DCMAKE_BUILD_TYPE=Release -DBUILD_TESTING=OFF \
    -DLAUNCHER_DISTRIBUTION="$mode" -DSA_PORTABLE_PAYLOAD="$payload"
  cmake --build "build/$mode" --parallel 3
  cmake --install "build/$mode" --prefix "$stage"
  bundle="$stage/$app"
  if [[ $mode == installed ]]; then
    # Finder copies just the app. Include the verified export tree in its seal.
    mkdir -p "$bundle/Contents/Resources"
    mv "$stage/Portable" "$bundle/Contents/Resources/Portable"
    codesign --force --sign - "$bundle"
  fi
  codesign --verify --deep --strict "$bundle"
  lipo "$bundle/Contents/MacOS/sa_modern_launcher" -verify_arch "$ARCH"
  "$bundle/Contents/MacOS/sa_modern_launcher" --check-distribution "$mode"
  if [[ $mode == portable ]]; then
    ditto -c -k --keepParent "$bundle" "dist/$prefix-portable.zip"
    payload="$stage"
  fi
done
ditto "$bundle" "build/dmg/$app"
ln -s /Applications build/dmg/Applications
hdiutil create -volname 'sa_modern Launcher' -srcfolder build/dmg -format UDZO "dist/$prefix-installer.dmg"
hdiutil verify "dist/$prefix-installer.dmg"
