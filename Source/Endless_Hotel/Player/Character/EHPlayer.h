// Copyright by 2025-2 WAP Game 2 team

#pragma once

#include "Character/EHCharacter.h"
#include "Type/Player/Type_Death.h"
#include "Type/Save/Type_Save.h"
#include <CoreMinimal.h>
#include <EHPlayer.generated.h>

UCLASS()
class ENDLESS_HOTEL_API AEHPlayer : public AEHCharacter
{
	GENERATED_BODY()

#pragma region Base

public:
	AEHPlayer(const FObjectInitializer& ObjectInitializer);

#pragma endregion

#pragma region Component

public:
	class UCameraComponent* GetCamera() { return Camera; }
	void SetControlRotation(bool bUseRotation);
	void SetCameraRotation(FRotator Target);
	void ToggleLighter();

private:
	UPROPERTY(EditAnywhere)
	TObjectPtr<class UCameraComponent> Camera;

	UPROPERTY(EditAnywhere)
	TObjectPtr<UStaticMeshComponent> Lighter;

#pragma endregion

#pragma region Movement

#define WALK_SPEED 300.f
#define RUN_SPEED 600.f

public:
	void SetWalkSpeed(float Value);

#pragma endregion

#pragma region Spawn

public:
	void RespawnPlayer();

private:
	UPROPERTY(EditAnywhere, Category = "Spawn")
	TMap<EGameProgression, FTransform> SpawnTransform;

#pragma endregion

#pragma region Die & Revive

public:
	void FreezeAnimation(bool bFreeze, float Duration = 0.f);

private:
	void DiePlayer(const EDeathReason& DeathReason);
	void RevivePlayer();
	void FinishRevivePlayer();

public:
	DECLARE_MULTICAST_DELEGATE_OneParam(FOnDie, const EDeathReason&);
	FOnDie OnDie;

	DECLARE_MULTICAST_DELEGATE(FOnRevive)
	FOnRevive OnRevive;

private:
	UPROPERTY(EditAnywhere, Category = "Die")
	TMap<EDeathReason, TObjectPtr<UAnimMontage>> DieMontage;

	bool bAlreadyDie = false;
	bool bWaitingForRespawnFloor = false;

#pragma endregion

#pragma region Interact

public:
	DECLARE_MULTICAST_DELEGATE_OneParam(FCanInteract, bool);
	FCanInteract CanInteract;

#pragma endregion

#pragma region Crouch

public:
	DECLARE_MULTICAST_DELEGATE_OneParam(FOnCrouched, bool);
	FOnCrouched OnCrouched;

#pragma endregion

#pragma region Hide

public:
	DECLARE_MULTICAST_DELEGATE_OneParam(FOnFaceCover, bool);
	FOnFaceCover OnFaceCover;

#pragma endregion

};