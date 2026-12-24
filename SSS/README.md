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
- Touch input is intended to enter through a CLEO opcode owned by SSS.
- Native game rendering and the final touch bridge still need to be connected and verified against the exact AML/CLEO/SAUtils versions installed on the target device.
- This is not yet a tested installable .so.

The original Danilo source remains archived under DaniloSource/ModPolicia/ for reference and is not included in this module's source list.
