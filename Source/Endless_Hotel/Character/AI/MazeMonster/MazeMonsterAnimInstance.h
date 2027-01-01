// Copyright by 2025-2 WAP Game 2 team

#pragma once

#include "CoreMinimal.h"
#include "Character/AI/BaseAIAnimInstance.h"
#include <MazeMonsterAnimInstance.generated.h>

class ACharacter;
class UCharacterMovementComponent;

UCLASS()
class ENDLESS_HOTEL_API UMazeMonsterAnimInstance : public UBaseAIAnimInstance
{
	GENERATED_BODY()

protected:
	virtual void NativeInitializeAnimation() override;
	virtual void NativeUpdateAnimation(float DeltaSeconds) override;
	virtual void NativeThreadSafeUpdateAnimation(float DeltaSeconds) override;

public:
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "State")
	bool bIsMoving = false;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "State")
	bool bIsAttacking = false;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Movement")
	float GroundSpeed = 0.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Movement")
	bool bShouldMove = false;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Movement|Rotation")
	float YawDelta = 0.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Movement|Rotation")
	float LeanAngle = 0.f;

protected:
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Movement|Tuning")
	float MoveThreshold = 3.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Movement|Tuning")
	float LeanIntensity = 0.08f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Movement|Tuning")
	float MaxLeanAngle = 25.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Movement|Tuning")
	float LeanInterpSpeed = 6.f;

private:
	UPROPERTY(Transient)
	TObjectPtr<ACharacter> CachedCharacter = nullptr;

	UPROPERTY(Transient)
	TObjectPtr<UCharacterMovementComponent> CachedMovement = nullptr;

	FVector CachedVelocity = FVector::ZeroVector;
	FRotator CachedActorRotation = FRotator::ZeroRotator;
	FRotator PreviousActorRotation = FRotator::ZeroRotator;
	bool bHasValidSnapshot = false;
	bool bHasPreviousRotation = false;
};