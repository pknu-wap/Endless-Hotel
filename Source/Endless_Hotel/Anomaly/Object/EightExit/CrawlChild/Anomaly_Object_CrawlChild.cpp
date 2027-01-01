// Copyright by 2026-1 WAP Game 2 team

#include "Anomaly/Object/EightExit/CrawlChild/Anomaly_Object_CrawlChild.h"
#include "Anomaly/Event/Anomaly_Event.h"
#include "Character/AI/CrawlChild/CrawlChild.h"
#include "Character/AI/CrawlChild/CrawlChildController.h"
#include <Components/AudioComponent.h>
#include <Components/StaticMeshComponent.h>
#include <GameFramework/PlayerController.h>
#include <Kismet/GameplayStatics.h>
#include <NiagaraComponent.h>
#include <NiagaraDataInterfaceArrayFunctionLibrary.h>
#include <TimerManager.h>

#pragma region Base

AAnomaly_Object_CrawlChild::AAnomaly_Object_CrawlChild(const FObjectInitializer& ObjectInitializer) : Super(ObjectInitializer)
{
    ObjectAC = CreateDefaultSubobject<UAudioComponent>(TEXT("ObjectAC"));
    ObjectAC->SetupAttachment(RootComponent);
    ObjectAC->SetAutoActivate(false);

    PillWaveAC = CreateDefaultSubobject<UAudioComponent>(TEXT("PillWaveAC"));
    PillWaveAC->SetupAttachment(RootComponent);
    PillWaveAC->SetAutoActivate(false);

    PillNiagara = CreateDefaultSubobject<UNiagaraComponent>(TEXT("PillNiagara"));
    PillNiagara->SetupAttachment(RootComponent);
    PillNiagara->SetAutoActivate(false);
}

void AAnomaly_Object_CrawlChild::BeginPlay()
{
    Super::BeginPlay();

    Object->SetVisibility(false, false);
    Object->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    PillNiagara->SetVisibility(false);
}

#pragma endregion

#pragma region ReadyAnomaly

void AAnomaly_Object_CrawlChild::SetupCrawlChildObject()
{
    GetWorldTimerManager().ClearTimer(PillStartTimer);
    GetWorldTimerManager().ClearTimer(PillSpawnTimer);
    GetWorldTimerManager().ClearTimer(PillHideTimer);
    GetWorldTimerManager().ClearTimer(ChildMoveTimer);
    EndCameraShake();

    PillNiagara->DeactivateImmediate();
    PillNiagara->SetVisibility(false);

    Object->SetWorldTransform(StartTransform);
    Object->SetVisibility(false, false);
    Object->SetCollisionEnabled(ECollisionEnabled::NoCollision);

    ObjectAC->Stop();
    PillWaveAC->Stop();

    GetWorldTimerManager().SetTimer(PillStartTimer, this, &ThisClass::StartPillCollapse, FMath::Max(PillStartDelay, 0.1f), false);
}

#pragma endregion

#pragma region Collapse

void AAnomaly_Object_CrawlChild::ReleasePills()
{
    GetWorldTimerManager().ClearTimer(PillStartTimer);
    GetWorldTimerManager().ClearTimer(PillSpawnTimer);
    GetWorldTimerManager().ClearTimer(ChildMoveTimer);
    EndCameraShake();
    CrawlChildRef.Reset();

    PillNiagara->SetVariableFloat(TEXT("User.SpawnRate"), 0.f);
    PillNiagara->SetVariableInt(TEXT("User.State"), 2);
    PillNiagara->SetVariableFloat(TEXT("User.ReleaseDuration"), PillReleaseDuration);

    GetWorldTimerManager().SetTimer(PillHideTimer, this, &ThisClass::HidePills, FMath::Max(PillReleaseDuration, 0.1f), false);
}

