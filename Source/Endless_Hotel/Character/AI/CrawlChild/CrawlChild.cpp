// Copyright by 2026-1 WAP Game 2 team

#include "Character/AI/CrawlChild/CrawlChild.h"
#include "Anomaly/Event/EightExit/CrawlChild/Anomaly_CrawlChild.h"

#pragma region Setting

void ACrawlChild::SetOwnerAnomalyEvent(AAnomaly_CrawlChild* NewEvent)
{
	OwnerAnomalyEvent = NewEvent;
}

#pragma endregion