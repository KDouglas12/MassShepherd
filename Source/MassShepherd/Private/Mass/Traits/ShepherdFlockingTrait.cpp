// Fill out your copyright notice in the Description page of Project Settings.


#include "Mass/Traits/ShepherdFlockingTrait.h"
#include "MassEntityTemplateRegistry.h"
#include "MassEntityManager.h"
#include "MassEntityUtils.h"

void UShepherdFlockingTrait::BuildTemplate(FMassEntityTemplateBuildContext &BuildContext, const UWorld &World) const
{

    FMassEntityManager &EntityManager = UE::Mass::Utils::GetEntityManagerChecked(World);

    FFlockingParams ValidatedFlockingParams = FlockingParams.GetValidated();
    
    const FConstSharedStruct& FlockingParamsWrapper = EntityManager.GetOrCreateConstSharedFragment(ValidatedFlockingParams);
    BuildContext.AddConstSharedFragment(FlockingParamsWrapper);

}
