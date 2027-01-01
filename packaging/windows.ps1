$ErrorActionPreference = 'Stop'
$PSNativeCommandUseErrorActionPreference = $true
$arch = $env:ARCH
if ($arch -notin 'x86','x64') { throw 'Expected x86 or x64' }
$triplet = "$arch-windows"
$toolchain = "$env:VCPKG_INSTALLATION_ROOT/scripts/buildsystems/vcpkg.cmake"
# Build Qt for the actual target, including 32-bit Windows.
if ($arch -eq "x86") {
    vcpkg install "qtbase[core,widgets,network,windeployqt,png,thread,future]:$triplet" "libarchive[core,lzma]:$triplet" --host-triplet $triplet --overlay-triplets="$PWD/packaging/triplets"
} else {
    vcpkg install "libarchive[core,lzma]:$triplet"
}
$prefix = "sa_modern_launcher-$env:VERSION-windows-$arch"
New-Item -ItemType Directory -Force dist | Out-Null
$portable = "$PWD/build/deploy-portable/bin"
foreach ($mode in 'portable','installed') {
    $payload = if ($mode -eq 'installed') { $portable } else { '' }
    cmake -S . -B "build/$mode" -G Ninja -DCMAKE_BUILD_TYPE=Release -DBUILD_TESTING=OFF `
        "-DCMAKE_TOOLCHAIN_FILE=$toolchain" "-DVCPKG_TARGET_TRIPLET=$triplet" `
        "-DVCPKG_HOST_TRIPLET=$triplet" "-DLAUNCHER_DISTRIBUTION=$mode" "-DSA_PORTABLE_PAYLOAD=$payload"
    cmake --build "build/$mode" --parallel 3
    $stage = "$PWD/build/deploy-$mode"
    cmake --install "build/$mode" --prefix $stage
    # windeployqt can supply a bootstrapper instead of the DLLs. Portable users
    # must be able to start on a clean machine without installing the CRT.
    $crt = Join-Path $env:VCToolsRedistDir "$arch/Microsoft.VC*.CRT"
    Copy-Item "$crt/*.dll" "$stage/bin/" -Force
    if (!(Test-Path "$stage/bin/msvcp140.dll")) { throw "Missing $arch runtime" }
    Get-ChildItem "$stage/bin/vc_redist.*.exe" | Remove-Item
    $exe = "$stage/bin/sa_modern_launcher.exe"
    $machine = if ($arch -eq 'x86') { '14C' } else { '8664' }
    if (!(dumpbin /headers $exe | Select-String "^\s+$machine machine")) { throw "Wrong CPU for $exe" }
    if (!(Test-Path "$stage/bin/tls/qschannelbackend.dll")) { throw 'Missing Windows TLS backend' }
    $process = Start-Process $exe -ArgumentList "--check-distribution $mode" -Wait -PassThru
    if ($process.ExitCode -ne 0) { throw "Failed $mode smoke test" }
}
Compress-Archive -Path "$portable/*" -DestinationPath "dist/$prefix-portable.zip"

$compiler = "$PWD/build/innosetup.exe"
Invoke-WebRequest https://github.com/jrsoftware/issrc/releases/download/is-6_7_4/innosetup-6.7.4.exe -OutFile $compiler
if ((Get-FileHash $compiler).Hash -ne 'a549929319f9120716677c685535ca4671e4b937b5fdc87e2585f32d8eb30e8c') {
    throw 'Unexpected Inno Setup download'
}
$inno = "$PWD/build/InnoSetup"
$install = Start-Process $compiler -Wait -PassThru -ArgumentList "/VERYSILENT /SUPPRESSMSGBOXES /NORESTART /CURRENTUSER /PORTABLE=1 /DIR=`"$inno`""
if ($install.ExitCode -ne 0) { throw 'Failed to install Inno Setup' }
& "$inno/ISCC.exe" "/DArch=$arch" "/DVersion=$env:VERSION" "/DOutput=$prefix-setup" packaging/launcher.iss
$setup = Start-Process "$PWD/dist/$prefix-setup.exe" -Wait -PassThru -ArgumentList '/VERYSILENT /SUPPRESSMSGBOXES /NORESTART /DIR="C:\Launcher Test"'
if ($setup.ExitCode -ne 0) { throw 'Installer smoke test failed' }
$check = Start-Process 'C:\Launcher Test\sa_modern_launcher.exe' -Wait -PassThru -ArgumentList '--check-distribution installed'
if ($check.ExitCode -ne 0) { throw 'Installed launcher smoke test failed' }
