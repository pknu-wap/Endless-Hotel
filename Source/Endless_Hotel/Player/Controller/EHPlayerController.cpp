// Copyright by 2025-2 WAP Game 2 team

#include "Player/Controller/EHPlayerController.h"
#include "Player/Character/EHPlayer.h"
#include "Player/Camera/EHPlayerCameraManager.h"
#include "UI/Controller/UI_Controller.h"
#include "Component/Interact/InteractComponent.h"
#include "Type/UI/Type_Setting.h"
#include "Type/Save/Type_Save.h"
#include "GameSystem/GameInstance/EHGameInstance.h"
#include "GameSystem/SaveGame/SaveManager.h"
#include "GameSystem/SubSystem/EHGameSystem.h"
#include "GameSystem/SubSystem/FloorProgressSubsystem.h"
#include "Anomaly/Object/Neapolitan/Painting/Anomaly_Object_Painting.h"
#include <EnhancedInputComponent.h>
#include <EnhancedInputSubsystems.h>
#include <InputMappingContext.h>
#include <Camera/CameraComponent.h>
#include <GameFramework/SpringArmComponent.h>
#include <Components/CapsuleComponent.h>
#include <Components/PointLightComponent.h>
#include <Components/AudioComponent.h>
#include <GameFramework/GameModeBase.h>

#pragma region Base

AEHPlayerController::AEHPlayerController(const FObjectInitializer& ObjectInitializer)
	: Super(ObjectInitializer)
{
	PrimaryActorTick.bCanEverTick = true;
	PrimaryActorTick.bTickEvenWhenPaused = true;

	bShouldPerformFullTickWhenPaused = true;
}

void AEHPlayerController::BeginPlay()
{
	Super::BeginPlay();

	EHPlayer = Cast<AEHPlayer>(GetPawn());
	EHPlayer->OnDie.AddUObject(this, &ThisClass::DiePlayer);
	EHPlayer->OnRevive.AddUObject(this, &ThisClass::RevivePlayer);

	PlayerCamera = EHPlayer->GetCamera();

	if (auto* Subsystem = ULocalPlayer::GetSubsystem<UEnhancedInputLocalPlayerSubsystem>(GetLocalPlayer()))
	{
		Subsystem->AddMappingContext(IMC_Default, 0);
	}

	IMC_Backup = IMC_Default;

	auto* GameInstance = GetGameInstance<UEHGameInstance>();
	GameInstance->OnDataLayerChanged.AddUObject(this, &ThisClass::OpenHUDWidget);

	OpenHUDWidget(EMapDataLayer::Lobby);
}

void AEHPlayerController::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);

	CheckForInteractables();
}

#pragma endregion 

#pragma region Input

void AEHPlayerController::SetPlayerInputAble(bool bAble)
{
	bCanMove = bAble;
	bCanRun = bAble;
	bCanFaceCover = bAble;
	bCanCrouch = bAble;
	bIsCameraFixed = !bAble;
	bCanInteract = bAble;
	
	if (!bAble)
	{
		EHPlayer->AddMovementInput(EHPlayer->GetActorForwardVector(), 0);
		EHPlayer->AddMovementInput(EHPlayer->GetActorRightVector(), 0);
	}
}

void AEHPlayerController::SetupInputComponent()
{
	Super::SetupInputComponent();

	UEnhancedInputComponent* EIC = Cast<UEnhancedInputComponent>(InputComponent);

	EIC->BindAction(IA_Move, ETriggerEvent::Triggered, this, &ThisClass::Move);

	EIC->BindAction(IA_Look, ETriggerEvent::Triggered, this, &ThisClass::Look);

	EIC->BindAction(IA_Run, ETriggerEvent::Started, this, &ThisClass::OnRunStarted);
	EIC->BindAction(IA_Run, ETriggerEvent::Completed, this, &ThisClass::OnRunCompleted);

	EIC->BindAction(IA_Interact, ETriggerEvent::Started, this, &ThisClass::OnInteract);
	EIC->BindAction(IA_ChangeInteract, ETriggerEvent::Started, this, &ThisClass::ChangeInteract);

	EIC->BindAction(IA_Crouch, ETriggerEvent::Started, this, &ThisClass::OnCrouchStarted);
	EIC->BindAction(IA_Crouch, ETriggerEvent::Completed, this, &ThisClass::OnCrouchCompleted);

	EIC->BindAction(IA_FaceCover, ETriggerEvent::Started, this, &ThisClass::OnFaceCoverStarted);
	EIC->BindAction(IA_FaceCover, ETriggerEvent::Completed, this, &ThisClass::OnFaceCoverCompleted);

	EIC->BindAction(IA_Light, ETriggerEvent::Started, this, &ThisClass::TurnPlayerHandLight);

	EIC->BindAction(IA_ESC, ETriggerEvent::Started, this, &ThisClass::EscapeStarted);
}

