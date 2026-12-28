# T8 GSC Injector (BO4 1.26, PS4)

Port of the [T7 GSC Injector](https://github.com/0x1496FD0/T7-GSC-Injector) plugin by [0x1496FD0](https://github.com/0x1496FD0); offsets and formats come from [Atian COD Tools](https://github.com/ate47/atian-cod-tools) by [ATE47](https://github.com/ate47).

## Build
Same as the T7 project (OpenOrbis toolchain + GoldHEN Plugins SDK): `make` in t8_gsc_injector_ps4.

## Compile a script (on a PC)
    acts gscc -g bo4 -p ps4 -o mymenu path/to/script_folder
Server scripts (.gsc) only. No detours or client scripts (.csc). Give your script an autoexec function.

## Install
Exactly the same as the original T7 version. 

1. Copy the .prx to /data/GoldHEN/plugins
2. Register the plugin for your BO4 CUSA in plugins.ini
3. Put .gscc files in /data/T8 GSC Injector

## Use
Exactly the same as the original T7 version. 

Inject from a private lobby, before the match starts.  
L1+left/right on dpad picks a GSC script, L1+R3 injects it.

Make sure you only inject once you're in the menu for the game mode that you want to play.  
BO4 is different to BO3, in that if you want to inject an MP script, you have to actually be at the MP main menu.
Same for Zombies and Blackout. 

## Credits
- T7 GSC Injector prx plugin by 0x1496FD0.
- T8 research by ate47.

## Disclaimer

Claude was used in porting this project. 
