// Fill out your copyright notice in the Description page of Project Settings.


#include "Mass/Processors/ShepherdFleeProcessor.h"
#include "MassCommonFragments.h"
#include "MassExecutionContext.h"
//#include "MassEntityManager.h"
#include "MassMovementFragments.h"
//#include "MassSimulationLOD.h" 


#include "Mass/Tags/ShepherdSheepTags.h" 
#include "Mass/Fragments/ShepherdSheepFragments.h"    

UShepherdFleeProcessor::UShepherdFleeProcessor()
{
    bAutoRegisterWithProcessingPhases = true;
    ExecutionFlags = (int32)EProcessorExecutionFlags::Standalone; 
    ProcessingPhase = EMassProcessingPhase::PrePhysics;
    //ExecutionOrder.ExecuteAfter.Add(UE::Mass::ProcessorGroupNames::Behavior);
    ExecutionOrder.ExecuteAfter.Add("MassSteerToMoveTargetProcessor");
    ExecutionOrder.ExecuteBefore.Add(UE::Mass::ProcessorGroupNames::Avoidance);
    bRequiresGameThreadExecution = false;
    
}

void UShepherdFleeProcessor::ConfigureQueries(const TSharedRef<FMassEntityManager>& EntityManager)
{
    EntityQuery.Initialize(EntityManager);
    // This query finds all entities that ARE sheep and NEED the flee logic applied.
    EntityQuery.AddRequirement<FTransformFragment>(EMassFragmentAccess::ReadOnly); // Need sheep's location
    //EntityQuery.AddRequirement<FMassVelocityFragment>(EMassFragmentAccess::ReadWrite); // Need to set velocity
    EntityQuery.AddRequirement<FMassForceFragment>(EMassFragmentAccess::ReadWrite); // Need to add force
    EntityQuery.AddTagRequirement<FSheepTag>(EMassFragmentPresence::All); // Must be a sheep

    // We also need access to the player's data (using the Shared Fragment)
    EntityQuery.AddSharedRequirement<FPlayerDataSharedFragment>(EMassFragmentAccess::ReadWrite);
    EntityQuery.AddConstSharedRequirement<FSheepParams>(EMassFragmentPresence::All);

    EntityQuery.RegisterWithProcessor(*this); 
}

void UShepherdFleeProcessor::Execute(FMassEntityManager& EntityManager, FMassExecutionContext& Context)
{

    QUICK_SCOPE_CYCLE_COUNTER(STAT_SheepFleeProcessor_Execute); 
    
    FVector PlayerLocation = FVector::ZeroVector; 
    FPlayerDataSharedFragment PlayerData = EntityManager.GetOrCreateSharedFragment<FPlayerDataSharedFragment>().Get<FPlayerDataSharedFragment>();

    
    PlayerLocation = PlayerData.PlayerLocation;

    
    float FleeDistance = EntityManager.GetOrCreateConstSharedFragment<FSheepParams>().Get<const FSheepParams>().FleeDistance;
    float FleeSpeed = EntityManager.GetOrCreateConstSharedFragment<FSheepParams>().Get<const FSheepParams>().FleeSpeed;

    
    EntityQuery.ForEachEntityChunk(Context,
        // Capture the PlayerLocation found via ForEachSharedFragment
        [&](FMassExecutionContext& Context)
        {
            const TConstArrayView<FTransformFragment> TransformList = Context.GetFragmentView<FTransformFragment>();
            const TArrayView<FMassForceFragment> ForceList = Context.GetMutableFragmentView<FMassForceFragment>();
            const int32 NumEntities = Context.GetNumEntities();

            for (int32 i = 0; i < NumEntities; ++i)
            {
                const FTransformFragment& Transform = TransformList[i];
                FMassForceFragment& Force = ForceList[i];

                const float DistSq = FVector::DistSquared(Transform.GetTransform().GetLocation(), PlayerLocation);

                if (DistSq < FMath::Square(FleeDistance))
                {
                    FVector FleeDirection = (Transform.GetTransform().GetLocation() - PlayerLocation).GetSafeNormal();
                    Force.Value = FleeDirection * FleeSpeed * 10;
                    
                }
            } 
        }); 
} 