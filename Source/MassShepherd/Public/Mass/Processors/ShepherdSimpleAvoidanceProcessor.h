#pragma once

#include "CoreMinimal.h"
#include "MassProcessor.h"
#include "ShepherdSimpleAvoidanceProcessor.generated.h"

// Forward declare your custom grid fragment
struct FCustomSpatialGridSharedFragment;

UCLASS()
class MASSSHEPHERD_API UShepherdSimpleAvoidanceProcessor : public UMassProcessor
{
    GENERATED_BODY()

public:
    UShepherdSimpleAvoidanceProcessor();

protected:
    virtual void ConfigureQueries(const TSharedRef<FMassEntityManager>&) override;
    virtual void Execute(FMassEntityManager& EntityManager, FMassExecutionContext& Context) override;

private:
    FMassEntityQuery EntityQuery;

//This is the correct way to use set parameters for processors in editor.  Don't use in 5.5 though because it sucks.
    //TODO Check back on this in 5.6
    //UPROPERTY(EditDefaultsOnly, Category="Mass", config)
    float RepulsionForceStrength = 1000.0f;


    //UPROPERTY(EditDefaultsOnly, Category="Mass", config)
    float MinSeparationDistance = 0.0f; // If 0, uses sum of radii. Otherwise, this fixed distance.


    //UPROPERTY(EditDefaultsOnly, Category="Mass", config)
    float MaxIndividualRepulsionForce = 4000.0f;
};
