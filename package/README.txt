Phased Time Toggle Off packaging requirements

Future packages require explicit approval and a fresh x64 Release DLL from
the authorized build of an identified source commit. Capture the DLL path,
SHA-256, build configuration, source commit, SFSE commit and exact toolchain
versions in the build record. An existing x64/Release output is insufficient.
Verify the input hash against that record before staging.

Use a clean staging directory. The archive root maps to the game's Data
directory. Allow only README.txt and SFSE/Plugins/PhasedTimeToggleOff.dll.
Include applicable acknowledgments and license notices in the README after
the redistribution review. Supply SFSE separately.

Record the 7-Zip version, test archive integrity, extract into a separate
temporary directory, check the exact file list and payload hashes, and record
the final archive SHA-256. Choose a new archive path for each candidate.
