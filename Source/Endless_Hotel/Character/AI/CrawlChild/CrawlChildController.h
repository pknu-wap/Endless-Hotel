// Copyright by 2026-1 WAP Game 2 team

#pragma once

#include "Character/AI/BaseAIController.h"
#include <CoreMinimal.h>
#include <CrawlChildController.generated.h>

UCLASS()
class ENDLESS_HOTEL_API ACrawlChildController : public ABaseAIController
{
	GENERATED_BODY()

#pragma region PlayAnimation

public:
	void StartWithWheelChair();
	void FallFromWheelChair();

protected:
	UPROPERTY(EditAnywhere, Category = "AnimationConfig", meta = (ClampMin = "0.01"))
	float CrawlStartDelay = 0.2f;

#pragma endregion

#pragma region CrawlChild

protected:
	UPROPERTY(VisibleAnywhere, Category = "CrawlChild")
	TWeakObjectPtr<class ACrawlChild> CrawlChild;

	UPROPERTY(EditAnywhere, Category = "CrawlChild|Seat")
	FTransform SeatOffsetTransform;

#pragma endregion

};