#pragma endregion

#pragma region Widget

void AEHPlayerController::OpenHUDWidget(const EMapDataLayer& DataLayer)
{
	auto* FloorSub = GetGameInstance()->GetSubsystem<UFloorProgressSubsystem>();
	if (FloorSub->GetFloor() <= CLEARFLOOR)
	{
		return;
	}

	auto* UICon = GetGameInstance()->GetSubsystem<UUI_Controller>();
	switch (DataLayer)
	{
	case EMapDataLayer::Hotel:
		UICon->OpenWidget(EWidgetType::HUD_InGame);
		break;

	case EMapDataLayer::Lobby:
		UICon->OpenWidget(EWidgetType::HUD_Title);
		break;
	}
}

void AEHPlayerController::EscapeStarted(const FInputActionValue& InputValue)
{
	auto* PCM = Cast<AEHPlayerCameraManager>(PlayerCameraManager);
	if (PCM->IsPossessingCamera())
	{
		return;
	}

	auto* UICon = GetGameInstance()->GetSubsystem<UUI_Controller>();
	UICon->OpenWidget(EWidgetType::PopUp_Escape);
}

#pragma endregion 

#pragma region Move

void AEHPlayerController::Move(const FInputActionValue& Value)
{
	if (!bCanMove)
	{
		return;
	}

	const FVector2D MovementVector = Value.Get<FVector2D>();

	if (MovementVector.SizeSquared() > 0.0f)
	{
		const FRotator YawRotation(0.0f, GetControlRotation().Yaw, 0.0f);
		const FRotationMatrix RotationMatrix(YawRotation);

		const FVector ForwardDirection = RotationMatrix.GetUnitAxis(EAxis::X);
		const FVector RightDirection = RotationMatrix.GetUnitAxis(EAxis::Y);

		EHPlayer->AddMovementInput(ForwardDirection, MovementVector.Y);
		EHPlayer->AddMovementInput(RightDirection, MovementVector.X);
	}
}

#pragma endregion

#pragma region Look

void AEHPlayerController::Look(const FInputActionValue& Value)
{
	const FVector2D LookVector = Value.Get<FVector2D>();
	if (!bIsCameraFixed && LookVector.SizeSquared() > 0.0f)
	{
		AddYawInput(LookVector.X * LookSensitivity);

		if (bIsFaceCovering)
		{
			return;
		}

		AddPitchInput(LookVector.Y * LookSensitivity);
	}
}

#pragma endregion

#pragma region State_Run

void AEHPlayerController::OnRunStarted()
{
	if (!bCanRun || bIsFaceCovering)
	{
		return;
	}

	FVector Velocity = EHPlayer->GetVelocity();
	FRotator ActorRotation = EHPlayer->GetActorRotation();
	FVector LocalVelocity = ActorRotation.UnrotateVector(Velocity);

	if (LocalVelocity.X <= 0) {
		return;
	}

	bIsRunning = true;

	EHPlayer->SetWalkSpeed(RUN_SPEED);
}

void AEHPlayerController::OnRunCompleted()
{
	if (!bCanRun || bIsFaceCovering)
	{
		return;
	}

	bIsRunning = false;

	EHPlayer->SetWalkSpeed(WALK_SPEED);
}

#pragma endregion

#pragma region State_Crouch

void AEHPlayerController::OnCrouchStarted()
{
	if (!bCanCrouch || bIsCrouching)
	{
		return;
	}

	bIsCrouching = true;

	if (bIsLighterOn)
	{
		TurnPlayerHandLight();
	}

	EHPlayer->Crouch();
	EHPlayer->OnCrouched.Broadcast(bIsCrouching);
}

void AEHPlayerController::OnCrouchCompleted()
{
	if (!bCanCrouch || !bIsCrouching)
	{
		return;
	}

	bIsCrouching = false;

	EHPlayer->UnCrouch();
	EHPlayer->OnCrouched.Broadcast(bIsCrouching);
}

#pragma endregion

#pragma region State_FaceCover

