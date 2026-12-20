// SPDX-License-Identifier: BUSL-1.1
// docs/OGBrawlerPresenterTestCommands-rationale.md

#include "OGBrawlerPresenterTestCommands.h"

#if !UE_BUILD_SHIPPING

#include "Algo/StableSort.h"
#include "Containers/Ticker.h"
#include "HAL/IConsoleManager.h"
#include "HAL/PlatformTime.h"
#include "Misc/OutputDeviceRedirector.h"
#include "OGBrawlerPresentationUnreal/IOGBrawlerPresenter.h"
#include "OGBrawlerPresentationUnreal/OGBrawlerPresenterRegistry.h"

namespace
{
	class FOGBrawlerEmptyTestPresenter final : public IOGBrawlerPresenter
	{
	public:
		virtual FName GetId() const override { return FName(TEXT("test")); }

		virtual int32 GetPriority() const override { return 1; }

		virtual UOGBrawlerPresenterComponent* CreateFor(APawn&) const override { return nullptr; }
	};

	struct FScheduledCommand
	{
		double atSeconds = 0.0;
		FString command;
	};

	FOGBrawlerEmptyTestPresenter GTestPresenter;
	bool GTestPresenterRegistered = false;
	TArray<FScheduledCommand> GSchedule;
	double GScheduleStartSeconds = 0.0;
	FTSTicker::FDelegateHandle GScheduleTicker;

	void registerTestPresenter()
	{
		if (GTestPresenterRegistered)
		{
			UE_LOG(LogOGBrawlerPresenter, Warning, TEXT("[PresenterTest.Register] already registered"));
			return;
		}
		FOGBrawlerPresenterRegistry::Register(GTestPresenter);
		GTestPresenterRegistered = true;
	}

	bool tickSchedule(float)
	{
		const double elapsed = FPlatformTime::Seconds() - GScheduleStartSeconds;
		while (GSchedule.Num() > 0 && GSchedule[0].atSeconds <= elapsed)
		{
			const FString command = GSchedule[0].command;
			GSchedule.RemoveAt(0);
			UE_LOG(LogOGBrawlerPresenter, Log, TEXT("[PresenterTest.Run] at=%.1f command=%s"), elapsed, *command);
			IConsoleManager::Get().ProcessUserConsoleInput(*command, *GLog, nullptr);
		}
		if (GSchedule.Num() == 0)
			GScheduleTicker.Reset();
		return GSchedule.Num() > 0;
	}

	void schedule(const TArray<FString>& args)
	{
		TArray<FString> items;
		FString::Join(args, TEXT(" ")).ParseIntoArray(items, TEXT("|"));
		TArray<FScheduledCommand> parsed;
		for (const FString& item : items)
		{
			FString seconds;
			FString command;
			if (!item.Split(TEXT(":"), &seconds, &command) || !seconds.IsNumeric() || command.TrimStartAndEnd().IsEmpty())
			{
				UE_LOG(LogOGBrawlerPresenter, Error, TEXT("[PresenterTest.Schedule] refused item '%s': expected <seconds>:<command>"), *item);
				return;
			}
			parsed.Add(FScheduledCommand{ FCString::Atod(*seconds), command.TrimStartAndEnd() });
		}
		Algo::StableSortBy(parsed, &FScheduledCommand::atSeconds);
		GSchedule = MoveTemp(parsed);
		GScheduleStartSeconds = FPlatformTime::Seconds();
		UE_LOG(LogOGBrawlerPresenter, Log, TEXT("[PresenterTest.Schedule] commands=%d"), GSchedule.Num());
		if (!GScheduleTicker.IsValid() && GSchedule.Num() > 0)
			GScheduleTicker = FTSTicker::GetCoreTicker().AddTicker(FTickerDelegate::CreateStatic(&tickSchedule));
	}

	FAutoConsoleCommand GRegisterCommand(TEXT("og.Brawler.PresenterTest.Register"),
		TEXT("Development only: registers the empty presenter 'test' (priority 1), which creates no component, so a "
			 "brawler under it draws no body. For proving the og.Brawler.Presenter switch."),
		FConsoleCommandDelegate::CreateStatic(&registerTestPresenter));

	FAutoConsoleCommand GScheduleCommand(TEXT("og.Brawler.PresenterTest.Schedule"),
		TEXT("Development only: og.Brawler.PresenterTest.Schedule <seconds>:<command>|<seconds>:<command>|... runs each "
			 "console command that many seconds after this command, for -ExecCmds runs."),
		FConsoleCommandWithArgsDelegate::CreateStatic(&schedule));
}

void presenterTestCommands::shutdown()
{
	if (GScheduleTicker.IsValid())
	{
		FTSTicker::GetCoreTicker().RemoveTicker(GScheduleTicker);
		GScheduleTicker.Reset();
	}
	GSchedule.Reset();
	if (GTestPresenterRegistered)
	{
		FOGBrawlerPresenterRegistry::Unregister(GTestPresenter);
		GTestPresenterRegistered = false;
	}
}

#endif
