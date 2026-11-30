// Copyright by 2026-1 WAP Game 2 team

#include "Actor/NewsPaper/NewsPaper.h"
#include "Player/Character/EHPlayer.h"
#include "Player/Camera/EHPlayerCameraManager.h"
#include "UI/Controller/UI_Controller.h"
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

void ANewsPaper::BeginPlay()
{
	Super::BeginPlay();

	FTimerHandle PickUpHandle;
	GetWorld()->GetTimerManager().SetTimer(PickUpHandle, FTimerDelegate::CreateWeakLambda(this, [this]()
		{
			auto* Player = UGameplayStatics::GetPlayerCharacter(GetWorld(), 0);
			auto* Mesh = Player->GetMesh();
			SM_NewsPaper->AttachToComponent(Mesh, FAttachmentTransformRules::SnapToTargetNotIncludingScale, FName("NewsPaperSocket"));

			UGameplayStatics::PlaySoundAtLocation(GetWorld(), SW_NewsPaper, SM_NewsPaper->GetComponentLocation());
		}), PickUpDelay, false);

	FTimerHandle ZoomHandle;
	GetWorld()->GetTimerManager().SetTimer(ZoomHandle, FTimerDelegate::CreateWeakLambda(this, [this]()
		{
			auto* CameraManager = Cast<AEHPlayerCameraManager>(UGameplayStatics::GetPlayerCameraManager(GetWorld(), 0));
			CameraManager->PossessCamera(this, ZoomDuration);
		}), ZoomDelay, false);

	FTimerHandle CreditHandle;
	GetWorld()->GetTimerManager().SetTimer(CreditHandle, FTimerDelegate::CreateWeakLambda(this, [this]()
		{
			auto* UICon = GetGameInstance()->GetSubsystem<UUI_Controller>();
			UICon->OpenWidget(EWidgetType::PopUp_Credit_True);
		}), ZoomDelay + ZoomDuration, false);
}

#pragma endregion