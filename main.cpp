#include <mod/amlmod.h>
#include <mod/logger.h>

// Minimal load test: no game hooks or memory patches.
MYMOD(net.progressoladeji.fbi_tactical, FBI Tactical Test, 0.1, Progress)

ON_MOD_LOAD()
{
    logger->SetTag("FBI Tactical Test");
    logger->Info("FBI Tactical plugin loaded successfully.");
}