void AAnomaly_Object_CrawlChild::StartPillCollapse()
{
    if (PillNiagara->GetAsset())
    {
        GetWorldTimerManager().ClearTimer(PillHideTimer);
        PillNiagara->SetWorldLocation(GetActorTransform().TransformPosition(SpawnCenter));
        ApplyPathToNiagara();

        const float SpawnDuration = FMath::Max(PillSpawnDuration, 0.1f);
        PillNiagara->SetVariableInt(TEXT("User.PillCount"), PillCount);
        PillNiagara->SetVariableFloat(TEXT("User.SpawnRate"), PillCount / SpawnDuration);
        PillNiagara->SetVariableFloat(TEXT("User.PillSpawnDuration"), SpawnDuration);
        PillNiagara->SetVariableFloat(TEXT("User.PillMeshSize"), PillMeshSize);
        PillNiagara->SetVariableFloat(TEXT("User.PillDiameter"), PillDiameter);
        PillNiagara->SetVariableFloat(TEXT("User.LaunchSpeed"), PillSpeed);
        PillNiagara->SetVariableFloat(TEXT("User.FillHeight"), FillHeight);
        PillNiagara->SetVariableFloat(TEXT("User.HallHalfWidth"), HallHalfWidth);
        PillNiagara->SetVariableInt(TEXT("User.State"), 0);
        PillNiagara->SetVisibility(true);
        PillNiagara->Activate(true);

        GetWorldTimerManager().SetTimer(PillSpawnTimer, this, &ThisClass::StopPillSpawn, SpawnDuration, false);
    }

    ObjectAC->Play();
    PillWaveAC->Play();

    StartCameraShake();
    GetWorldTimerManager().SetTimer(ChildMoveTimer, this, &ThisClass::MoveChildToTransform, FMath::Max(ChildMoveDelay, 0.1f), false);

    if (OwnerAnomalyEvent.IsValid())
    {
        OwnerAnomalyEvent->NotifyAnomalyActionStarted();
    }
}

void AAnomaly_Object_CrawlChild::StopPillSpawn() const
{
    PillNiagara->SetVariableFloat(TEXT("User.SpawnRate"), 0.f);
}

void AAnomaly_Object_CrawlChild::HidePills() const
{
    PillNiagara->DeactivateImmediate();
    PillNiagara->SetVisibility(false);
}

void AAnomaly_Object_CrawlChild::ApplyPathToNiagara()
{
    if (FlowPath.Num() < 2)
    {
        return;
    }

    const FTransform ActorTransform = GetActorTransform();
    const FVector SpawnWorld = ActorTransform.TransformPosition(SpawnCenter);

    TArray<FVector> WorldPath;
    WorldPath.Reserve(FlowPath.Num());

    float PathLength = 0.f;
    float SpawnS = 0.f;
    float CornerDist = 0.f;
    float BestDistSq = TNumericLimits<float>::Max();

    for (int32 i = 0; i < FlowPath.Num(); ++i)
    {
        WorldPath.Add(ActorTransform.TransformPosition(FlowPath[i]));
        if (i == 0)
        {
            continue;
        }
        const FVector Start = WorldPath[i - 1];
        const FVector Segment = WorldPath[i] - Start;
        const float SegmentLength = Segment.Size();
        const float Alpha = SegmentLength > KINDA_SMALL_NUMBER ? FMath::Clamp(FVector::DotProduct(SpawnWorld - Start, Segment) / (SegmentLength * SegmentLength), 0.f, 1.f) : 0.f;
        const float DistSq = FVector::DistSquared(SpawnWorld, Start + Segment * Alpha);
        if (DistSq < BestDistSq)
        {
            BestDistSq = DistSq;
            SpawnS = PathLength + SegmentLength * Alpha;
        }
        PathLength += SegmentLength;
        if (i == 1)
        {
            CornerDist = PathLength;
        }
    }

    const float CellSize = FMath::Max(GridCellSize, 1.f);
    UNiagaraDataInterfaceArrayFunctionLibrary::SetNiagaraArrayPosition(PillNiagara, TEXT("User.PathPoints"), WorldPath);

    PillNiagara->SetVariableFloat(TEXT("User.PathLength"), PathLength);
    PillNiagara->SetVariableFloat(TEXT("User.CornerDist"), CornerDist);
    PillNiagara->SetVariableFloat(TEXT("User.SpawnS"), SpawnS);
    PillNiagara->SetVariableFloat(TEXT("User.SpawnHeight"), FMath::Max(SpawnWorld.Z - WorldPath[0].Z, 0.f));
    PillNiagara->SetVariableInt(TEXT("User.GridCountS"), FMath::Max(1, FMath::CeilToInt(PathLength / CellSize)));
    PillNiagara->SetVariableInt(TEXT("User.GridCountL"), FMath::Max(1, FMath::RoundToInt(2.f * HallHalfWidth / CellSize)));
}

