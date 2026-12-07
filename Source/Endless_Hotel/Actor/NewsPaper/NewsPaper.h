// Copyright by 2026-1 WAP Game 2 team

#pragma once

#include "Actor/EHActor.h"
#include <CoreMinimal.h>
#include <NewsPaper.generated.h>

UCLASS()
class ENDLESS_HOTEL_API ANewsPaper : public AEHActor
{
	GENERATED_BODY()
	
#pragma region Base

private:
	ANewsPaper(const FObjectInitializer& ObjectInitializer);

#pragma endregion

#pragma region NewsPaper

public:
	void AttachToHand();
	void DisappearNewsPaper();

private:
	UPROPERTY(EditDefaultsOnly)
	TObjectPtr<UStaticMeshComponent> SM_NewsPaper;

	UPROPERTY(EditDefaultsOnly, Category = "NewsPaper")
	TObjectPtr<USoundWave> SW_NewsPaper;

	UPROPERTY()
	TObjectPtr<UMaterialInstanceDynamic> MID_NewsPaper;

	FTimerHandle OpacityHandle;
	float OpacityValue = 1.f;

	UPROPERTY(EditDefaultsOnly)
	TObjectPtr<class UCineCameraComponent> Camera;

#pragma endregion

};