// Copyright by 2026-1 WAP Game 2 team

#include "Actor/NewsPaper/NewsPaper.h"
#include "Player/Character/EHPlayer.h"
#include <Kismet/GameplayStatics.h>
#include <Materials/MaterialInstanceDynamic.h>

#pragma region Base

ANewsPaper::ANewsPaper(const FObjectInitializer& ObjectInitializer)
	:Super(ObjectInitializer)
{
	SM_NewsPaper = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("SM_NewsPaper"));
	SetRootComponent(SM_NewsPaper);
}

#pragma endregion

#pragma region NewsPaper

void ANewsPaper::AttachToHand()
{
	auto* Player = UGameplayStatics::GetPlayerCharacter(GetWorld(), 0);
	auto* Mesh = Player->GetMesh();
	SM_NewsPaper->AttachToComponent(Mesh, FAttachmentTransformRules::SnapToTargetNotIncludingScale, FName("NewsPaperSocket"));

	UGameplayStatics::PlaySoundAtLocation(GetWorld(), SW_NewsPaper, SM_NewsPaper->GetComponentLocation());
}

void ANewsPaper::DisappearNewsPaper()
{
	MID_NewsPaper = SM_NewsPaper->CreateAndSetMaterialInstanceDynamic(0);

	GetWorld()->GetTimerManager().SetTimer(OpacityHandle, FTimerDelegate::CreateWeakLambda(this, [this]()
		{
			if (OpacityValue < 0.f)
			{
				MID_NewsPaper->SetScalarParameterValue(FName("Opacity"), 0);
				GetWorld()->GetTimerManager().ClearTimer(OpacityHandle);
				return;
			}

			MID_NewsPaper->SetScalarParameterValue(FName("Opacity"), OpacityValue);
			OpacityValue -= 0.75f;
		}), 0.05f, true);
}

#pragma endregion