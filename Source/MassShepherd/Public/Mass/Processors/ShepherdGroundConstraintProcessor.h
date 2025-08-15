// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "MassProcessor.h"
#include "ShepherdGroundConstraintProcessor.generated.h"

/**
 * Processor to perform a simple ground constraint check.
 * Traces downwards from the entity's location and snaps it to the ground surface if found.
 * Requires FTransformFragment and FMassAgentRadiusFragment (or similar size info).
 * Optionally modifies FMassVelocityFragment to stop downward velocity on grounding.
 */
UCLASS()
class MASSSHEPHERD_API UShepherdGroundConstraintProcessor : public UMassProcessor
{
	GENERATED_BODY()

public:
    UShepherdGroundConstraintProcessor();

protected:
    virtual void ConfigureQueries(const TSharedRef<FMassEntityManager>&) override;
    virtual void Execute(FMassEntityManager& EntityManager, FMassExecutionContext& Context) override;

    UPROPERTY(EditAnywhere, Category = "Ground Constraint", meta = (ClampMin = "0.0"))
    float MaxDownwardSearchDistance = 500.0f; // How far below the agent's feet to search for navmesh

    UPROPERTY(EditAnywhere, Category = "Ground Constraint", meta = (ClampMin = "0.0"))
    float GroundOffset = 5.0f; // How far above the found navmesh surface to place the agent's pivot

    UPROPERTY(EditAnywhere, Category = "Ground Constraint")
    bool bZeroVelocityOnGrounding = true; // Should Z velocity be set to 0 when grounded?

    // Optional: For more precise query start point if agent pivot isn't at its base
    // UPROPERTY(EditAnywhere, Category = "Ground Constraint", meta = (ClampMin = "0.0"))
    // float AssumedAgentHalfHeight = 50.0f; 

private:
    FMassEntityQuery EntityQuery;
};