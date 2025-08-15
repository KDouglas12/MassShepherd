// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "MassProcessor.h"
#include "ShepherdStressPropagationProcessor.generated.h"

/**
 * 
 */
UCLASS()
class MASSSHEPHERD_API UShepherdStressPropagationProcessor : public UMassProcessor
{
    GENERATED_BODY()


public:
    UShepherdStressPropagationProcessor();

protected:
    virtual void InitializeInternal(UObject& Owner, const TSharedRef<FMassEntityManager>& EntityManager) override;
    virtual void ConfigureQueries(const TSharedRef<FMassEntityManager>&) override;
    virtual void Execute(FMassEntityManager& EntityManager, FMassExecutionContext& Context) override;

private:
    FMassEntityQuery EntityQuery;

    // Parameters - set in constructor for now
    // TODO UE 5.6: Investigate UPROPERTY or move to ConstSharedFragment
    float SocialStressPropagationRadius;
    float SocialStressPropagationFactor;
    float MaxStressLevel;
};
