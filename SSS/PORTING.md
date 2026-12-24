# Secret Service System — menu-only native build

This build uses Danilo1301's original Mod Polícia 1.6.2 menu engine source:
- menu/Draw.cpp and Draw.h
- menu/Menu.cpp and Menu.h
- menu/Item.cpp and Item.h
- menu/Window.cpp and Window.h

SSS-specific menu content and career actions live in SSS.cpp. Touch input and the CLEO draw bridge are kept in the SSS project.

The native build intentionally does **not** compile or initialize Danilo's police gameplay modules, police configuration migration, police department, callouts, chase, pullover, ambulance, police vehicle/ped systems, or police audio hooks.

AML identity: net.zylproductions.secretservicesystem
Display name: SecretServiceSystem
Config/log folder: SecretServiceSystem
Output library: libSSS.so (armeabi-v7a)

Only AML and CLEO are required for this menu-only stage. SAUtils and BASS are not initialized because this stage has no gameplay/audio features.

Do not install the old full-source test build. Use only the new menu-only artifact after its build succeeds.
