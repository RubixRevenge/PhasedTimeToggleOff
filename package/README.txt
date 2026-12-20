Phased Time Toggle Off - packaging checks

Use an identified x64 Release build. Verify the DLL against its build record
and check the paired PDB GUID and age. Keep the symbols outside the archive.
Record the source, external header revision, compiler, linker, SDK and hashes.

Create PhasedTimeToggleOff.7z in a fresh versioned directory. Its root maps
to Starfield's Data folder. Include exactly these two files.

  PTTO_Readme.txt
  SFSE\Plugins\PhasedTimeToggleOff.dll

Use the readme in this directory with its PluginAPI.h notice. The unique
name avoids a README.txt collision with Sense Star Stuff Toggle Off.
Supply SFSE separately. Exclude diagnostic builds, logs and symbols.

Record the archive tool and version. Test integrity, extract into an empty
directory, compare both paths and SHA-256 hashes and record the archive
hash. Verify the downloaded release asset against that hash.