void AEHPlayerController::OnFaceCoverStarted()
{
	if (!bCanFaceCover || bIsFaceCoverTransitioning || bIsLighterOn)
	{
		return;
	}

	bIsFaceCoverTransitioning = true;
	bIsFaceCovering = true;

	if (bIsFaceCovering)
	{
		FRotator CurrentRotation = GetControlRotation();
		CurrentRotation.Pitch = -25.f;
		SetControlRotation(CurrentRotation);

		bIsFaceCoverTransitioning = false;
	}

	EHPlayer->OnFaceCover.Broadcast(true);
}

void AEHPlayerController::OnFaceCoverCompleted()
{
	if (!bIsFaceCovering || bIsFaceCoverTransitioning)
	{
		return;
	}

	bIsFaceCoverTransitioning = true;
	bIsFaceCovering = false;

	if (!bIsFaceCovering)
	{
		bIsFaceCoverTransitioning = false;
	}

	EHPlayer->OnFaceCover.Broadcast(false);
}

#pragma endregion

#pragma region State_EVButton

void AEHPlayerController::OnEVButtonPressStarted()
{
	bIsButtonPressing = true;
	bIsCameraFixed = true;
	bCanMove = false;

	if (bKeepLighter)
	{
		EHPlayer->ToggleLighter();

		bIsLighterOn = !bIsLighterOn;
	}
}

void AEHPlayerController::OnEVButtonPressCompleted()
{
	bIsButtonPressing = false;
	bIsCameraFixed = false;
	bCanMove = true;
	bIsCameraFixed = false;

	if (bKeepLighter)
	{
		EHPlayer->ToggleLighter();

		bIsLighterOn = !bIsLighterOn;
	}
}

#pragma endregion

#pragma region State_HandLight

void AEHPlayerController::TurnPlayerHandLight()
{
	bHasFlash = USaveManager::LoadData_Progression().bHasFlash;
	if (!bCanMove || !bHasFlash || bIsFaceCovering)
	{
		return;
	}

	EHPlayer->ToggleLighter();

	bIsLighterOn = !bIsLighterOn;
	bKeepLighter = !bKeepLighter;
}

#pragma endregion

#pragma region Die & Revive

void AEHPlayerController::DiePlayer(const EDeathReason& DeathReason)
{
	SetPlayerInputAble(false);
}

void AEHPlayerController::RevivePlayer()
{
	bCanMove = true;

	bIsButtonPressing = false;
	bIsPlayerDoorOpening = false;
	bIsPlayerPushingDoor = false;

	bIsCrouching = false;

	bIsFaceCovering = false;
	bIsFaceCoverTransitioning = false;
}

#pragma endregion

#pragma region State_FirstDoorOpen

void AEHPlayerController::OnFirstDoorOpenStarted()
{
	bIsPlayerDoorOpening = true;

	FRotator CurrentRotation = GetControlRotation();
	CurrentRotation.Pitch = -25.f;
	SetControlRotation(CurrentRotation);

	SetPlayerInputAble(false);

	if (bKeepLighter)
	{
		EHPlayer->ToggleLighter();

		bIsLighterOn = !bIsLighterOn;
	}
}

void AEHPlayerController::OnFirstDoorOpenCompleted()
{
	bIsPlayerDoorOpening = false;

	SetPlayerInputAble(true);

	if (bKeepLighter)
	{
		EHPlayer->ToggleLighter();

		bIsLighterOn = !bIsLighterOn;
	}
}

void AEHPlayerController::OnPushDoorStarted()
{
	bIsPlayerPushingDoor = true;

	SetPlayerInputAble(false);
}

void AEHPlayerController::OnPushDoorCompleted()
{
	bIsPlayerPushingDoor = false;

	SetPlayerInputAble(true);
}

#pragma endregion

#pragma region Interact

void AEHPlayerController::CheckForInteractables()
{
	if (!bCanInteract)
	{
		return;
	}

	auto* HitActor = GetLookedAtActor(TraceDistance);
	UInteractComponent* HitComp = nullptr;
	if (HitActor)
	{
		HitComp = HitActor->FindComponentByClass<UInteractComponent>();
	}

	if (CachedInteractComp.Get())
	{
		CachedInteractComp->ShowInteracting(false);
		CachedInteractComp = nullptr;
	}

	if (HitComp)
	{
		HitComp->ShowInteracting(true);
		CachedInteractComp = HitComp;
	}

	EHPlayer->CanInteract.Broadcast(CachedInteractComp.IsValid() && CachedInteractComp->CanInteract());
}

