// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "MassEntityTraitBase.h"
#include "Mass/Fragments/ShepherdSheepFragments.h"
#include "ShepherdFlockingTrait.generated.h"

UCLASS(meta = (DisplayName = "Flocking"))
class MASSSHEPHERD_API UShepherdFlockingTrait : public UMassEntityTraitBase {
    GENERATED_BODY()

protected:
    virtual void BuildTemplate(FMassEntityTemplateBuildContext& BuildContext, const UWorld& World) const override;
    
    UPROPERTY(Category="Flocking", EditAnywhere)
    FFlockingParams FlockingParams;
};
