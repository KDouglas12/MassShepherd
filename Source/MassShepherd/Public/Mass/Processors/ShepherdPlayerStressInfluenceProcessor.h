// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "MassProcessor.h"
#include "ShepherdPlayerStressInfluenceProcessor.generated.h"

/**
 * 
 */
UCLASS()
class MASSSHEPHERD_API UShepherdPlayerStressInfluenceProcessor : public UMassProcessor {
    GENERATED_BODY()

public:
    UShepherdPlayerStressInfluenceProcessor();

protected:
    virtual void ConfigureQueries(const TSharedRef<FMassEntityManager>&) override;
    virtual void Execute(FMassEntityManager& EntityManager, FMassExecutionContext& Context) override;

private:
    FMassEntityQuery EntityQuery;

    //TODO Make these UPROPERTY in UE5.6
    // Radius within which player directly causes stress
    float PlayerDetectionRadius = 1500.0f;

    // e.g., takes 4 seconds of continuous presence to reach 1.0 stress
    float PlayerMaxStressPerSecond = 0.25f;

    // Typically 1.0 for normalized stress
    float MaxStressLevel = 1.0f;

    // Stress units decaying per second
    float StressDecayRate = 0.1f;

    // Stress level to trigger flocking/herded state
    float StressThresholdForFlocking = 0.5f;

    // Radius for stress propagation between nearby entities
    float SocialStressPropagationRadius = 800.0f;

    // How much stress is "copied"
    float SocialStressPropagationFactor = 0.8f;

};
