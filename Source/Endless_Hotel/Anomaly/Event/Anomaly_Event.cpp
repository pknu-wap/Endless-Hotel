// Copyright by 2025-2 WAP Game 2 team

#include "Anomaly/Event/Anomaly_Event.h"
#include "Neapolitan/Anomaly_Event_Neapolitan.h"
#include "GameSystem/SubSystem/FloorProgressSubsystem.h"
#include "GameSystem/SubSystem/AnomalyVerdictSubsystem.h"
#include "GameSystem/SubSystem/AnomalyPoolSubsystem.h"
#include "Anomaly/Object/Neapolitan/Anomaly_Object_Neapolitan.h"
#include "Player/Character/EHPlayer.h"
#include <Engine/GameInstance.h>
#include <Components/BoxComponent.h>

#pragma region Base

AAnomaly_Event::AAnomaly_Event(const FObjectInitializer& ObjectInitializer)
	: Super(ObjectInitializer)
{
	TriggerBox = CreateDefaultSubobject<UBoxComponent>(TEXT("TriggerBox"));
	SetRootComponent(TriggerBox);
	TriggerBox->SetCollisionEnabled(ECollisionEnabled::NoCollision);
}

void AAnomaly_Event::BeginPlay()
{
	Super::BeginPlay();

	TriggerBox->SetWorldTransform(TriggerBox_Transform);

	auto* SubSystem = GetGameInstance()->GetSubsystem<UFloorProgressSubsystem>();
	SubSystem->FloorChange_Disable.AddUObject(this, &ThisClass::DisableAnomaly);
}

#pragma endregion

#pragma region Anomaly

void AAnomaly_Event::StartAnomalyAction()
{
	for (const auto& Action : AnomalyActions)
	{
		Action(this);
	}

	for (UObject* TargetObj : TargetAnomalyObjects)
	{
		if (AAnomaly_Object_Base* AnomalyObj = Cast<AAnomaly_Object_Base>(TargetObj))
		{
			if (!AnomalyObj->ExecuteAnomalies.Contains(AnomalyID))
			{
				continue;
			}
		}
		for (const auto& Action : AnomalyActions)
		{
			Action(TargetObj);
		}
	}
}

void AAnomaly_Event::NotifyAnomalyActionStarted()
{
	if (bHasActionStarted)
	{
		return;
	}
	bHasActionStarted = true;

	if (auto* GameInstance = GetGameInstance())
	{
		if (auto* Sub = GameInstance->GetSubsystem<UAnomalyVerdictSubsystem>())
		{
			Sub->OnAnomalyActionStarted.Broadcast(AnomalyID);
		}
	}
}

FAnomalyActionInfo AAnomaly_Event::GetRuleActionInfo() const
{
	switch (Rule)
	{
	case EAnomalyRule::FlipObject:
		return FAnomalyActionInfo({ EInteractType::Rotate });
	case EAnomalyRule::BurnObject:
		return FAnomalyActionInfo({ EInteractType::Burn });
	case EAnomalyRule::ResetObject:
		return FAnomalyActionInfo({ EInteractType::Restore });
	case EAnomalyRule::TurnOffSound:
		return FAnomalyActionInfo({ EInteractType::TurnOff });
	default:
		return FAnomalyActionInfo();
	}
}

#pragma endregion

#pragma region Verdicts

void AAnomaly_Event::SetVerdictMode(EAnomalyVerdictMode NewMode)
{
	auto* Sub = GetGameInstance()->GetSubsystem<UAnomalyVerdictSubsystem>();
	Sub->SetVerdictMode(NewMode);
}

#pragma endregion

#pragma region Activity

void AAnomaly_Event::SetAnomalyState()
{
	TargetAnomalyObjects.Empty();
	for (auto* FoundActor : LinkedObjects)
	{
		auto* AnomalyObject = Cast<AAnomaly_Object_Base>(FoundActor);

		if (!AnomalyObject->ExecuteAnomalies.Contains(AnomalyID))
		{
			continue;
		}
		if (AnomalyObject->bShouldInteract && this->IsA<AAnomaly_Event_Neapolitan>())
		{
			AnomalyObject->SetSolvedFalse();
		}
		TargetAnomalyObjects.Add(AnomalyObject);
		AnomalyObject->SetOwnerAnomalyEvent(this);
	}
}

void AAnomaly_Event::DisableAnomaly()
{
	if (!IsValid(this) || IsActorBeingDestroyed())
	{
		return;
	}
	for (const auto& Obj : TargetAnomalyObjects)
	{
		if (auto* Base = Cast<AAnomaly_Object_Base>(Obj))
		{
			Base->ClearOwnerAnomalyEvent();
		}
	}
	this->LinkedObjects.Empty();
	this->TargetAnomalyObjects.Empty();
	this->Destroy();
}

#pragma endregion

#pragma region StartType

void AAnomaly_Event::ActiveTrigger()
{
	TriggerBox->SetCollisionEnabled(ECollisionEnabled::QueryOnly);

	TriggerBox->OnComponentBeginOverlap.RemoveDynamic(this, &ThisClass::OnTriggerBox);
	TriggerBox->OnComponentBeginOverlap.AddUniqueDynamic(this, &ThisClass::OnTriggerBox);
}

void AAnomaly_Event::OnTriggerBox(UPrimitiveComponent* OverlappedComp, AActor* OtherActor,
	UPrimitiveComponent* OtherComp, int32 OtherBodyIndex, bool bFromSweep, const FHitResult& SweepResult)
{
	AEHPlayer* Player = Cast<AEHPlayer>(OtherActor);
	if (!Player) return;
	StartAnomalyAction();
	TriggerBox->SetCollisionEnabled(ECollisionEnabled::NoCollision);
}

void AAnomaly_Event::ScheduleAnomaly(float Delay)
{
	FTimerHandle DelayHandle;
	GetWorld()->GetTimerManager().SetTimer(DelayHandle, FTimerDelegate::CreateWeakLambda(
		this,
		[this]()
		{
			StartAnomalyAction();
		}), Delay, false);
}

#pragma endregion

#pragma region Verdict

void AAnomaly_Event::InteractSolveVerdict()
{
	auto* Sub = GetGameInstance()->GetSubsystem<UAnomalyVerdictSubsystem>();
	bool bAllSolved = true;

	for (const auto& AnomalyObject : TargetAnomalyObjects)
	{
		AAnomaly_Object_Base* AnomalyBase = Cast<AAnomaly_Object_Base>(AnomalyObject);
		if (!AnomalyBase)
		{
			continue;
		}
		if (!AnomalyBase->bSolved)
		{
			bAllSolved = false;
			break;
		}
	}
	bIsSolved = bAllSolved;
	Sub->SetIsAnomalySolved(bIsSolved);
}

#pragma endregion