// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "MassProcessor.h"
#include "ShepherdRoamingBehaviorProcessor.generated.h"

/**
 * 
 */
UCLASS()
class MASSSHEPHERD_API UShepherdRoamingBehaviorProcessor : public UMassProcessor
{
    GENERATED_BODY()

public:
    UShepherdRoamingBehaviorProcessor();

protected:
    virtual void ConfigureQueries(const TSharedRef<FMassEntityManager>&) override;
    virtual void Execute(FMassEntityManager& EntityManager, FMassExecutionContext& Context) override;
    
private:
    FMassEntityQuery EntityQuery;
};
