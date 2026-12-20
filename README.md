# Phased Time Toggle Off

Press **Power** again while Phased Time is active and selected to end it early. Let it run and it expires normally. There are no new key bindings or settings.

## Install

1. Use **Steam Starfield 1.16.244.0** on Windows x64 with **SFSE 0.2.21** installed separately. The plugin checks the executable and SFSE version at startup.
2. Download [PhasedTimeToggleOff.7z](https://github.com/RubixRevenge/PhasedTimeToggleOff/releases/download/v1.0.0/PhasedTimeToggleOff.7z) from [Releases](https://github.com/RubixRevenge/PhasedTimeToggleOff/releases). The automatic source archives contain no built plugin.
3. With Starfield closed, install the 7z in Vortex, enable it and deploy. Launch through SFSE.

For a manual install, extract the archive into the game's Data directory. Check for `Data\SFSE\Plugins\PhasedTimeToggleOff.dll`. No Address Library is required.

## What to expect

Use the normal Power control to cast. Once time slows, press it again to cancel without a second cast. Watch for normal time to resume. Cancellation was silent in testing.

The Xbox controller test covered activation, natural expiration, cancellation and reactivation with Sense Star Stuff Toggle Off installed. Both toggles worked in that configuration. Cancellation below the normal casting cost, alternate load orders and a separate minimal installation remain unverified.

If it does not load, check `%LOCALAPPDATA%\Starfield\PhasedTimeToggleOff.log` for startup diagnostics. After a game update, check compatibility before enabling the plugin.

To uninstall, close Starfield, remove the mod in Vortex and deploy. For a manual installation remove the plugin DLL and `Data\PTTO_Readme.txt`.

## Permissions

See [Permissions](PERMISSIONS.md) for personal use, redistribution, ports and derivative works.

## Development

Open [PhasedTimeToggleOff.slnx](PhasedTimeToggleOff.slnx) in Visual Studio 2026. See [build and test instructions](BUILD.md) and [packaging checks](package/README.txt).
