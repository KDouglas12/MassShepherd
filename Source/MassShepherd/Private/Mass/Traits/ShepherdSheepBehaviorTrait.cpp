// Fill out your copyright notice in the Description page of Project Settings.


#include "Mass/Traits/ShepherdSheepBehaviorTrait.h"
#include "MassEntityTemplateRegistry.h"    // For FMassEntityTemplateBuildContext
#include "MassEntityManager.h"             // For GetOrCreateConstSharedFragment
#include "Engine/World.h"

void UShepherdSheepBehaviorTrait::BuildTemplate(FMassEntityTemplateBuildContext& BuildContext, const UWorld& World) const
{
    FMassEntityManager& EntityManager = UE::Mass::Utils::GetEntityManagerChecked(World);
    
    const FConstSharedStruct& BehaviorParamsWrapper = EntityManager.GetOrCreateConstSharedFragment(BehaviorParams);
    BuildContext.AddConstSharedFragment(BehaviorParamsWrapper);

    
    FFlockingParams ValidatedFlockingParams = FlockingParams.GetValidated();
    const FConstSharedStruct& FlockingParamsWrapper = EntityManager.GetOrCreateConstSharedFragment(ValidatedFlockingParams);
    BuildContext.AddConstSharedFragment(FlockingParamsWrapper);


    FSheepRoamingParams ValidatedRoamingParams = RoamingParams.GetValidated();
    const FConstSharedStruct& SheepRoamParamsWrapper = EntityManager.GetOrCreateConstSharedFragment(ValidatedRoamingParams);
    BuildContext.AddConstSharedFragment(SheepRoamParamsWrapper);
    
    BuildContext.AddFragment<FSheepStateFragment>();
    BuildContext.AddFragment<FSheepRoamingStateFragment>();
}