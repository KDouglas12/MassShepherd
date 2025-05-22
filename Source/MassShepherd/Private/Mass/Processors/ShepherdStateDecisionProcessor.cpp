#include "Mass/Processors/ShepherdStateDecisionProcessor.h"
#include "MassExecutionContext.h"
#include "MassCommonTypes.h"
#include "MassCommonFragments.h" // Not strictly needed if FTransformFragment is removed
#include "Mass/Fragments/ShepherdSheepFragments.h" // For FSheepStateFragment, FSheepStressFragment, FShepherdRoamingStateFragment, FSheepBehaviorParams, ESheepState
#include "Mass/Tags/ShepherdSheepTags.h" // For FSheepTag

UShepherdStateDecisionProcessor::UShepherdStateDecisionProcessor()
{
    ExecutionFlags = (int32)EProcessorExecutionFlags::Standalone;
    ProcessingPhase = EMassProcessingPhase::PrePhysics;
    ExecutionOrder.ExecuteInGroup = UE::Mass::ProcessorGroupNames::Behavior;

    // This processor should run after stress calculations and roaming behavior (to check bIsRoamingComplete)
    // and before state transitions.
    //ExecutionOrder.ExecuteAfter.Add(TEXT("ShepherdStressDecayProcessor"));
    //ExecutionOrder.ExecuteAfter.Add(TEXT("ShepherdRoamingBehaviorProcessor")); // IMPORTANT: To read bIsRoamingComplete set by Roaming
    ExecutionOrder.ExecuteBefore.Add(TEXT("ShepherdStateTransitionProcessor"));

    bRequiresGameThreadExecution = false;
}

void UShepherdStateDecisionProcessor::ConfigureQueries()
{
    EntityQuery.AddTagRequirement<FSheepTag>(EMassFragmentPresence::All);

    // Fragments needed to MAKE the decision
    EntityQuery.AddRequirement<FSheepStressFragment>(EMassFragmentAccess::ReadOnly);    // To read StressLevel
    EntityQuery.AddRequirement<FSheepStateFragment>(EMassFragmentAccess::ReadWrite); // Read CurrentAIState, Write DesiredAIState
    EntityQuery.AddRequirement<FSheepRoamingStateFragment>(EMassFragmentAccess::ReadOnly, EMassFragmentPresence::Optional); // To read bIsRoamingComplete

    // Shared data needed for the decision
    EntityQuery.AddSharedRequirement<FPlayerDataSharedFragment>(EMassFragmentAccess::ReadOnly);
    EntityQuery.AddConstSharedRequirement<FSheepBehaviorParams>(EMassFragmentPresence::All); // For thresholds

    EntityQuery.RegisterWithProcessor(*this);
}

void UShepherdStateDecisionProcessor::Execute(FMassEntityManager& EntityManager, FMassExecutionContext& Context)
{
    QUICK_SCOPE_CYCLE_COUNTER(STAT_ShepherdStateDecisionProcessor_Execute);

    EntityQuery.ForEachEntityChunk(EntityManager, Context,
        [](FMassExecutionContext& ChunkContext)
        {
            const FPlayerDataSharedFragment& PlayerData = ChunkContext.GetSharedFragment<FPlayerDataSharedFragment>();
            const FSheepBehaviorParams& BehaviorParams = ChunkContext.GetConstSharedFragment<FSheepBehaviorParams>();

            const TConstArrayView<FSheepStressFragment> StressFragList = ChunkContext.GetFragmentView<FSheepStressFragment>();
            TArrayView<FSheepStateFragment> StateFragList = ChunkContext.GetMutableFragmentView<FSheepStateFragment>();
            // RoamingStateList will be valid if the archetype contains FShepherdRoamingStateFragment
            const TConstArrayView<FSheepRoamingStateFragment> RoamingStateList = ChunkContext.GetFragmentView<FSheepRoamingStateFragment>();

            const int32 NumEntities = ChunkContext.GetNumEntities();

            for (int32 i = 0; i < NumEntities; ++i)
            {
                FSheepStateFragment& StateFrag = StateFragList[i];
                const FSheepStressFragment& StressFrag = StressFragList[i];

                ESheepState DeterminedDesiredState = ESheepState::Idle; // Default to Idle
                
                if (!PlayerData.bIsValid)
                {
                    DeterminedDesiredState = ESheepState::Idle; // If no player, sheep are idle
                }
                else // Player data is valid
                {
                    if (StressFrag.StressLevel >= BehaviorParams.StressThresholdForFlocking) // Use the param: 0.5f
                    {
                        DeterminedDesiredState = ESheepState::BeingHerded; // High stress -> Flock/Herded
                    }
                    // Stress is low enough to not be herded
                    else if (StateFrag.CurrentAIState == ESheepState::BeingHerded && StressFrag.StressLevel < BehaviorParams.StressThresholdForExitFlocking)
                    {
                        // Was herded, stress dropped below exit threshold -> Start Roaming to disperse
                        DeterminedDesiredState = ESheepState::Roaming;
                    }
                    else if (StateFrag.CurrentAIState == ESheepState::Roaming)
                    {
                        
                        if (RoamingStateList[i].bIsRoamingComplete)
                        {
                            DeterminedDesiredState = ESheepState::Idle; // Roaming dispersion is done, go Idle
                        }
                        else
                        {
                            DeterminedDesiredState = ESheepState::Roaming; // Continue Roaming
                        }
                    }
                    else if (StateFrag.CurrentAIState == ESheepState::Idle)
                    {
                        // Currently Idle and stress is low, remain Idle
                        DeterminedDesiredState = ESheepState::Idle;
                    }
                    else
                    {
                        // Default for any other current states when stress is low (e.g., if new states are added)
                        DeterminedDesiredState = StateFrag.CurrentAIState;
                    }
                }

                StateFrag.DesiredAIState = DeterminedDesiredState;

                // UE_LOG(LogMass, Log, TEXT("Entity %s: CurrentState: %d, Stress: %.2f, RoamingComplete: %s -> DesiredState: %d"),
                //        *ChunkContext.GetEntity(i).DebugGetDescription(),
                //        (int32)StateFrag.CurrentAIState,
                //        StressFrag.StressLevel,
                //        (RoamingStateList.Num() > 0 && RoamingStateList.GetData() != nullptr && StateFrag.CurrentAIState == ESheepState::Roaming) ? (RoamingStateList[i].bIsRoamingComplete ? TEXT("Yes") : TEXT("No")) : TEXT("N/A"),
                //        (int32)StateFrag.DesiredAIState);
            }
        });
}