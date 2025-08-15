// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "MassProcessor.h"
#include "ShepherdDampingProcessor.generated.h"

/**
 * 
 */
UCLASS()
class MASSSHEPHERD_API UShepherdDampingProcessor : public UMassProcessor
{
    GENERATED_BODY()

public: UShepherdDampingProcessor();

protected:
    virtual void ConfigureQueries(const TSharedRef<FMassEntityManager>&) override;
    virtual void Execute(FMassEntityManager& EntityManager, FMassExecutionContext& Context) override;

private:
    FMassEntityQuery EntityQuery;

    //TODO 5.6 try making this a UPROPERTY
    float LinearDamping;

};
