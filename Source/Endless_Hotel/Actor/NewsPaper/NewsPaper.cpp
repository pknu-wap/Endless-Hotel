// Copyright by 2026-1 WAP Game 2 team

#include "Actor/NewsPaper/NewsPaper.h"
#include "Player/Character/EHPlayer.h"
#include <Kismet/GameplayStatics.h>
#include <Camera/CameraComponent.h>

#pragma region Base

ANewsPaper::ANewsPaper(const FObjectInitializer& ObjectInitializer)
	:Super(ObjectInitializer)
{
	SM_NewsPaper = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("SM_NewsPaper"));
	SetRootComponent(SM_NewsPaper);

	Camera = CreateDefaultSubobject<UCameraComponent>(TEXT("Camera"));
	Camera->SetupAttachment(RootComponent);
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

#pragma endregion