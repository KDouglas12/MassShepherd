// Fill out your copyright notice in the Description page of Project Settings.


#include "Mass/Processors/ShepherdStressDecayProcessor.h"
#include "MassExecutionContext.h"
#include "Mass/Fragments/ShepherdSheepFragments.h"
#include "Mass/Tags/ShepherdSheepTags.h"
#include "Engine/World.h"

UShepherdStressDecayProcessor::UShepherdStressDecayProcessor()
{
    ExecutionFlags = (int32)EProcessorExecutionFlags::All;
    ProcessingPhase = EMassProcessingPhase::PrePhysics;

    // Order: Should run after stress increase/propagation, but before state decision
    // so the decision is based on the decayed value for the frame.
    ExecutionOrder.ExecuteAfter.Add(TEXT("ShepherdStressPropagationProcessor"));
    ExecutionOrder.ExecuteBefore.Add(TEXT("ShepherdStateDecisionProcessor"));

    bRequiresGameThreadExecution = false;

    // Initialize parameters
    // TODO UE 5.6: Move to UPROPERTY or ConstSharedFragment later
    StressDecayRate = 0.1f; // 0.1 stress units per second Stress is 0 - 1.0
    MinStressLevel = 0.0f;
}

void UShepherdStressDecayProcessor::ConfigureQueries(const TSharedRef<FMassEntityManager>& EntityManager)
{
    EntityQuery.Initialize(EntityManager);
    EntityQuery.AddTagRequirement<FSheepTag>(EMassFragmentPresence::All); // Act on all sheep
    EntityQuery.AddRequirement<FSheepStressFragment>(EMassFragmentAccess::ReadWrite); // To read and decrease StressLevel
    EntityQuery.AddConstSharedRequirement<FSheepBehaviorParams>(EMassFragmentPresence::All); // For StressDecayRate, MinStressLevel
    EntityQuery.RegisterWithProcessor(*this);
}

void UShepherdStressDecayProcessor::Execute(FMassEntityManager& EntityManager, FMassExecutionContext& Context)
{
    QUICK_SCOPE_CYCLE_COUNTER(STAT_ShepherdStressDecayProcessor_Execute);

    const double CurrentGameTime = GetWorld()->GetTime().GetWorldTimeSeconds();

    EntityQuery.ForEachEntityChunk(Context,
        [this, CurrentGameTime](FMassExecutionContext& ChunkContext)
        {
            TArrayView<FSheepStressFragment> StressFragList = ChunkContext.GetMutableFragmentView<FSheepStressFragment>();
            const FSheepBehaviorParams& SheepBehaviorParams = ChunkContext.GetConstSharedFragment<FSheepBehaviorParams>();
            const float DeltaTime = ChunkContext.GetDeltaTimeSeconds();
            const int32 NumEntities = ChunkContext.GetNumEntities();

            for (int32 i = 0; i < NumEntities; ++i)
            {
                FSheepStressFragment& StressFrag = StressFragList[i];

                // Check if the grace period has passed since the last stress increase
                if (StressFrag.StressLevel > this->MinStressLevel &&
                    (StressFrag.LastStressIncreaseTime <= 0.0f || CurrentGameTime >= (StressFrag.LastStressIncreaseTime + SheepBehaviorParams.StressResetDelay)))
                {
                    float DecayAmount = this->StressDecayRate * DeltaTime;
                    StressFrag.StressLevel = FMath::Max(StressFrag.StressLevel - DecayAmount, MinStressLevel);

                    //UE_LOG(LogMass, Warning, TEXT("Entity %s: Stress decayed to %.2f. Grace period passed."),
                    //        *ChunkContext.GetEntity(i).DebugGetDescription(), StressFrag.StressLevel);
                }
                // else
                // {
                //    UE_LOG(LogMass, Verbose, TEXT("Entity %s: Stress %.2f. Inside grace period (LastStressTime: %.2f, Grace: %.2f). No decay."),
                //        *ChunkContext.GetEntity(i).DebugGetDescription(), StressFrag.StressLevel, StressFrag.LastStressIncreaseTime, this->StressDecayGracePeriod);
                // }
            }
        });
}