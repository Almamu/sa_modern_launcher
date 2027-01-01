# Release compatibility and recovery

## Game data

The checked-in edition references describe PC 1.0 US and PS2 SLES-52541 1.03 assets. A supported PC data folder is required. The PS2 reference identifies compatible replacement files within that folder. Empty, missing or unreadable required assets block launch. Modified files are allowed, subject to consistent map edition evidence. The launcher never imports player assets into the runtime. It invokes the managed executable with the selected folder as working directory and passes that folder as a separate `--data` argument on Linux and macOS. Windows uses the working directory.

## Official packages

The only update source is [Almamu/sa_modern releases](https://github.com/Almamu/sa_modern/releases). The launcher compares numeric stable tags, resolves uploaded assets for the selected architecture and requires exactly one matching SHA256SUMS entry. Any published asset digest must agree. Windows and macOS use ZIP files. Linux uses tar.xz. The verified archive defines the runtime inventory for that release. A new compatible game release needs no launcher catalog change.

A retained package contains the original archive, SHA256SUMS and a versioned manifest. Import rehashes the bytes and requires independently verified identity. Protected references live in Windows Credential Manager, macOS Keychain or Linux Secret Service through `secret-tool`. Without usable secure storage, verification can last only for the current process. Reverify on later starts if prompted.

A missing or damaged archive can be retrieved or imported. An intact runtime can still run when protected evidence verifies it. Missing runtime files require the matching package. A replacement keeps damaged bytes separately. Back up or move conflicting local runtime edits before retrying. Failed updates block automatic play.

## Distribution builds

Deploy the portable build first using the [build instructions](../README.md). Use a clean staging tree. On Windows include the Qt platform plugin, compiler runtime, libarchive and dependent DLLs. On macOS deploy and sign the complete app bundle before embedding. On Linux provide compatible system Qt, platform plugins, TLS backend, libarchive, C++ runtime and libc. Private libraries resolve relative to `$ORIGIN/lib`. An absolute Nix store dependency disqualifies a portable payload.

```sh
payload="$PWD/build/standalone/bin"
# On macOS use the directory containing the app bundle instead.
cmake -S . -B build/installed -DCMAKE_BUILD_TYPE=Release \
  -DLAUNCHER_DISTRIBUTION=installed -DSA_PORTABLE_PAYLOAD="$payload"
cmake --build build/installed --config Release
cmake --install build/installed --config Release --prefix "$PWD/build/deploy"
```

Use `package-managed` for an approved distribution package. Supply the same payload when shipping a portable edition that supports export after switching to installed storage. Configure again whenever the clean payload changes. Installed packaging requires the payload. The digest of its generated manifest is compiled into the exporter.

Portable export excludes saves, mods, player game files, personal paths, preferences, protected references and credentials. Archive-only export excludes the launcher and runtime too. For offline use on another computer, bring independently obtained official checksums and verify each package before play.

## Linux game prerequisites

The v0.5.0 Linux game also needs SDL2, EGL, GLES 2, Vulkan, OpenAL Soft, Ogg and Vorbis runtime libraries. Its README lists FFmpeg 6 for optional movie and audio support. Check the README in the selected release when preparing another distribution. The launcher can start a process whose dynamic loader then exits because a library is absent.
