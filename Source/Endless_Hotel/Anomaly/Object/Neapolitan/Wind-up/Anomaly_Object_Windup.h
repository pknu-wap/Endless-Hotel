// Copyright by 2026-1 WAP Game 2 team

#pragma once

#include "Anomaly/Object/Neapolitan/Doll/Anomaly_Object_Doll.h"
#include <CoreMinimal.h>
#include <Anomaly_Object_Windup.generated.h>

UCLASS()
class ENDLESS_HOTEL_API AAnomaly_Object_Windup : public AAnomaly_Object_Doll
{
	GENERATED_BODY()

protected:
	enum class EWindupInteractStep : uint8
	{
		NeedStopSound,
		NeedBurn,
		Finished
	};

#pragma region Base

public:
	AAnomaly_Object_Windup(const FObjectInitializer& ObjectInitializer);

#pragma endregion

#pragma region Reset

public:
	virtual void InitializeOnAnomalySpawned() override;

#pragma endregion

#pragma region Set

public:
	void SetWindup();

private:
	FTimerHandle DelayHandle;

#pragma endregion

#pragma region Components

protected:
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Component")
	TObjectPtr<USkeletalMeshComponent> SKM_Windup;

#pragma region Sound

protected:
	UPROPERTY(EditAnywhere, Category = "Sound")
	float WindupPlayInterval = 3.0f;

	FTimerHandle WindupPlayHandle;

public:
	void StopWindup();

	void StartWindupLoop();
	void StartWrongLoop();

#pragma endregion

#pragma region Animation

protected:
	UPROPERTY(EditAnywhere, Category = "Animation")
	TObjectPtr<UAnimMontage> AM_Loop;

	UPROPERTY(EditAnywhere, Category = "Animation|Wrong")
	TObjectPtr<UAnimMontage> AM_Wrong;

	void PlayWindupAnimation();
	void PlayWrongMontage();

#pragma endregion

#pragma region Burn

protected:
	virtual void StartBurning() override;

#pragma endregion

#pragma region Interact

public:
	virtual void Interact(class AEHCharacter* Interacter) override;

	EWindupInteractStep CurrentInteractStep = EWindupInteractStep::NeedStopSound;

#pragma endregion

};