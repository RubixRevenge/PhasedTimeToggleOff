# PhasedTimeToggleOff

This mod allows the user to toggle off the Phased Time power when it is still active.

The planned off switch preserves vanilla activation, duration, magnitude, power consumption, regeneration, and natural expiration. Native cleanup, overlapping effects, input coexistence, and below-cost cancellation are open research gates.

## Visual Studio setup

Use Visual Studio 2026 Developer PowerShell, MSVC v145 and a Windows SDK selected through `WindowsTargetPlatformVersion=10.0`. Record the exact compiler and SDK versions for every candidate. The solution has Debug and Release x64 configurations.

The proposed dependency baseline is Steam Starfield 1.16.244 with SFSE v0.2.21 at `48535cc4306ab345252bf740c20a1c6194929b0e`. Obtain the [tagged SFSE source](https://github.com/ianpatt/sfse/tree/v0.2.21) outside this repository, verify its checkout with `git rev-parse HEAD`, and set `SfseInclude` to the directory containing `PluginAPI.h`. The DLL project uses Utility mode when this property is absent and checks for the header when the property is supplied.

Once implementation and compilation are authorized, the Release DLL entry point is:

```powershell
MSBuild .\PhasedTimeToggleOff\PhasedTimeToggleOff.vcxproj /t:Rebuild /p:Configuration=Release /p:Platform=x64 "/p:SfseInclude=$sfseInclude"
```

Once test sources and compilation are authorized, build the standalone offline project directly:

```powershell
MSBuild .\tests\PhasedTimeToggleOff.Tests.vcxproj /t:Rebuild /p:Configuration=Release /p:Platform=x64
.\x64\Release\PhasedTimeToggleOff.Tests.exe
```

The offline project has no SFSE includes, game dependencies, plugin reference, or third-party test framework. Its future tests must use synthetic inputs and temporary fixtures.

Land reviewed changes through a feature branch and PR to `main`. See [packaging requirements](package/README.txt).
