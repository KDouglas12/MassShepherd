// Fill out your copyright notice in the Description page of Project Settings.


#include "Mass/Processors/ShepherdStateTransitionProcessor.h"
#include "MassExecutionContext.h"
#include "MassCommonFragments.h" 
#include "MassNavigationFragments.h"
#include "Mass/Fragments/ShepherdSheepFragments.h" // For FSheepStateFragment, ESheepState, FShepherdRoamingStateFragment
#include "Mass/Tags/ShepherdSheepTags.h"         // For FIsRoamingTag, FIsFlockingTag

UShepherdStateTransitionProcessor::UShepherdStateTransitionProcessor()
{
    ExecutionFlags = (int32)EProcessorExecutionFlags::Standalone;
    ProcessingPhase = EMassProcessingPhase::PrePhysics;
    ExecutionOrder.ExecuteInGroup = UE::Mass::ProcessorGroupNames::Behavior;
    // This processor needs to run directly after StateDecisionProcessor
    ExecutionOrder.ExecuteAfter.Add(TEXT("ShepherdStateDecisionProcessor")); 
    
    bRequiresGameThreadExecution = false;
}

void UShepherdStateTransitionProcessor::ConfigureQueries(const TSharedRef<FMassEntityManager>& EntityManager)
{
    EntityQuery.Initialize(EntityManager);
    EntityQuery.AddRequirement<FSheepStateFragment>(EMassFragmentAccess::ReadWrite);
    EntityQuery.AddRequirement<FTransformFragment>(EMassFragmentAccess::ReadOnly);       
    EntityQuery.AddRequirement<FMassMoveTargetFragment>(EMassFragmentAccess::ReadWrite);

    // State-specific fragments - make them optional if they are truly added/removed.
    // If they are always present and just initialized/cleared, ReadWrite is fine.
    EntityQuery.AddRequirement<FSheepRoamingStateFragment>(EMassFragmentAccess::ReadWrite, EMassFragmentPresence::Optional);
    
    EntityQuery.RegisterWithProcessor(*this);
}

void UShepherdStateTransitionProcessor::Execute(FMassEntityManager& EntityManager, FMassExecutionContext& Context)
{
    QUICK_SCOPE_CYCLE_COUNTER(STAT_ShepherdStateTransitionProcessor_Execute);

    EntityQuery.ForEachEntityChunk(Context,
        [](FMassExecutionContext& ChunkContext)
        {
            const int32 NumEntities = ChunkContext.GetNumEntities();
            TArrayView<FSheepStateFragment> StateFragList = ChunkContext.GetMutableFragmentView<FSheepStateFragment>();

            // Get views for optional fragments. Check for null before accessing.
            TArrayView<FSheepRoamingStateFragment> RoamingStateList = ChunkContext.GetMutableFragmentView<FSheepRoamingStateFragment>();
            

            for (int32 i = 0; i < NumEntities; ++i)
            {
                FSheepStateFragment& StateFrag = StateFragList[i];
                const FMassEntityHandle Entity = ChunkContext.GetEntity(i);

                if (StateFrag.CurrentAIState != StateFrag.DesiredAIState)
                {
                    ESheepState PreviousState = StateFrag.CurrentAIState;
                    ESheepState NewState = StateFrag.DesiredAIState;
                    
                    StateFrag.CurrentAIState = NewState; 

                    // --- Handle Exiting Previous State ---
                    switch (PreviousState)
                    {
                        case ESheepState::Roaming:
                            ChunkContext.Defer().RemoveTag<FIsRoamingTag>(Entity);
                            break;
                        
                        case ESheepState::BeingHerded:
                            ChunkContext.Defer().RemoveTag<FIsFlockingTag>(Entity);
                            break;
                        
                        case ESheepState::Idle:
                            ChunkContext.Defer().RemoveTag<FIsIdleTag>(Entity);
                        
                        default:
                            break;
                    }

                    // --- Handle Entering New State ---
                    switch (NewState)
                    {
                        case ESheepState::Roaming:
                            ChunkContext.Defer().AddTag<FIsRoamingTag>(Entity);
                            
                            if (RoamingStateList.Num() > 0 && RoamingStateList.GetData() != nullptr) 
                            {
                                FSheepRoamingStateFragment& RoamState = RoamingStateList[i];
                                RoamState.TimeToNextDecision = 0.0f; // Force immediate decision by RoamingBehaviorProcessor
                                RoamState.bHasValidWanderTarget = false;
                                RoamState.bIsRoamingComplete = false;
                                RoamState.CurrentWanderTarget = FVector::ZeroVector; // Clear old target
                            }
                            break;
                        
                        case ESheepState::BeingHerded:
                            ChunkContext.Defer().AddTag<FIsFlockingTag>(Entity);
                            break;
                        
                        case ESheepState::Idle:
                            ChunkContext.Defer().AddTag<FIsIdleTag>(Entity);
                            break;
                    
                        default:
                            break;
                    }
                    
                }
            }
        });
}