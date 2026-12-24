# Secret Service System — native menu module

This directory is the clean build target for **libSSS.so**. It is separate from the imported Danilo source archive.

## Dependency policy

The only external dependencies are AML, CLEO, SAUtils and BASS. MenuVSL is not used: no MenuVSL interface is loaded, no MenuVSL shared library is required, and no MenuVSL headers or implementation are included in this build target.

## Build target

- Android NDK, armeabi-v7a, C++17
- Output module: SSS, producing libSSS.so

## Current status

- Standalone SSS menu state/input core created.
- Six main career destinations and close behavior defined.
- Native rendering layer added: RenderWare 2D rectangles plus GTA CFont text calls, resolved at runtime from libGTASA.
- SAUtils menu-render callback now updates and draws the SSS interface.
- Touch currently enters through the SSS-owned CLEO opcode and GTA cached-touch coordinates; this bridge still needs an in-game test and may need symbol/API adjustment for the exact game build.
- Runtime symbol availability, rendering state compatibility, and compilation have not yet been verified on-device.
- This is not yet a tested installable .so.

The original Danilo source remains archived under DaniloSource/ModPolicia/ for reference and is not included in this module's source list.
