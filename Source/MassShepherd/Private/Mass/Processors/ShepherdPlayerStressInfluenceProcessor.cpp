// Fill out your copyright notice in the Description page of Project Settings.


#include "Mass/Processors/ShepherdPlayerStressInfluenceProcessor.h"
#include "MassExecutionContext.h"
#include "MassCommonFragments.h" // For FTransformFragment
#include "Mass/Fragments/ShepherdSheepFragments.h" // For FSheepStressFragment, FPlayerDataSharedFragment, FSheepBehaviorParams
#include "Mass/Tags/ShepherdSheepTags.h" // For FSheepTag"
#include "Engine/World.h"

UShepherdPlayerStressInfluenceProcessor::UShepherdPlayerStressInfluenceProcessor()
{
    ExecutionFlags = (int32)EProcessorExecutionFlags::All;
    ProcessingPhase = EMassProcessingPhase::PrePhysics;
    // This should run early in the stress calculation pipeline
    ExecutionOrder.ExecuteAfter.Add(TEXT("ShepherdGridUpdateProcessor")); // After grid, if it ever needs it (not for this version)
    ExecutionOrder.ExecuteBefore.Add(TEXT("ShepherdStressPropagationProcessor")); // Player influence first, then propagation
    bRequiresGameThreadExecution = false;
}

void UShepherdPlayerStressInfluenceProcessor::ConfigureQueries(const TSharedRef<FMassEntityManager>& EntityManager)
{
    EntityQuery.Initialize(EntityManager);
    EntityQuery.AddTagRequirement<FSheepTag>(EMassFragmentPresence::All);

    EntityQuery.AddRequirement<FTransformFragment>(EMassFragmentAccess::ReadOnly);    // Sheep's location
    EntityQuery.AddRequirement<FSheepStressFragment>(EMassFragmentAccess::ReadWrite); // To update StressLevel & LastStressIncreaseTime

    EntityQuery.AddSharedRequirement<FPlayerDataSharedFragment>(EMassFragmentAccess::ReadOnly);
    EntityQuery.AddConstSharedRequirement<FSheepBehaviorParams>(EMassFragmentPresence::All); // For PlayerDetectionRadius, PlayerMaxStressPerSecond

    EntityQuery.RegisterWithProcessor(*this);
}

void UShepherdPlayerStressInfluenceProcessor::Execute(FMassEntityManager& EntityManager, FMassExecutionContext& Context)
{
    QUICK_SCOPE_CYCLE_COUNTER(STAT_ShepherdStressPlayerInfluenceProcessor_Execute);
    
    float CurrentGameTime = GetWorld()->GetTimeSeconds();
    EntityQuery.ForEachEntityChunk(Context,
        [this, CurrentGameTime](FMassExecutionContext& ChunkContext)
        {
            const FPlayerDataSharedFragment& PlayerData = ChunkContext.GetSharedFragment<FPlayerDataSharedFragment>();
            if (!PlayerData.bIsValid)
            {
                return; // No valid player, no stress from player
            }

            const FSheepBehaviorParams& BehaviorParams = ChunkContext.GetConstSharedFragment<FSheepBehaviorParams>();
            const float PlayerDetectionRadiusSq = FMath::Square(PlayerDetectionRadius);
            const float MaxStress = MaxStressLevel; // Assuming MaxStressLevel = 1.0f
            const float StressIncreaseRate =PlayerMaxStressPerSecond; // Stress units per second

            const TConstArrayView<FTransformFragment> TransformList = ChunkContext.GetFragmentView<FTransformFragment>();
            TArrayView<FSheepStressFragment> StressFragList = ChunkContext.GetMutableFragmentView<FSheepStressFragment>();

            const float DeltaTime = ChunkContext.GetDeltaTimeSeconds();

            const int32 NumEntities = ChunkContext.GetNumEntities();
            for (int32 i = 0; i < NumEntities; ++i)
            {
                const FVector AgentLocation = TransformList[i].GetTransform().GetLocation();
                FSheepStressFragment& StressFrag = StressFragList[i];

                const float DistSqToPlayer = FVector::DistSquared(AgentLocation, PlayerData.PlayerLocation);

                if (DistSqToPlayer < PlayerDetectionRadiusSq)
                {
                    // Player is close enough to cause stress
                    float IncreaseAmount = StressIncreaseRate * DeltaTime;
                    StressFrag.LastStressIncreaseTime = CurrentGameTime;
                    
                    // Only increase stress if it's not already maxed out
                    if (StressFrag.StressLevel < MaxStress)
                    {
                        StressFrag.StressLevel = FMath::Min(StressFrag.StressLevel + IncreaseAmount, MaxStress);
                        StressFrag.LastStressIncreaseTime = CurrentGameTime;
                        
                        // UE_LOG(LogMass, Verbose, TEXT("Entity %s: Player increased stress to %.2f"),
                        //        *ChunkContext.GetEntity(i).DebugGetDescription(), StressFrag.StressLevel);
                    }
                    // If you want continuous update of LastStressIncreaseTime even if stress is maxed:
                    // StressFrag.LastStressIncreaseTime = CurrentGameTime;
                }
            }
        });
}