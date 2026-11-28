# REPRINT 0.2.0 development installers

Windows setup includes x64 VST3, optional standalone, matching UI icon, current PDF/Markdown guides, GPLv3 notices and full corresponding source. All-users elevation preserves component/folder selections and continues installation automatically after UAC approval. The success message identifies the VST3 bundle. All-users VST3: C:\Program Files\Common Files\VST3\REPRINT.vst3. Per-user VST3: %LOCALAPPDATA%\Programs\Common\VST3\REPRINT.vst3. No product or plugin identity changes were made.

The Mac ZIP contains an icon-bearing REPRINT Setup.app that builds locally. The corresponding-source ZIP also contains an executable BUILD-ON-MAC.command. Both paths require CMake and Xcode Command Line Tools. They configure Release, compile universal arm64/x86_64 VST3/AU/standalone, run tests, verify architectures/signatures and create a native .pkg. Mac compilation and installation must still be run and verified on the available Mac. This is not a precompiled Mac release.

After installing the .pkg, run installer/macos/validate-installed.command. It verifies the installed bundles and runs auval, writing REPRINT-Mac-Validation.txt to the Mac Desktop. Return that report together with build.log to diagnose native failures. Build artifacts and logs are under ~/Library/Application Support/REPRINT/Build-0.2.0 for BUILD-ON-MAC.command, or Setup-0.2.0 for the Setup.app launcher.

Optional signing: REPRINT_APP_SIGN_IDENTITY and REPRINT_INSTALLER_SIGN_IDENTITY select installed Developer ID identities. Without them, bundles are ad hoc signed and the package has no publisher signature or notarization. No certificate or credentials are shipped. Signing/notarization is separate from successful compilation and host validation.

Windows isolated install/remove tests and payload checks avoid system/registry modifications. The previous administrator-handoff correction is retained. Public Shopify files are not replaced by this development packaging process.

Select Standalone development app and Desktop shortcut to create a REPRINT launcher on your desktop (Public Desktop for all-users installation). Both Windows executables and the shortcut use the REPRINT front-panel icon.
