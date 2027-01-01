// Copyright by 2025-2 WAP Game 2 team

#pragma once

#include "Actor/EHActor.h"
#include "Type/Anomaly/Type_AnomalyID.h"
#include "Type/Interact/Type_Interact.h"
#include "Type/Anomaly/Type_AnomalyRule.h"
#include <CoreMinimal.h>
#include <Anomaly_Event.generated.h>

#pragma region Declare

class AAnomaly_Object_Base;

USTRUCT()
struct FAnomalyActionInfo
{
	GENERATED_BODY()

public:
	FAnomalyActionInfo() = default;
	FAnomalyActionInfo(TArray<EInteractType> Inter, bool bOrdered = false) :Interactions(Inter), bIsOrdered(bOrdered)
	{
		if (Interactions.IsEmpty())
		{
			Interactions.Add(EInteractType::None);
		}
	}

public:
	TArray<EInteractType> Interactions = { EInteractType::None };
	bool bIsOrdered = false;
};

#pragma endregion

UCLASS(Blueprintable, BlueprintType)
class ENDLESS_HOTEL_API AAnomaly_Event : public AEHActor
{
	GENERATED_BODY()

#pragma region Base

public:
	AAnomaly_Event(const FObjectInitializer& ObjectInitializer = FObjectInitializer::Get());

protected:
	virtual void BeginPlay() override;

#pragma endregion

#pragma region Objects

public:
	UPROPERTY(VisibleAnywhere, Category = "Anomaly|Object")
	TArray<AActor*> LinkedObjects;

	TArray<TObjectPtr<UObject>> TargetAnomalyObjects;

#pragma endregion

#pragma region Anomaly

public:
	void NotifyAnomalyActionStarted();

protected:
	virtual void StartAnomalyAction();
	FAnomalyActionInfo GetRuleActionInfo() const;

public:
	EAnomalyID AnomalyID;
	EAnomalyRule Rule;

protected:
	TArray<TFunction<void(UObject*)>> AnomalyActions;
	bool bHasActionStarted = false;

#pragma endregion

#pragma region Verdicts

public:
	virtual void InteractSolveVerdict();

public:
	UPROPERTY(EditAnywhere, Category = "Anomaly|Verdict")
	bool bIsSolved = false;

protected:
	UFUNCTION()
	void SetVerdictMode(EAnomalyVerdictMode NewMode);

#pragma endregion

#pragma region Activity

public:
	virtual void SetAnomalyState();
	virtual void DisableAnomaly();

#pragma endregion

#pragma region Trigger

public:
	UPROPERTY(EditAnywhere, Category = "Trigger")
	TObjectPtr<class UBoxComponent> TriggerBox;

	UPROPERTY(EditAnywhere, Category = "Trigger")
	FTransform TriggerBox_Transform;

#pragma endregion

#pragma region StartType

protected:
	virtual void ActiveTrigger();

	UFUNCTION()
	virtual void OnTriggerBox(UPrimitiveComponent* OverlappedComp, AActor* OtherActor,
		UPrimitiveComponent* OtherComp, int32 OtherBodyIndex, bool bFromSweep, const FHitResult& SweepResult);

	virtual void ScheduleAnomaly(float Delay = 0.01f);

#pragma endregion

#pragma region Transform

public:
	UPROPERTY(EditAnywhere, Category = "Elevator")
	FName TargetElevatorID = "HotelElevator";

#pragma endregion

#pragma region Templete

public:
	template<typename T, typename... Args>
	T* DispatchToObject(void (T::* Func)(Args...), Args&&... InArgs)
	{
		for (UObject* Obj : TargetAnomalyObjects)
		{
			if (T* TypedObj = Cast<T>(Obj))
			{
				(TypedObj->*Func)(Forward<Args>(InArgs)...);
				return TypedObj;
			}
		}
		return nullptr;
	}

protected:
	template<typename ObjectType, typename... Args>
	void SetupAnomalyAction(void (ObjectType::* SelectedFunc)(Args...), FAnomalyActionInfo ActionInfo = FAnomalyActionInfo(), Args&&... FuncArgs)
	{
		AnomalyActions.Add([SelectedFunc, ActionInfo, FuncArgs...](UObject* Obj)
			{
				if (ObjectType* TargetObj = Cast<ObjectType>(Obj))
				{
					if constexpr (TIsDerivedFrom<ObjectType, AAnomaly_Object_Base>::IsDerived)
					{
						TargetObj->CorrectInteractTypes = ActionInfo.Interactions;
						TargetObj->bIsOrderedInteractTypes = ActionInfo.bIsOrdered;
					}
					(TargetObj->*SelectedFunc)(FuncArgs...);
				}
			});
	}

#pragma endregion

};