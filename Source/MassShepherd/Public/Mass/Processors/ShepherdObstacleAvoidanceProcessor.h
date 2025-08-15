// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "MassProcessor.h"
#include "ShepherdObstacleAvoidanceProcessor.generated.h"

/**
 * 
 */
UCLASS()
class MASSSHEPHERD_API UShepherdObstacleAvoidanceProcessor : public UMassProcessor {
    GENERATED_BODY()

public:
    UShepherdObstacleAvoidanceProcessor();

protected:
    virtual void ConfigureQueries(const TSharedRef<FMassEntityManager>&) override;
    virtual void Execute(FMassEntityManager& EntityManager, FMassExecutionContext& Context) override;

private:
    // Configuration parameters (initialized in constructor for now)
    float PredictionTime;
    float SideFeelerOffsetMultiplier;
    float ProjectionDeviationThreshold;
    float AvoidanceSteeringStrength;
    float FeelerProjectionVerticalExtent;

    // Internal cached value
    float ProjectionDeviationThresholdSq;

    FMassEntityQuery EntityQuery;
};
