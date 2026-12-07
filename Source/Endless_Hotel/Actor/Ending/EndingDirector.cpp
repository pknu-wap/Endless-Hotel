// Copyright by 2026-1 WAP Game 2 team

#include "Actor/Ending/EndingDirector.h"
#include "Actor/NewsPaper/NewsPaper.h"
#include "Player/Character/EHPlayer.h"
#include "Player/Controller/EHPlayerController.h"
#include "Player/Camera/EHPlayerCameraManager.h"
#include "UI/Controller/UI_Controller.h"
#include "UI/HUD/InGame/UI_HUD_InGame.h"
#include "GameSystem/GameInstance/EHGameInstance.h"
#include <Kismet/GameplayStatics.h>
#include <Components/AudioComponent.h>

#pragma region Base

AEndingDirector::AEndingDirector(const FObjectInitializer& ObjectInitializer)
	:Super(ObjectInitializer)
{
	AC_Talk = CreateDefaultSubobject<UAudioComponent>(TEXT("AC_Talk"));
	AC_Talk->SetupAttachment(RootComponent);
	AC_Talk->SetAutoActivate(false);
	AC_Talk->OnAudioFinished.AddDynamic(this, &ThisClass::OnTalkFinished);
}

void AEndingDirector::BeginPlay()
{
	Super::BeginPlay();

	auto* UICon = GetGameInstance()->GetSubsystem<UUI_Controller>();
	if (auto* UI_InGame = Cast<UUI_HUD_InGame>(UICon->GetHUDWidget()))
	{
		UI_InGame->ShowCrosshair(false);
	}

	DirectPlayerAction();

	UWorld* World = GetWorld();
	FTimerManager& TimerManager = World->GetTimerManager();

	FTimerHandle AnimHandle;
	TimerManager.SetTimer(AnimHandle, FTimerDelegate::CreateWeakLambda(this, [this, UICon]()
		{
			auto* Player = Cast<AEHPlayer>(UGameplayStatics::GetPlayerCharacter(GetWorld(), 0));
			Player->PlayAnimMontage(AM_TrueEnding);
		}), 3.f, false);

	FTimerHandle TalkHandle;
	TimerManager.SetTimer(TalkHandle, FTimerDelegate::CreateUObject(this, &ThisClass::OnTalkFinished), TalkDelay, false);

	NewsPaper = World->SpawnActor<ANewsPaper>(NewsPaperClass, NewsPaperTrans);

	FTimerHandle PickUpHandle;
	TimerManager.SetTimer(PickUpHandle, FTimerDelegate::CreateUObject(NewsPaper, &ANewsPaper::AttachToHand), PickUpDelay, false);

	auto* CameraManager = Cast<AEHPlayerCameraManager>(UGameplayStatics::GetPlayerCameraManager(GetWorld(), 0));

	FTimerHandle ZoomHandle;
	TimerManager.SetTimer(ZoomHandle, FTimerDelegate::CreateWeakLambda(this, [this, CameraManager]()
		{
			CameraManager->PossessCamera(NewsPaper, ZoomDuration);
		}), ZoomDelay, false);

	auto* GameInstance = GetGameInstance<UEHGameInstance>();
	GameInstance->ActiveAdditionalDataLayer(EMapDataLayer::Hotel, true);

	FTimerHandle TeleportHandle;
	TimerManager.SetTimer(TeleportHandle, FTimerDelegate::CreateWeakLambda(this, [this]()
		{
			NewsPaper->SetActorTransform(TeleportTrans);
			NewsPaper->DisappearNewsPaper();
		}), ZoomDelay + ZoomDuration, false);

	FTimerHandle CameraHandle;
	TimerManager.SetTimer(CameraHandle, FTimerDelegate::CreateWeakLambda(this, [this, CameraManager]()
		{
			CameraManager->PossessCamera(CreditStartCamera, 3.f);
		}), ZoomDelay + ZoomDuration + 3.f, false);

	FTimerHandle CreditHandle;
	TimerManager.SetTimer(CreditHandle, FTimerDelegate::CreateWeakLambda(this, [this, UICon]()
		{
			UICon->OpenWidget(EWidgetType::PopUp_Credit_True);
		}), ZoomDelay + ZoomDuration + 6.5f, false);

	constexpr float FreezeDelay = 75.0f;
	constexpr float FreezeDuration = 15.f;
	FreezePlayerAnimation(FreezeDelay, FreezeDuration);
}

void AEndingDirector::EndPlay(EEndPlayReason::Type EndPlayReason)
{
	if (IsValid(NewsPaper))
	{
		NewsPaper->Destroy();
	}

	TalkIndex = 0;

	AC_Talk->OnAudioFinished.RemoveAll(this);

	Super::EndPlay(EndPlayReason);
}

#pragma endregion

#pragma region Ending

void AEndingDirector::DirectPlayerAction()
{
	auto* PC = Cast<AEHPlayerController>(UGameplayStatics::GetPlayerController(GetWorld(), 0));
	PC->SetPlayerInputAble(false);
	PC->SetControlRotation(HospitalTrans.Rotator());

	auto* Player = Cast<AEHPlayer>(UGameplayStatics::GetPlayerCharacter(GetWorld(), 0));
	Player->SetActorTransform(HospitalTrans);
	Player->SetControlRotation(false);
	Player->SetCameraRotation(FRotator(0, 90, -90));
}

void AEndingDirector::FreezePlayerAnimation(float Delay, float Duration)
{
	auto* Player = Cast<AEHPlayer>(UGameplayStatics::GetPlayerCharacter(GetWorld(), 0));

	FTimerManager& TimerManager = GetWorld()->GetTimerManager();

	FTimerHandle FreezeHandle;
	TimerManager.SetTimer(FreezeHandle, FTimerDelegate::CreateUObject(Player, &AEHPlayer::FreezeAnimation, true, Delay), 0.3f, false);

	FTimerHandle UnfreezeHandle;
	TimerManager.SetTimer(UnfreezeHandle, FTimerDelegate::CreateUObject(Player, &AEHPlayer::FreezeAnimation, false, 0.f), Delay + Duration, false);
}

void AEndingDirector::OnTalkFinished()
{
	auto* UICon = GetGameInstance()->GetSubsystem<UUI_Controller>();
	UICon->CancelAllSubTitle();

	if (!TalkInfo.IsValidIndex(TalkIndex))
	{
		return;
	}

	USoundWave* TargetSound = TalkInfo[TalkIndex].SW_Dialogue;
	AC_Talk->SetSound(TargetSound);
	AC_Talk->Play();
	
	FText TargetText = TalkInfo[TalkIndex].SubTitle;
	const float Duration = TargetSound->GetDuration();
	UICon->ShowSubTitle(TargetText, 0.1f, Duration);

	++TalkIndex;
}

#pragma endregion