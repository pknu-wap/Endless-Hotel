// Copyright by 2026-1 WAP Game 2 team

#pragma once

#include "Actor/EHActor.h"
#include <CoreMinimal.h>
#include <EndingDirector.generated.h>

UCLASS()
class ENDLESS_HOTEL_API AEndingDirector : public AEHActor
{
	GENERATED_BODY()
	
#pragma region Base

protected:
	virtual void BeginPlay() override;

#pragma endregion

#pragma region Ending_True

private:
	UPROPERTY(EditDefaultsOnly, Category = "Ending|True")
	FTransform HospitalTrans;

	UPROPERTY(EditDefaultsOnly, Category = "Ending|True")
	TObjectPtr<UAnimMontage> AM_TrueEnding;

#pragma endregion

};