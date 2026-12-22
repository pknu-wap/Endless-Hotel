// Copyright by 2026-1 WAP Game 2 team

#include "Anomaly/Event/EightExit/CrawlChild/Anomaly_CrawlChild.h"
#include "Character/AI/CrawlChild/CrawlChildController.h"
#include "Anomaly/Object/EightExit/CrawlChild/Anomaly_Object_CrawlChild.h"
#include "Anomaly/Object/EightExit/CrawlChild/AAnomaly_Object_WChair.h"
#include "Anomaly/Object/EightExit/Door/Anomaly_Object_Door.h"
#include "Character/AI/CrawlChild/CrawlChild.h"

#pragma region CrawlChild

void AAnomaly_CrawlChild::SetAnomalyState()
{
	Super::SetAnomalyState();

	switch (AnomalyID)
	{
	case EAnomalyID::CrawlChild:
		SetupAnomalyAction<AAnomaly_Object_CrawlChild>(&AAnomaly_Object_CrawlChild::SetupCrawlChildObject);
		SetupAnomalyAction<ThisClass>(&ThisClass::StartCrawlChild);
		SetupAnomalyAction<AAnomaly_Object_Door>(&AAnomaly_Object_Door::OpenDoor);
		SetupAnomalyAction<AAnomaly_Object_WChair>(&AAnomaly_Object_WChair::StartMove);
		ActiveTrigger();
		break;
	}
}

#pragma endregion

#pragma region Anomaly

void AAnomaly_CrawlChild::DisableAnomaly()
{
	if(CrawlChild.IsValid())
	{
		CrawlChild->Destroy();
	}
	DispatchToObject<AAnomaly_Object_CrawlChild>(&AAnomaly_Object_CrawlChild::ReleasePills);
	Super::DisableAnomaly();
}

#pragma endregion

#pragma region AI

void AAnomaly_CrawlChild::StartCrawlChild()
{
	CrawlChild = GetWorld()->SpawnActor<ACrawlChild>(CrawlChildClass, AIStartTransform);
	CrawlChild->SetOwnerAnomalyEvent(this);
	DispatchToObject<AAnomaly_Object_WChair>(&AAnomaly_Object_WChair::OnCrawlChildSpawnedHandler, CrawlChild.Get());
	DispatchToObject<AAnomaly_Object_CrawlChild>(&AAnomaly_Object_CrawlChild::SetCrawlChild, CrawlChild.Get());
	ACrawlChildController* CrawlChildController = Cast<ACrawlChildController>(CrawlChild->GetController());
	CrawlChildController->StartWithWheelChair();
}

#pragma endregion