void AEHPlayerController::OnInteract(const FInputActionValue& Value)
{
	if (!CachedInteractComp.Get() || !CachedInteractComp->CanInteract())
	{
		return;
	}

	if (bIsFaceCovering || !bCanInteract)
	{
		return;
	}

	CachedInteractComp->Interact(EHPlayer.Get());
}

void AEHPlayerController::ChangeInteract(const FInputActionValue& Value)
{
	if (!CachedInteractComp.Get() || !CachedInteractComp->CanInteract())
	{
		return;
	}

	float WheelValue = Value.Get<float>();
	bool bIsUp = WheelValue >= 0 ? true : false;

	CachedInteractComp->TryChangeIndex(bIsUp);
}

#pragma endregion

#pragma region Watching

bool AEHPlayerController::IsLookingAtActor(AActor* TargetActor, float Distance, bool bUseCrosshairCheck)
{
	if (!TargetActor)
	{
		return false;
	}
	return bUseCrosshairCheck ? GetLookedAtActor(Distance) == TargetActor : IsActorOnScreen(TargetActor);
}

bool AEHPlayerController::IsLookingAtActor(AActor* TargetActor)
{
	return IsLookingAtActor(TargetActor, TraceDistance, true);
}

bool AEHPlayerController::IsActorOnScreen(AActor* TargetActor) const
{
	if (!TargetActor)
	{
		return false;
	}

	FVector2D ScreenPos;
	if (!ProjectWorldLocationToScreen(TargetActor->GetActorLocation(), ScreenPos, true))
	{
		return false;
	}
	int32 SizeX, SizeY;
	GetViewportSize(SizeX, SizeY);
	return ScreenPos.X >= 0 && ScreenPos.X <= SizeX && ScreenPos.Y >= 0 && ScreenPos.Y <= SizeY;
}

AActor* AEHPlayerController::GetLookedAtActor(float Distance) const
{
	UCameraComponent* Camera = EHPlayer->GetCamera();
	if (!IsValid(Camera))
	{
		return nullptr;
	}

	FVector Start = Camera->GetComponentLocation();
	FVector End = Start + Camera->GetForwardVector() * Distance;

	FHitResult HitResult;
	FCollisionQueryParams Params;
	Params.AddIgnoredActor(EHPlayer.Get());

	GetWorld()->LineTraceSingleByChannel(OUT HitResult, Start, End, ECC_Visibility, Params);

	return HitResult.GetActor();
}

#pragma endregion

#pragma region Key

void AEHPlayerController::SetKeyMapping(FKeySettingInfo NewInfo, FKey OldKey)
{
	IMC_Default->Modify();

	UInputAction* IA_Target = nullptr;
	TArray<UInputModifier*> SaveModifiers;

	auto* Subsystem = ULocalPlayer::GetSubsystem<UEnhancedInputLocalPlayerSubsystem>(GetLocalPlayer());

	switch (NewInfo.Type)
	{
	case EKeySettingType::Up:
	case EKeySettingType::Down:
	case EKeySettingType::Left:
	case EKeySettingType::Right:
		IA_Target = IA_Move;
		break;

	case EKeySettingType::Run:
		IA_Target = IA_Run;
		break;

	case EKeySettingType::Sit:
		IA_Target = IA_Crouch;
		break;

	case EKeySettingType::Interact:
		IA_Target = IA_Interact;
		break;

	case EKeySettingType::Hide:
		IA_Target = IA_FaceCover;
		break;

	case EKeySettingType::Lighter:
		IA_Target = IA_Light;
		break;

	case EKeySettingType::Reset:
		IMC_Default->UnmapAll();

		for (const auto& Mapping : IMC_Backup->GetMappings())
		{
			auto& NewMap = IMC_Default->MapKey(Mapping.Action, Mapping.Key);
			NewMap.Modifiers = Mapping.Modifiers;
		}

		Subsystem->RequestRebuildControlMappings();
		return;
	}

	for (const auto& Mapping : IMC_Default->GetMappings())
	{
		if (Mapping.Action == IA_Target && Mapping.Key == OldKey)
		{
			SaveModifiers = Mapping.Modifiers;
			break;
		}
	}

	IMC_Default->UnmapKey(IA_Target, OldKey);
	auto& Mapping = IMC_Default->MapKey(IA_Target, NewInfo.Value);
	Mapping.Modifiers = SaveModifiers;

	Subsystem->RequestRebuildControlMappings();
}

#pragma endregion