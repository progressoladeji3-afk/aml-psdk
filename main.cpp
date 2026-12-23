#include <mod/amlmod.h>
#include <mod/logger.h>

// This plugin targets GTA San Andreas Android and requires AML 1.3.0 or newer.
MYMOD(net.progressoladeji.fbi_tactical, FBI Tactical Test, 0.1, Progress)
NEEDGAME(com.rockstargames.gtasa)

BEGIN_DEPLIST()
    ADD_DEPENDENCY_VER(net.rusjj.aml, 1.3.0)
END_DEPLIST()

// Keep the loader entry point explicit so the source does not depend on
// newer convenience callback macros in amlmod.h.
extern "C" __attribute__((visibility("default"))) void OnModLoad()
{
    logger->SetTag("FBI Tactical Test");
    logger->Info("FBI Tactical plugin loaded successfully.");
}
