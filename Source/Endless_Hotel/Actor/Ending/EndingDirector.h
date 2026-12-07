// Copyright by 2026-1 WAP Game 2 team

#pragma once

#include "Actor/EHActor.h"
#include <CoreMinimal.h>
#include <EndingDirector.generated.h>

USTRUCT(BlueprintType)
struct FTalkInfo
{
	GENERATED_BODY()

public:
	UPROPERTY(EditDefaultsOnly, Category = "Sound")
	TObjectPtr<USoundWave> SW_Dialogue;

	UPROPERTY(EditDefaultsOnly, Category = "UI")
	FText SubTitle;
};

UCLASS()
class ENDLESS_HOTEL_API AEndingDirector : public AEHActor
{
	GENERATED_BODY()
	
#pragma region Base

private:
	AEndingDirector(const FObjectInitializer& ObjectInitializer);

protected:
	virtual void BeginPlay() override;
	virtual void EndPlay(EEndPlayReason::Type EndPlayReason) override;

#pragma endregion

#pragma region Ending

private:
	void DirectPlayerAction();
	void FreezePlayerAnimation(float Delay, float Duration);

	UFUNCTION()
	void OnTalkFinished();

	void ZoomInPicture();

private:
	UPROPERTY(EditDefaultsOnly, Category = "Ending|Player")
	FTransform HospitalTrans;

	UPROPERTY(EditDefaultsOnly, Category = "Ending|Player")
	TObjectPtr<UAnimMontage> AM_TrueEnding;

	UPROPERTY(EditDefaultsOnly)
	TObjectPtr<class UAudioComponent> AC_Talk;

	UPROPERTY(EditDefaultsOnly, Category = "Ending|Talk")
	float TalkDelay = 7.f;

	UPROPERTY(EditDefaultsOnly, Category = "Ending|Talk")
	TArray<FTalkInfo> TalkInfo;

	int32 TalkIndex = 0;

	UPROPERTY(EditDefaultsOnly, Category = "Ending|NewsPaper")
	TSubclassOf<class ANewsPaper> NewsPaperClass;

	UPROPERTY()
	TObjectPtr<class ANewsPaper> NewsPaper;

	UPROPERTY(EditDefaultsOnly, Category = "Ending|NewsPaper")
	FTransform NewsPaperTrans;

	UPROPERTY(EditDefaultsOnly, Category = "Ending|NewsPaper")
	float PickUpDelay = 71.f;

	UPROPERTY(EditDefaultsOnly, Category = "Ending|NewsPaper")
	float ZoomDelay = 79.f;

	UPROPERTY(EditDefaultsOnly, Category = "Ending|NewsPaper")
	float ZoomDuration = 5.f;

	UPROPERTY(EditDefaultsOnly, Category = "Ending|NewsPaper")
	FTransform TeleportTrans;

	UPROPERTY(EditInstanceOnly)
	TObjectPtr<AActor> CreditStartCamera;

#pragma endregion

};