// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "MassEntityTraitBase.h"
#include "Mass/Fragments/ShepherdSheepFragments.h"
#include "ShepherdSheepBehaviorTrait.generated.h"


UCLASS()
class MASSSHEPHERD_API UShepherdSheepBehaviorTrait : public UMassEntityTraitBase
{
    GENERATED_BODY()

public:
    virtual void BuildTemplate(FMassEntityTemplateBuildContext& BuildContext, const UWorld& World) const override;

    UPROPERTY(EditAnywhere, Category = "Mass|Parameters")
    FSheepBehaviorParams BehaviorParams;

    UPROPERTY(Category="Flocking", EditAnywhere)
    FFlockingParams FlockingParams;

    UPROPERTY(EditAnywhere, Category = "Mass|Parameters")
    FSheepStateFragment SheepStateFragment;

    UPROPERTY(EditAnywhere, Category = "Mass|Parameters")
    FSheepRoamingParams RoamingParams;
};