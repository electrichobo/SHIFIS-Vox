# Private Windows test installer

Build `build-release` first, then run `powershell -NoProfile -ExecutionPolicy Bypass -File installer/Build-TestInstaller.ps1` from the repository root. The output is the ignored `build-installer/SHIFIS-Vox-0.1.3-INTERNAL-Test-Setup.exe`. It carries the VST3 bundle, a SHA-256 manifest, and an install script. The builder uses the existing Visual Studio 2022 Build Tools and statically links the small setup launcher.

1. Copy the EXE to a 64-bit Windows test system. Close OBS, vMix, Resolve, and other VST3 hosts.
2. Run it normally for the machine-wide `Program Files\Common Files\VST3` location. Approve the Windows elevation prompt. Use `--user` from a terminal for the current-user VST3 location if machine installation is unavailable; a host must scan that location to discover it.
3. If setup reports missing Visual C++ runtime files, install the [current Microsoft Visual C++ Redistributable (x64)](https://learn.microsoft.com/en-us/cpp/windows/latest-supported-vc-redist/) and run setup again. Setup does not download or install prerequisites.
4. Restart the host and rescan VST3 plugins. Check the loaded binary's hash against the build output. Remove the test copy through Windows **Installed apps** when finished.

Setup refuses to replace a different `SHIFIS-Vox.vst3` at its target path. Uninstall removes the bundle only when its receipt and installed binary hash match. It leaves host projects and user presets alone. The EXE is unsigned, so Windows may show an unknown-publisher or SmartScreen prompt. Verify the SHA-256 before running a transferred copy. The setup is for the owner's private system checks; JUCE distribution terms and a clean-machine host test remain open.

For a package inspection without installation, run `SHIFIS-Vox-0.1.3-INTERNAL-Test-Setup.exe --extract <empty-folder>`. The extracted ZIP and manifest can be hashed independently. The internal `--test-target <absolute-bundle-path>` switch runs the full install path against an isolated `SHIFIS-Vox.vst3` folder for QA.
