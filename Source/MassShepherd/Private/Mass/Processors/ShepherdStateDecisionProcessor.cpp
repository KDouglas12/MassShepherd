#include "Mass/Processors/ShepherdStateDecisionProcessor.h" 
#include "MassExecutionContext.h"
#include "MassCommonFragments.h"     
#include "Mass/Tags/ShepherdSheepTags.h"     
#include "Mass/Fragments/ShepherdSheepFragments.h"
#include "Engine/World.h"


UShepherdStateDecisionProcessor::UShepherdStateDecisionProcessor()
{
    ExecutionFlags = (int32)EProcessorExecutionFlags::Standalone;
    ProcessingPhase = EMassProcessingPhase::PrePhysics;
    ExecutionOrder.ExecuteAfter.Add(TEXT("ShepherdCustomGridUpdateProcessor"));
    
    bRequiresGameThreadExecution = false;
}

void UShepherdStateDecisionProcessor::ConfigureQueries()
{
    EntityQuery.AddTagRequirement<FSheepTag>(EMassFragmentPresence::All); // Operate on all sheep
    EntityQuery.AddRequirement<FTransformFragment>(EMassFragmentAccess::ReadOnly);
    EntityQuery.AddRequirement<FSheepStateFragment>(EMassFragmentAccess::ReadWrite); // To update the enum
    EntityQuery.AddSharedRequirement<FPlayerDataSharedFragment>(EMassFragmentAccess::ReadOnly);
    EntityQuery.AddConstSharedRequirement<FSheepBehaviorParams>(EMassFragmentPresence::All);

    
    EntityQuery.RegisterWithProcessor(*this);
}

void UShepherdStateDecisionProcessor::Execute(FMassEntityManager& EntityManager, FMassExecutionContext& Context)
{
    QUICK_SCOPE_CYCLE_COUNTER(STAT_ShepherdStateDecisionProcessor_Execute);

    // DO NOT get shared fragments here using the main 'Context' object for an EntityQuery

    EntityQuery.ForEachEntityChunk(EntityManager, Context,
        // Capture 'this' if you need access to processor members,
        // but for shared fragments, get them from ChunkContext.
        // The main 'Context' is implicitly captured if you don't specify a capture list,
        // but it's better practice to be explicit or rely on ChunkContext.
        [](FMassExecutionContext& ChunkContext) // Use a different name for the lambda's context
        {
            // GET SHARED FRAGMENTS HERE, using ChunkContext
            const FPlayerDataSharedFragment& PlayerData = ChunkContext.GetSharedFragment<FPlayerDataSharedFragment>();
            const FSheepBehaviorParams& BehaviorParams = ChunkContext.GetConstSharedFragment<FSheepBehaviorParams>();

            if (!PlayerData.bIsValid)
            {
                TArrayView<FSheepStateFragment> StateList = ChunkContext.GetMutableFragmentView<FSheepStateFragment>();
                const int32 NumEntities = ChunkContext.GetNumEntities();

                for (int32 i = 0; i < NumEntities; ++i)
                {
                    FSheepStateFragment& State = StateList[i];
                    const FMassEntityHandle Entity = ChunkContext.GetEntity(i);

                    if (State.CurrentAIState != ESheepState::Roaming)
                    {
                        State.CurrentAIState = ESheepState::Roaming;
                    }
                    ChunkContext.Defer().AddTag<FIsRoamingTag>(Entity);
                    ChunkContext.Defer().RemoveTag<FIsFlockingTag>(Entity);
                    
                }
                return; // Player data not valid, all sheep handled for Roaming.
            }

            // Player data IS valid, proceed with threat assessment
            const float ThreatRadiusSq = FMath::Square(BehaviorParams.DirectThreatRadius);
            const TConstArrayView<FTransformFragment> TransformList = ChunkContext.GetFragmentView<FTransformFragment>();
            TArrayView<FSheepStateFragment> StateList = ChunkContext.GetMutableFragmentView<FSheepStateFragment>();
            const int32 NumEntities = ChunkContext.GetNumEntities();
            // GetWorld() for CreateNewAction. This implies the processor might need bRequiresGameThreadExecution = true
            // and 'this' captured, or the World passed in some other way if it's a static lambda.
            // For simplicity, assuming this processor is now bRequiresGameThreadExecution = true to get World for CreateNewAction.
            UWorld* WorldForAction = ChunkContext.GetWorld();


            for (int32 i = 0; i < NumEntities; ++i)
            {
                FSheepStateFragment& State = StateList[i];
                const FVector AgentLocation = TransformList[i].GetTransform().GetLocation();
                const FMassEntityHandle Entity = ChunkContext.GetEntity(i);

                const bool bIsNearPlayer = (FVector::DistSquared(AgentLocation, PlayerData.PlayerLocation) < ThreatRadiusSq);
                ESheepState TargetState = bIsNearPlayer ? ESheepState::BeingHerded : ESheepState::Roaming;

                bool bStateChanged = false;
                if (State.CurrentAIState != TargetState)
                {
                    State.CurrentAIState = TargetState;
                    bStateChanged = true;
                }

                if (TargetState == ESheepState::Roaming)
                {
                    ChunkContext.Defer().AddTag<FIsRoamingTag>(Entity);
                    ChunkContext.Defer().RemoveTag<FIsFlockingTag>(Entity);
                    // RoamingBehaviorProcessor will handle the MoveTarget for these entities.
                    // If changing FROM Herded TO Roaming, the RoamingBehaviorProcessor will pick up next frame.
                    // The MoveTarget might be briefly stale if not explicitly managed here.
                }
                else // TargetState is BeingHerded
                {
                    ChunkContext.Defer().AddTag<FIsFlockingTag>(Entity);
                    ChunkContext.Defer().RemoveTag<FIsRoamingTag>(Entity);
                    // FlockingBehaviorProcessor (for herded sheep) will handle the MoveTarget.
                }
                
            }
        });
}