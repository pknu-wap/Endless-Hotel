// Copyright by 2026-1 WAP Game 2 team

#pragma once

#include "Anomaly/Object/EightExit/Anomaly_Object_EightExit.h"
#include <CoreMinimal.h>
#include <Anomaly_Object_CrawlChild.generated.h>

UCLASS()
class ENDLESS_HOTEL_API AAnomaly_Object_CrawlChild : public AAnomaly_Object_EightExit
{
    GENERATED_BODY()

#pragma region Base

public:
    AAnomaly_Object_CrawlChild(const FObjectInitializer& ObjectInitializer);

protected:
    virtual void BeginPlay() override;

protected:
    UPROPERTY(EditAnywhere, Category = "Sound")
    TObjectPtr<class UAudioComponent> ObjectAC;

    UPROPERTY(EditAnywhere, Category = "Sound")
    TObjectPtr<class UAudioComponent> ChildAC;

    UPROPERTY(EditAnywhere, Category = "Transform")
    FTransform StartTransform;

#pragma endregion

#pragma region ReadyAnomaly

public:
    void SetupCrawlChildObject();

#pragma endregion

#pragma region Collapse

public:
    UFUNCTION(BlueprintCallable, Category = "Collapse")
    void ReleasePills();

private:
    void StartPillCollapse();
    void StopPillSpawn() const;
    void HidePills() const;
    void ApplyPathToNiagara();

protected:
    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Collapse")
    TObjectPtr<class UNiagaraComponent> PillNiagara;

    UPROPERTY(EditAnywhere, Category = "Collapse|Spawn", meta = (MakeEditWidget = true))
    FVector SpawnCenter = FVector(0.f, 0.f, 120.f);

    UPROPERTY(EditAnywhere, Category = "Collapse|Path", meta = (MakeEditWidget = true))
    TArray<FVector> FlowPath = { FVector(500.f, 0.f, 0.f), FVector(500.f, 800.f, 0.f), FVector(500.f, 2500.f, 0.f) };

    UPROPERTY(EditAnywhere, Category = "Collapse|Spawn", meta = (ClampMin = "1"))
    int32 PillCount = 20000;

    UPROPERTY(EditAnywhere, Category = "Collapse|Pill", meta = (ClampMin = "0.001"))
    float PillMeshSize = 0.08f;

    UPROPERTY(EditAnywhere, Category = "Collapse|Pill", meta = (ClampMin = "1"))
    float PillDiameter = 9.f;

    UPROPERTY(EditAnywhere, Category = "Collapse|Pill", meta = (ClampMin = "0"))
    float PillSpeed = 800.f;

    UPROPERTY(EditAnywhere, Category = "Collapse|Fill", meta = (ClampMin = "1"))
    float FillHeight = 120.f;

    UPROPERTY(EditAnywhere, Category = "Collapse|Fill", meta = (ClampMin = "1"))
    float HallHalfWidth = 150.f;

    UPROPERTY(EditAnywhere, Category = "Collapse|Fill", meta = (ClampMin = "1"))
    float GridCellSize = 27.f;

    UPROPERTY(EditAnywhere, Category = "Collapse|Timing", meta = (ClampMin = "0.1"))
    float PillStartDelay = 3.f;

    UPROPERTY(EditAnywhere, Category = "Collapse|Timing", meta = (ClampMin = "0.1"))
    float PillSpawnDuration = 8.f;

    UPROPERTY(EditAnywhere, Category = "Collapse|Timing", meta = (ClampMin = "0.1"))
    float PillReleaseDuration = 3.f;

private:
    FTimerHandle PillStartTimer;
    FTimerHandle PillSpawnTimer;
    FTimerHandle PillHideTimer;

#pragma endregion

};