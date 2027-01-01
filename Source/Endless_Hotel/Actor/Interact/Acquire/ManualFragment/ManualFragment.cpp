// Copyright by 2026-1 WAP Game 2 team

#include "Actor/Interact/Acquire/ManualFragment/ManualFragment.h"
#include "GameSystem/SubSystem/AnomalyPoolSubsystem.h"
#include "GameSystem/SubSystem/AnomalyVerdictSubsystem.h"
#include "GameSystem/SubSystem/SteamSubsystem.h"
#include "UI/Base/Manual/UI_Manual_Rule.h"
#include <Components/WidgetComponent.h>
#include <TimerManager.h>

#pragma region Base

AManualFragment::AManualFragment(const FObjectInitializer& ObjectInitializer)
	:Super(ObjectInitializer)
{
	Comp_Description = CreateDefaultSubobject<UWidgetComponent>(TEXT("Comp_Description"));
	Comp_Description->SetupAttachment(RootComponent);
}

void AManualFragment::BeginPlay()
{
	Super::BeginPlay();

	auto* UI_ManualRule = Cast<UUI_Manual_Rule>(Comp_Description->GetUserWidgetObject());
	UI_ManualRule->SetDescriptionText(Description);

	auto* PoolSubsystem = GetGameInstance()->GetSubsystem<UAnomalyPoolSubsystem>();
	if (PoolSubsystem->AnomalyRules.Contains(NewRule))
	{
		Destroy();
	}
	else
	{
		auto* VerdictSubsystem = GetGameInstance()->GetSubsystem<UAnomalyVerdictSubsystem>();
		VerdictSubsystem->OnAnomalyStateChanged.AddUObject(this, &ThisClass::SetManualFragment);
		VerdictSubsystem->OnAnomalyActionStarted.AddUObject(this, &ThisClass::OnAnomalyActionStarted);
		SetManualFragment();
	}
}

void AManualFragment::EndPlay(EEndPlayReason::Type EndPlayReason)
{
	if (auto* World = GetWorld())
	{
		World->GetTimerManager().ClearTimer(VisibilityHandle);
	}

	if (auto* GameInstance = GetGameInstance())
	{
		if (auto* VerdictSubsystem = GameInstance->GetSubsystem<UAnomalyVerdictSubsystem>())
		{
			VerdictSubsystem->OnAnomalyStateChanged.RemoveAll(this);
			VerdictSubsystem->OnAnomalyActionStarted.RemoveAll(this);
		}
	}

	Super::EndPlay(EndPlayReason);
}

#pragma endregion

#pragma region Acquire

void AManualFragment::SaveAcquireData()
{
	if (auto* World = GetWorld())
	{
		World->GetTimerManager().ClearTimer(VisibilityHandle);
	}

	const auto* GameInstance = GetGameInstance();
	auto* Subsystem = GameInstance->GetSubsystem<UAnomalyPoolSubsystem>();
	Subsystem->AddAnomalyRule(NewRule);

	if (Subsystem->IsCollectedAllRule())
	{
		auto* SteamSub = GameInstance->GetSubsystem<USteamSubsystem>();
		SteamSub->UnlockAchievement(EAchievementID::Manual);
	}
}

#pragma endregion

#pragma region Setting

void AManualFragment::SetManualFragment()
{
	if (auto* World = GetWorld())
	{
		World->GetTimerManager().ClearTimer(VisibilityHandle);
	}
	bHasScheduledVisibility = false;
	auto* Subsystem = GetGameInstance()->GetSubsystem<UAnomalyVerdictSubsystem>();
	const bool bIsTargetAnomaly = Subsystem->CurrentAnomalyID == AppearAnomaly;
	if (!bIsTargetAnomaly)
	{
		SetFragmentActive(false);
		return;
	}
	Subsystem->SetHasAnomalyRule(true);
	if (VisibilityDelay <= 0.f)
	{
		SetFragmentActive(true);
		return;
	}
	SetFragmentActive(false);
}

void AManualFragment::OnAnomalyActionStarted(const EAnomalyID StartedAnomalyID)
{
	if (StartedAnomalyID != AppearAnomaly || VisibilityDelay <= 0.f || bHasScheduledVisibility)
	{
		return;
	}

	StartVisibilityTimer();
}

void AManualFragment::StartVisibilityTimer()
{
	auto* World = GetWorld();
	if (!World)
	{
		return;
	}
	bHasScheduledVisibility = true;
	World->GetTimerManager().ClearTimer(VisibilityHandle);
	World->GetTimerManager().SetTimer(VisibilityHandle,FTimerDelegate::CreateWeakLambda(this, [this]()
		{
			SetFragmentActive(true);
		}), VisibilityDelay, false);
}

void AManualFragment::SetFragmentActive(const bool bActive)
{
	Object->SetVisibility(bActive, true);
	SetActorEnableCollision(bActive);
	Component_Interact->ActiveInteract(bActive);
}

#pragma endregion