#pragma endregion

#pragma region Shake

void AAnomaly_Object_CrawlChild::StartCameraShake()
{
    EndCameraShake();

    bIsShaking = true;
    ShakeStartTime = GetWorld()->GetTimeSeconds();
    LastShakeOffset = FVector2D::ZeroVector;

    GetWorldTimerManager().SetTimer(PillShakeTimer, this, &ThisClass::TickCameraShake, 0.016f, true);
    GetWorldTimerManager().SetTimer(PillShakeEndTimer, this, &ThisClass::EndCameraShake, FMath::Max(PillShakeDuration, 0.1f), false);
}

void AAnomaly_Object_CrawlChild::TickCameraShake()
{
    APlayerController* PlayerController = UGameplayStatics::GetPlayerController(this, 0);
    if (!PlayerController)
    {
        return;
    }

    const float Elapsed = GetWorld()->GetTimeSeconds() - ShakeStartTime;
    const FVector2D Offset = GetShakeOffset(Elapsed);
    const FVector2D Delta = Offset - LastShakeOffset;

    PlayerController->AddPitchInput(Delta.X);
    PlayerController->AddYawInput(Delta.Y);
    LastShakeOffset = Offset;
}

void AAnomaly_Object_CrawlChild::EndCameraShake()
{
    GetWorldTimerManager().ClearTimer(PillShakeTimer);
    GetWorldTimerManager().ClearTimer(PillShakeEndTimer);

    if (!bIsShaking)
    {
        return;
    }
    bIsShaking = false;

    if (APlayerController* PlayerController = UGameplayStatics::GetPlayerController(this, 0))
    {
        PlayerController->AddPitchInput(-LastShakeOffset.X);
        PlayerController->AddYawInput(-LastShakeOffset.Y);
    }
    LastShakeOffset = FVector2D::ZeroVector;
}

FVector2D AAnomaly_Object_CrawlChild::GetShakeOffset(float Elapsed) const
{
    const float Duration = FMath::Max(PillShakeDuration, 0.1f);
    const float Envelope = FMath::Clamp(Elapsed / 0.03f, 0.f, 1.f) * FMath::Exp(-3.f * Elapsed / Duration) * FMath::Clamp((Duration - Elapsed) / 0.3f, 0.f, 1.f);
    const float Angle = 2.f * PI * PillShakeFrequency * Elapsed;

    return FVector2D(FMath::Sin(Angle), FMath::Sin(Angle * 1.37f + 1.3f)) * PillShakeAmount * Envelope;
}

#pragma endregion

#pragma region Child

void AAnomaly_Object_CrawlChild::SetCrawlChild(ACrawlChild* NewChild)
{
    CrawlChildRef = NewChild;
}

void AAnomaly_Object_CrawlChild::MoveChildToTransform()
{
    ACrawlChild* Child = CrawlChildRef.Get();
    if (!Child)
    {
        return;
    }

    if (auto* Controller = Cast<ACrawlChildController>(Child->GetController()))
    {
        Controller->FallFromWheelChair();
    }

    Child->SetActorTransform(ChildMoveTransform, false, nullptr, ETeleportType::TeleportPhysics);
}

#pragma endregion