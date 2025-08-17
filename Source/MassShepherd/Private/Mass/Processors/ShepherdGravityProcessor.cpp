// Fill out your copyright notice in the Description page of Project Settings.

#include "Mass/Processors/ShepherdGravityProcessor.h"

#include "MassCommonFragments.h"
#include "MassExecutionContext.h"
#include "MassMovementFragments.h"
#include "Mass/Tags/ShepherdSheepTags.h" 


UShepherdGravityProcessor::UShepherdGravityProcessor()
{
    ProcessingPhase = EMassProcessingPhase::PrePhysics;
    ExecutionOrder.ExecuteInGroup = UE::Mass::ProcessorGroupNames::Avoidance;
    ExecutionOrder.ExecuteAfter.Add(TEXT("ShepherdCustomSimpleAvoidanceProcessor"));
    //ExecutionOrder.ExecuteAfter.Add(TEXT("ShepherdFleeProcessor"));
    bRequiresGameThreadExecution = false;
}

void UShepherdGravityProcessor::ConfigureQueries(const TSharedRef<FMassEntityManager>& EntityManager)
{
    EntityQuery.Initialize(EntityManager);
    EntityQuery.AddRequirement<FMassVelocityFragment>(EMassFragmentAccess::ReadWrite);
    EntityQuery.AddTagRequirement<FAffectedByGravityTag>(EMassFragmentPresence::All);

    EntityQuery.RegisterWithProcessor(*this);
}

void UShepherdGravityProcessor::Execute(FMassEntityManager& EntityManager, FMassExecutionContext& Context)
{
    // Assuming a constant gravitational acceleration affecting force.
    // If you want to simulate actual F=mg, you'd need a Mass fragment.
    const float GravityVelocityMagnitude = -980.0f; // Adjust as needed, units depend on your movement integration

    EntityQuery.ForEachEntityChunk(Context,
        [GravityVelocityMagnitude](FMassExecutionContext& Context)
        {
            const TArrayView<FMassVelocityFragment> VelocityList = Context.GetMutableFragmentView<FMassVelocityFragment>();
            const int32 NumEntities = Context.GetNumEntities();
            
            for (int32 i = 0; i < NumEntities; ++i)
            {
                // Add gravity to any existing forces
                 VelocityList[i].Value.Z = GravityVelocityMagnitude;

            }
        });
}