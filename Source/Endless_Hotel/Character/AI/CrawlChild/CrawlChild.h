// Copyright by 2026-1 WAP Game 2 team

#pragma once

#include "Character/AI/BaseAI.h"
#include <CoreMinimal.h>
#include <CrawlChild.generated.h>

UCLASS()
class ENDLESS_HOTEL_API ACrawlChild : public ABaseAI
{
	GENERATED_BODY()

#pragma region Setting

public:
	void SetOwnerAnomalyEvent(class AAnomaly_CrawlChild* NewEvent);

public:
	TWeakObjectPtr<class AAnomaly_Object_WChair>WheelChairObjectRef;

protected:
	TWeakObjectPtr<class AAnomaly_CrawlChild> OwnerAnomalyEvent;

#pragma endregion

};