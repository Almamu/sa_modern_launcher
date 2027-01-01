#!/bin/bash
set -euo pipefail
id=io.github.Almamu.SaModernLauncher
prefix="sa_modern_launcher-$VERSION-linux-$ARCH"
desktop="packaging/$id.desktop"
icon=resources/branding/launcher.svg
mkdir -p dist build
desktop-file-validate "$desktop"

# Bundle the same relocatable libraries for all three variants. Keep graphics
# drivers, glibc and the display server libraries on the host.
deploy() {
  local bin=$1 lib
  mkdir -p "$bin"/{platforms,tls,lib}
  cp "$QT_ROOT_DIR"/plugins/platforms/libq{offscreen,xcb}.so "$bin/platforms/"
  cp "$QT_ROOT_DIR"/plugins/tls/libqopensslbackend.so "$bin/tls/"
  printf '[Paths]\nPrefix=.\nPlugins=.\n' > "$bin/qt.conf"
  LD_LIBRARY_PATH="$QT_ROOT_DIR/lib" ldd "$bin/sa_modern_launcher" "$bin"/{platforms,tls}/*.so > build/dependencies
  if grep 'not found' build/dependencies; then exit 1; fi
  while read -r lib; do
    cp -L "$lib" "$bin/lib/$(patchelf --print-soname "$lib")"
  done < <(awk '/=> \// && $1 ~ /^lib(Qt6|icu|gssapi_krb5|krb5|k5crypto|com_err|keyutils|archive|lzma|lz4|zstd|b2|pcre2|double-conversion|md4c|xcb-cursor|xcb-util|xcb-image|xcb-render-util|xcb-keysyms|xcb-icccm|xcb-xkb|xkbcommon-x11|xml2|nettle|acl|bz2)/ {print $3}' build/dependencies | sort -u)
  for lib in "$bin"/lib/*.so.*; do
    chmod u+w "$lib"
    patchelf --set-rpath '$ORIGIN' "$lib"
  done
  for lib in "$bin"/{platforms,tls}/*.so; do
    chmod u+w "$lib"
    patchelf --set-rpath '$ORIGIN/../lib' "$lib"
  done
}
export QT_QPA_PLATFORM=offscreen
unset LD_LIBRARY_PATH QT_PLUGIN_PATH
payload=
for mode in portable installed package-managed; do
  stage="$PWD/build/deploy-$mode"
  cmake -S . -B "build/$mode" -DCMAKE_BUILD_TYPE=Release -DBUILD_TESTING=OFF \
    -DLAUNCHER_DISTRIBUTION="$mode" -DSA_PORTABLE_PAYLOAD="$payload"
  cmake --build "build/$mode" --parallel 3
  cmake --install "build/$mode" --prefix "$stage"
  deploy "$stage/bin"
  "$stage/bin/sa_modern_launcher" --check-distribution "$mode"
  if [[ $mode == portable ]]; then
    payload="$stage/bin"
    tar -czf "dist/$prefix-portable.tar.gz" -C "$payload" .
  fi
done

# Lock the packager and runtime independently. Fail closed if upstream replaces one.
fetch() {
  curl -fsSL --retry 3 "$1" -o "$2"
  echo "$3  $2" | sha256sum -c -
}
fetch https://github.com/AppImage/appimagetool/releases/download/continuous/appimagetool-x86_64.AppImage \
  build/appimagetool e8c1169c4af66c3184d7ee110713d4be04befe671fa358e2c1591ee840553b03
fetch https://github.com/AppImage/type2-runtime/releases/download/continuous/runtime-x86_64 \
  build/runtime 617aa77314d57c8b8e4fae9c3f0b35af7b30d5529cb69e98f64f92510ed98a46
app=build/AppDir
mkdir -p "$app/usr"
cp -a build/deploy-installed/bin "$app/usr/"
ln -s usr/bin/sa_modern_launcher "$app/AppRun"
cp "$desktop" "$app/"
rsvg-convert -w 512 -h 512 "$icon" -o "$app/$id.png"
chmod +x build/appimagetool
build/appimagetool --appimage-extract-and-run --runtime-file build/runtime "$app" "dist/$prefix-launcher.AppImage"
"dist/$prefix-launcher.AppImage" --appimage-extract-and-run --check-distribution installed

# Build a sideloadable bundle without publishing to a distribution repository.
runtime=org.freedesktop.Platform
branch=25.08
flatpak remote-add --user --if-not-exists flathub https://flathub.org/repo/flathub.flatpakrepo
flatpak install --user -y --noninteractive flathub "$runtime//$branch" "org.freedesktop.Sdk//$branch"
flatpak build-init build/flatpak "$id" org.freedesktop.Sdk "$runtime" "$branch"
files=build/flatpak/files
cp -a build/deploy-package-managed/bin "$files/"
install -Dm644 "$desktop" "$files/share/applications/$id.desktop"
mkdir -p "$files/share/icons/hicolor/512x512/apps"
cp "$app/$id.png" "$files/share/icons/hicolor/512x512/apps/$id.png"
flatpak build-finish --command=sa_modern_launcher --share=network --share=ipc \
  --socket=x11 --socket=pulseaudio --device=dri --filesystem=home:ro \
  --filesystem=xdg-download --filesystem=xdg-documents build/flatpak
flatpak build-export build/repo build/flatpak stable
flatpak build-bundle --runtime-repo=https://flathub.org/repo/flathub.flatpakrepo \
  build/repo "dist/$prefix-launcher.flatpak" "$id" stable
flatpak install --user --noninteractive -y "dist/$prefix-launcher.flatpak"
flatpak run --user --env=QT_QPA_PLATFORM=offscreen "$id" --check-distribution package-managed
