// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "MassProcessor.h"
#include "ShepherdStressDecayProcessor.generated.h"

/**
 * 
 */
UCLASS()
class MASSSHEPHERD_API UShepherdStressDecayProcessor : public UMassProcessor
{
    GENERATED_BODY()

public:
    UShepherdStressDecayProcessor();

protected:
    virtual void ConfigureQueries(const TSharedRef<FMassEntityManager>&) override;
    virtual void Execute(FMassEntityManager& EntityManager, FMassExecutionContext& Context) override;

private:
    FMassEntityQuery EntityQuery;

    // Parameters for decay - set in constructor for now
    // TODO UE 5.6: Investigate making these UPROPERTY if processor UPROPERTIES are supported
    float StressDecayRate; // Amount of stress to decay per second
    float MinStressLevel;  // Usually 0.0f
};
