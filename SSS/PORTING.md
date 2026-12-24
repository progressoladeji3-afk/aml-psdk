# Secret Service System native plugin

This build now compiles a complete, isolated copy of Danilo1301 Mod Polícia 1.6.2 source from `Plugin/`, rather than the former menu-only wrapper. The source layout, native menu implementation, touch/input handling, update loop, CLEO interface, SAUtils interface, and BASS integration are retained from the 1.6.2 source baseline.

Build output: `libSSS.so` (ARMv7).

Identity/configuration changes in this port:
- AML mod identity: `net.zylproductions.secretservicesystem`
- Display/internal mod name: `SecretServiceSystem`
- Config folder: `SecretServiceSystem`

Important: this is the faithful full-source porting baseline. Danilo's police-specific gameplay systems are still present in this baseline and must be converted into Secret Service systems in subsequent feature work. It is not being represented as a completed Secret Service gameplay conversion. Do not install it alongside the original Mod Polícia plugin because both contain the same inherited native systems and hooks.
