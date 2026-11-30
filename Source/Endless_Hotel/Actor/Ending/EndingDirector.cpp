// Copyright by 2026-1 WAP Game 2 team

#include "Actor/Ending/EndingDirector.h"
#include "Actor/NewsPaper/NewsPaper.h"
#include "Player/Character/EHPlayer.h"
#include "Player/Controller/EHPlayerController.h"
#include <Kismet/GameplayStatics.h>

#pragma region Base

void AEndingDirector::BeginPlay()
{
	Super::BeginPlay();

	auto* PC = Cast<AEHPlayerController>(UGameplayStatics::GetPlayerController(GetWorld(), 0));
	PC->SetPlayerInputAble(false);
	PC->SetControlRotation(HospitalTrans.Rotator());

	auto* Player = Cast<AEHPlayer>(UGameplayStatics::GetPlayerCharacter(GetWorld(), 0));
	Player->SetActorTransform(HospitalTrans);
	Player->SetControlRotation(false);
	Player->SetCameraRotation(FRotator(0, 90, -90));
	Player->PlayAnimMontage(AM_TrueEnding);

	NewsPaper = GetWorld()->SpawnActor<ANewsPaper>(NewsPaperClass, NewsPaperTrans);
}

void AEndingDirector::EndPlay(EEndPlayReason::Type EndPlayReason)
{
	if (IsValid(NewsPaper))
	{
		NewsPaper->Destroy();
	}

	Super::EndPlay(EndPlayReason);
}

#pragma endregion