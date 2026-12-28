# T8 GSC Injector (BO4 1.26, PS4, GoldHEN)

Untested on hardware. Port of the T7 plugin; offsets and formats come from Atian COD Tools.

## Build
Same as the T7 project (OpenOrbis toolchain + GoldHEN Plugins SDK): `make` in t8_gsc_injector_ps4.

## Compile a script (on a PC)
    acts gscc -g bo4 -p ps4 -o mymenu path/to/script_folder
Server scripts (.gsc) only. No detours or client scripts (.csc). Give your script an autoexec function.

## Install
1. Copy the .prx to /data/GoldHEN/plugins and register it for your BO4 CUSA in plugins.ini
2. Put .gscc files in /data/T8 GSC Injector

## Use
Inject from a private lobby, before the match starts. L1+R3 injects, L1+left/right picks a file.

## Credits
T7 GSC Injector by 0x1496FD0; T8 research by ate47 (Atian COD Tools). Check both licences before distributing.
