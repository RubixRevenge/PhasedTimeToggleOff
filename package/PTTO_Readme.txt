Phased Time Toggle Off | Build 1
RubixRevenge

Use the normal Power control to activate Phased Time. While the power
is still active and selected, press Power again to end it early.
Time returns to normal without a second cast. You can also let the
power expire naturally. Cancellation was silent in testing.

Requirements
  Steam Starfield 1.16.244.0 for Windows x64
  Starfield Script Extender (SFSE) 0.2.21, installed separately

Installation
  Close Starfield. In Vortex, install this archive, enable the mod
  and deploy. Launch the game through SFSE.
  For manual installation, extract the archive into Starfield's Data
  folder. The plugin belongs at Data\SFSE\Plugins\PhasedTimeToggleOff.dll.

No settings or additional key bindings are needed. This plugin does
not require Address Library. Both toggles worked with Sense Star Stuff
Toggle Off installed. Cancellation below the normal casting cost has
not been verified.

Troubleshooting
  Check %LOCALAPPDATA%\Starfield\PhasedTimeToggleOff.log for startup
  details. This build checks the game executable and SFSE version.
  After a game update, check compatibility before enabling the mod.

Removal
  Close Starfield, remove the mod in Vortex and deploy. For a manual
  installation, remove only the DLL listed above and Data\PTTO_Readme.txt.

Acknowledgment
This applies to sfse/PluginAPI.h:

Copyright (c) 2023 Ian Patterson

Permission is hereby granted, free of charge, to any person obtaining a copy
of this software and associated documentation files (the "Software"), to deal
in the Software without restriction, including without limitation the rights
to use, copy, modify, merge, publish, distribute, sublicense, and/or sell
copies of the Software, and to permit persons to whom the Software is
furnished to do so, subject to the following conditions:

The above copyright notice and this permission notice shall be included in all
copies or substantial portions of the Software.

THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR
IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,
FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE
AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER
LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM,
OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN THE
SOFTWARE.
