# Build and test

The x64 solution contains the SFSE DLL and a standalone C++ test executable. Use Visual Studio 2026 with MSVC v145 and Windows SDK 10.0.26100.0. Build 1 used MSVC 14.52.37032.0, toolset 14.52.37025 and static Release CRT linkage.

Set `SfseInclude` to the folder containing [PluginAPI.h at the pinned SFSE revision](https://github.com/ianpatt/sfse/blob/48535cc4306ab345252bf740c20a1c6194929b0e/sfse/PluginAPI.h). For the IDE, set the environment variable before starting Visual Studio. With no value the plugin is a Utility project and produces no DLL. The test project remains available.

From Developer PowerShell in the repository root, with `$env:SfseInclude` set, run

```powershell
MSBuild .\PhasedTimeToggleOff.slnx /t:Rebuild /p:Configuration=Release /p:Platform=x64 "/p:SfseInclude=$env:SfseInclude" /nr:false
.\x64\Release\PhasedTimeToggleOff.Tests.exe
```

The standalone tests model input routing and hook installation. The optional Windows integration checks require Python 3, LLVM llvm-pdbutil, the exact Steam executable and the specific Sense Star Stuff Toggle Off build identified in [Offline.py](tests/Offline.py). Set `$gameRoot` to the game directory. The checks load the DLL into a disposable Python host and exercise refusal paths.

```powershell
python -B tests\Offline.py "$gameRoot" (Get-Command llvm-pdbutil.exe).Source
```

Keep the linker PDB under `x64\Release\obj\PhasedTimeToggleOff` with its matching DLL for private debugging. Offline checks do not establish game behavior. Use a feature branch and pull request for changes.
