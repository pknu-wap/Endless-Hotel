// Copyright by 2026-1 WAP Game 2 team

#include "Anomaly/Object/EightExit/CrawlChild/Anomaly_Object_CrawlChild.h"

#include <Components/AudioComponent.h>
#include <Components/StaticMeshComponent.h>
#include <NiagaraComponent.h>
#include <NiagaraDataInterfaceArrayFunctionLibrary.h>
#include <TimerManager.h>

#pragma region Base

AAnomaly_Object_CrawlChild::AAnomaly_Object_CrawlChild(const FObjectInitializer& ObjectInitializer) : Super(ObjectInitializer)
{
    ObjectAC = CreateDefaultSubobject<UAudioComponent>(TEXT("ObjectAC"));
    ObjectAC->SetupAttachment(RootComponent);
    ObjectAC->SetAutoActivate(false);

    ChildAC = CreateDefaultSubobject<UAudioComponent>(TEXT("ChildAC"));
    ChildAC->SetupAttachment(RootComponent);
    ChildAC->SetAutoActivate(false);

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

    PillNiagara->DeactivateImmediate();
    PillNiagara->SetVisibility(false);

    Object->SetWorldTransform(StartTransform);
    Object->SetVisibility(false, false);
    Object->SetCollisionEnabled(ECollisionEnabled::NoCollision);

    ObjectAC->Stop();
    ChildAC->Stop();

    GetWorldTimerManager().SetTimer(PillStartTimer, this, &ThisClass::StartPillCollapse, FMath::Max(PillStartDelay, 0.1f), false);
}

#pragma endregion

#pragma region Collapse

void AAnomaly_Object_CrawlChild::ReleasePills()
{
    GetWorldTimerManager().ClearTimer(PillStartTimer);
    GetWorldTimerManager().ClearTimer(PillSpawnTimer);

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
    ChildAC->Play();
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