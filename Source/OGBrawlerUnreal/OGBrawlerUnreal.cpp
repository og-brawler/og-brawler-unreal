// SPDX-License-Identifier: BUSL-1.1
// docs/OGBrawlerUnreal-rationale.md

#include "OGBrawlerUnreal.h"
#include "OGBrawlerUnreal/OGBuildIdentityUImpl.h"
#include "OGBrawlerUnreal/OGBrawlerDebugPresenterComponent.h"
#include "OGBrawlerUnreal/OGBrawlerPresenterTestCommands.h"
#include "OGBrawlerPresentationUnreal/OGBrawlerPresenterRegistry.h"
#include "Modules/ModuleManager.h"
#include "OGNetUnreal/OGNetDriver.h"
#include "OGNetUnreal/OGNetSimLanes.h"
#include "Templates/UniquePtr.h"
#include <OGBrawler/ConsoleCommandsNamedPipeServer.h>

#if PLATFORM_WINDOWS
#include <thread>
#endif

#include "OGSimulation/CompilerControl.h"
OGSIM_OPTIMIZE_OFF

TUniquePtr<IOGNetSimLanes> makeBrawlerSimNetLanes(UOGNetDriver& driver, bool bIsServer);

class FOGBrawlerUEModule : public FDefaultGameModuleImpl
{
public:
    virtual void StartupModule() override
    {
        buildIdentityUImpl::registerNetworkVersionHook();
        UOGNetDriver::SetSimLanesFactory(&makeBrawlerSimNetLanes);
        FOGBrawlerPresenterRegistry::Register(UOGBrawlerDebugPresenterComponent::Presenter());

#if PLATFORM_WINDOWS
        std::thread(DAttackPipeServer::NamedPipeServer).detach();
#endif
    }

    virtual void ShutdownModule() override
    {
#if !UE_BUILD_SHIPPING
        presenterTestCommands::shutdown();
#endif
        FOGBrawlerPresenterRegistry::Unregister(UOGBrawlerDebugPresenterComponent::Presenter());
    }
};

IMPLEMENT_PRIMARY_GAME_MODULE(FOGBrawlerUEModule, OGBrawlerUnreal, "OGBrawlerUnreal");

OGSIM_OPTIMIZE_ON
