// Copyright by 2026-1 WAP Game 2 team

#include "Character/AI/CrawlChild/CrawlChildController.h"
#include "CrawlChild.h"
#include "CrawlChildAnimInstance.h"
#include "Anomaly/Object/EightExit/CrawlChild/AAnomaly_Object_WChair.h"
#include <GameFrameWork/CharacterMovementComponent.h>

#pragma region PlayAnimation

void ACrawlChildController::StartWithWheelChair()
{
	CrawlChild = Cast<ACrawlChild>(GetPawn());
	CrawlChild->GetCharacterMovement()->DisableMovement();
	CrawlChild->SetActorEnableCollision(false);
	const FAttachmentTransformRules AttachRules(EAttachmentRule::SnapToTarget, EAttachmentRule::SnapToTarget, EAttachmentRule::KeepWorld, true);
	CrawlChild->AttachToComponent(CrawlChild->WheelChairObjectRef->GetRootComponent(), AttachRules, NAME_None);
	CrawlChild->SetActorRelativeLocation(SeatOffsetTransform.GetLocation());
	CrawlChild->SetActorRelativeRotation(SeatOffsetTransform.GetRotation());

	auto* AnimInst = Cast<UCrawlChildAnimInstance>(CrawlChild->GetMesh()->GetAnimInstance());
	AnimInst->bIsRiding = true;
}

void ACrawlChildController::FallFromWheelChair()
{
	if (!CrawlChild.IsValid())
	{
		return;
	}

	const FDetachmentTransformRules DetachRules(EDetachmentRule::KeepWorld, true);
	CrawlChild->DetachFromActor(DetachRules);
	CrawlChild->SetActorEnableCollision(true);

	auto* AnimInst = Cast<UCrawlChildAnimInstance>(CrawlChild->GetMesh()->GetAnimInstance());
	AnimInst->bIsRiding = false;

	FTimerHandle DelayHandle;
	GetWorld()->GetTimerManager().SetTimer(DelayHandle, FTimerDelegate::CreateWeakLambda(this, [this]()
	{
	   if (!CrawlChild.IsValid())
	   {
		  return;
	   }
	   if (auto* Anim = Cast<UCrawlChildAnimInstance>(CrawlChild->GetMesh()->GetAnimInstance()))
	   {
		  Anim->bIsCrawling = true;
	   }
	}), FMath::Max(CrawlStartDelay, 0.01f), false);
}

#pragma endregion