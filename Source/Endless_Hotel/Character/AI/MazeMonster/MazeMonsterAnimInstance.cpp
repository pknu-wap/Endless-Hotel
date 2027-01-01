// Copyright by 2025-2 WAP Game 2 team

#include "Character/AI/MazeMonster/MazeMonsterAnimInstance.h"
#include <GameFramework/Character.h>
#include <GameFramework/CharacterMovementComponent.h>

void UMazeMonsterAnimInstance::NativeInitializeAnimation()
{
	Super::NativeInitializeAnimation();

	CachedCharacter = Cast<ACharacter>(TryGetPawnOwner());
	if (CachedCharacter)
	{
		CachedMovement = CachedCharacter->GetCharacterMovement();
		PreviousActorRotation = CachedCharacter->GetActorRotation();
		bHasPreviousRotation = true;
	}
}

void UMazeMonsterAnimInstance::NativeUpdateAnimation(float DeltaSeconds)
{
	Super::NativeUpdateAnimation(DeltaSeconds);

	if (!IsValid(CachedCharacter) || !IsValid(CachedMovement))
	{
		CachedCharacter = Cast<ACharacter>(TryGetPawnOwner());
		CachedMovement = IsValid(CachedCharacter) ? CachedCharacter->GetCharacterMovement() : nullptr;
	}

	if (!IsValid(CachedCharacter) || !IsValid(CachedMovement))
	{
		bHasValidSnapshot = false;
		return;
	}

	CachedVelocity = CachedMovement->Velocity;
	CachedActorRotation = CachedCharacter->GetActorRotation();
	bHasValidSnapshot = true;
}

void UMazeMonsterAnimInstance::NativeThreadSafeUpdateAnimation(float DeltaSeconds)
{
	Super::NativeThreadSafeUpdateAnimation(DeltaSeconds);

	if (!bHasValidSnapshot)
	{
		GroundSpeed = 0.f;
		bShouldMove = false;
		YawDelta = 0.f;
		LeanAngle = 0.f;
		return;
	}

	GroundSpeed = static_cast<float>(CachedVelocity.Size2D());
	bShouldMove = GroundSpeed > MoveThreshold;

	if (bHasPreviousRotation && DeltaSeconds > KINDA_SMALL_NUMBER)
	{
		const float DeltaYaw = static_cast<float>(FMath::FindDeltaAngleDegrees(PreviousActorRotation.Yaw, CachedActorRotation.Yaw));
		YawDelta = DeltaYaw / DeltaSeconds;
		const float TargetLean = bShouldMove ? FMath::Clamp(YawDelta * LeanIntensity, -MaxLeanAngle, MaxLeanAngle) : 0.f;
		LeanAngle = FMath::FInterpTo(LeanAngle, TargetLean, DeltaSeconds, LeanInterpSpeed);
	}
	else
	{
		YawDelta = 0.f;
		LeanAngle = 0.f;
		bHasPreviousRotation = true;
	}

	PreviousActorRotation = CachedActorRotation;
}