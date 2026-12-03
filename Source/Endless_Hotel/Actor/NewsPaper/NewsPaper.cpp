// Copyright by 2026-1 WAP Game 2 team

#include "Actor/NewsPaper/NewsPaper.h"
#include "Player/Character/EHPlayer.h"
#include <Kismet/GameplayStatics.h>
#include <Materials/MaterialInstanceDynamic.h>
#include <CineCameraComponent.h>

#pragma region Base

ANewsPaper::ANewsPaper(const FObjectInitializer& ObjectInitializer)
	:Super(ObjectInitializer)
{
	SM_NewsPaper = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("SM_NewsPaper"));
	SetRootComponent(SM_NewsPaper);

	Camera = CreateDefaultSubobject<UCineCameraComponent>(TEXT("Camera"));
	Camera->SetupAttachment(RootComponent);
}

#pragma endregion

#pragma region NewsPaper

void ANewsPaper::AttachToHand()
{
	auto* Player = UGameplayStatics::GetPlayerCharacter(GetWorld(), 0);
	auto* Mesh = Player->GetMesh();
	SM_NewsPaper->AttachToComponent(Mesh, FAttachmentTransformRules::SnapToTargetNotIncludingScale, FName("NewsPaperSocket"));
	SM_NewsPaper->SetRelativeScale3D(FVector(1.f));

	UGameplayStatics::PlaySoundAtLocation(GetWorld(), SW_NewsPaper, SM_NewsPaper->GetComponentLocation());
}

void ANewsPaper::DisappearNewsPaper()
{
	MID_NewsPaper = SM_NewsPaper->CreateAndSetMaterialInstanceDynamic(0);
	MID_NewsPaper->SetScalarParameterValue(FName("Opacity"), OpacityValue);

	GetWorld()->GetTimerManager().SetTimer(OpacityHandle, FTimerDelegate::CreateWeakLambda(this, [this]()
		{
			if (OpacityValue < 0.f)
			{
				MID_NewsPaper->SetScalarParameterValue(FName("Opacity"), 0);
				GetWorld()->GetTimerManager().ClearTimer(OpacityHandle);
				return;
			}

			OpacityValue -= 0.01f;
			MID_NewsPaper->SetScalarParameterValue(FName("Opacity"), OpacityValue);
		}), 0.01f, true);
}

#pragma endregion