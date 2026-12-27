#include "CoreMinimal.h"
#include "CallowayInstance.h"
#include "Modules/ModuleManager.h"

class FCallowayModule : public FDefaultGameModuleImpl
{
	virtual void StartupModule() override { if (!GIsEditor && !IsRunningCommandlet()) UCallowayInstance::OwnTask(); }
};
IMPLEMENT_PRIMARY_GAME_MODULE(FCallowayModule, TheCalloway, "TheCalloway");
