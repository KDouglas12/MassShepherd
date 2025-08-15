#include "Mass/Processors/ShepherdStressPropagationProcessor.h" // Ensure this path is correct
#include "MassExecutionContext.h"
#include "MassCommonFragments.h"
#include "Mass/Fragments/ShepherdSheepFragments.h" // For FSheepStressFragment
#include "Mass/Fragments/ShepherdSpatialGridFragments.h" // For FCustomSpatialGridSharedFragment & FMinimalAgentSpatialData
#include "Mass/Tags/ShepherdSheepTags.h" // For FSheepTag
#include "Engine/World.h" // For GetWorld()->GetTime()

// Define CellOffsets statically or as a member if preferred,
// but static const within Execute is fine for this processor.
static const FIntPoint GCellOffsetsForStressPropagation[] = {
    {-1, -1}, {0, -1}, {1, -1},
    {-1,  0}, {0,  0}, {1,  0},
    {-1,  1}, {0,  1}, {1,  1}
};

UShepherdStressPropagationProcessor::UShepherdStressPropagationProcessor()
{
    ExecutionFlags = (int32)EProcessorExecutionFlags::All;
    ProcessingPhase = EMassProcessingPhase::PrePhysics;

    ExecutionOrder.ExecuteAfter.Add(TEXT("ShepherdPlayerStressInfluenceProcessor"));
    ExecutionOrder.ExecuteBefore.Add(TEXT("ShepherdStressDecayProcessor"));

    bRequiresGameThreadExecution = false;
    
    SocialStressPropagationRadius = 400.0f;
    SocialStressPropagationFactor = 0.8f;   
    MaxStressLevel = 1.f;                  
}

void UShepherdStressPropagationProcessor::InitializeInternal(UObject& Owner,
    const TSharedRef<FMassEntityManager>& EntityManager)
{
    Super::InitializeInternal(Owner, EntityManager);
}

void UShepherdStressPropagationProcessor::ConfigureQueries(const TSharedRef<FMassEntityManager>& EntityManager)
{
    EntityQuery.Initialize(EntityManager);
    EntityQuery.AddTagRequirement<FSheepTag>(EMassFragmentPresence::All);
    EntityQuery.AddRequirement<FTransformFragment>(EMassFragmentAccess::ReadOnly);
    EntityQuery.AddRequirement<FSheepStressFragment>(EMassFragmentAccess::ReadWrite);
    EntityQuery.AddSharedRequirement<FCustomSpatialGridSharedFragment>(EMassFragmentAccess::ReadOnly);
    EntityQuery.RegisterWithProcessor(*this);
}

void UShepherdStressPropagationProcessor::Execute(FMassEntityManager& EntityManager, FMassExecutionContext& Context)
{
    QUICK_SCOPE_CYCLE_COUNTER(STAT_ShepherdStressPropagationProcessor_Execute);
    
    const double CurrentGameTime = GetWorld() ? GetWorld()->GetTime().GetWorldTimeSeconds() : 0.0;
    if (CurrentGameTime == 0.0 && GetWorld()) // Log warning if GetWorld gave time 0 but world exists (unlikely but good check)
    {
        UE_LOG(LogMass, Warning, TEXT("ShepherdStressPropagationProcessor: CurrentGameTime is 0. GetWorld()->GetTime() might be an issue."));
    }


    EntityQuery.ParallelForEachEntityChunk(Context,
        [this, CurrentGameTime](FMassExecutionContext& ChunkContext) // Capture 'this' for member parameters
        {
            const FCustomSpatialGridSharedFragment& Grid = ChunkContext.GetSharedFragment<FCustomSpatialGridSharedFragment>();
            // Example: If params were from shared fragment
            // const FSheepBehaviorParams& BehaviorParams = ChunkContext.GetConstSharedFragment<FSheepBehaviorParams>();

            const TConstArrayView<FTransformFragment> TransformList = ChunkContext.GetFragmentView<FTransformFragment>();
            TArrayView<FSheepStressFragment> StressFragList = ChunkContext.GetMutableFragmentView<FSheepStressFragment>();
            
            const int32 NumEntities = ChunkContext.GetNumEntities();

            for (int32 i = 0; i < NumEntities; ++i)
            {
                FSheepStressFragment& CurrentSheepStressFrag = StressFragList[i];
                const FMassEntityHandle CurrentSheepEntity = ChunkContext.GetEntity(i);
                const FVector CurrentSheepLocation = TransformList[i].GetTransform().GetLocation();

                // Start by assuming the highest stress seen is the sheep's own current stress.
                // If a neighbor has higher (factored) stress, this will be updated.
                float HighestNeighborFactoredStress = CurrentSheepStressFrag.StressLevel;

                const FIntPoint CurrentSheepCellCoords = Grid.CalculateCellCoords(CurrentSheepLocation);

                for (const FIntPoint& Offset : GCellOffsetsForStressPropagation) // Use the static const array
                {
                    FIntPoint NeighborCellCoords = CurrentSheepCellCoords + Offset;
                    if (const TArray<FMinimalAgentSpatialData>* CellDataArray = Grid.GetCellData(NeighborCellCoords))
                    {
                        for (const FMinimalAgentSpatialData& NeighborData : *CellDataArray)
                        {
                            if (NeighborData.Entity == CurrentSheepEntity)
                            {
                                continue; // Don't compare with self from grid
                            }

                            // Check actual distance to neighbor from grid
                            if (FVector::DistSquared(CurrentSheepLocation, NeighborData.Location) < FMath::Square(SocialStressPropagationRadius))
                            {
                                // Neighbor is within propagation radius.
                                // Check if neighbor has any stress to propagate.
                                if (NeighborData.StressLevel > KINDA_SMALL_NUMBER) // Neighbor must have some stress
                                {
                                    float NeighborFactoredStress = NeighborData.StressLevel * SocialStressPropagationFactor;
                                    if (NeighborFactoredStress > HighestNeighborFactoredStress)
                                    {
                                        HighestNeighborFactoredStress = NeighborFactoredStress;
                                    }
                                }
                            }
                        }
                    }
                }

                // After checking all neighbors, if a higher stress influence was found from any neighbor
                if (HighestNeighborFactoredStress > CurrentSheepStressFrag.StressLevel)
                {
                    CurrentSheepStressFrag.StressLevel = FMath::Min(HighestNeighborFactoredStress, MaxStressLevel);

                    // Since stress increased due to propagation, update its LastStressIncreaseTime
                    // to current game time. This is important for the StressDecayProcessor's grace period.
                    CurrentSheepStressFrag.LastStressIncreaseTime = CurrentGameTime; 

                    // UE_LOG(LogMass, Verbose, TEXT("Entity %s: Stress propagated. New Stress: %.2f, New LastStressTime: %.2f"),
                    //        *CurrentSheepEntity.DebugGetDescription(), CurrentSheepStressFrag.StressLevel, CurrentSheepStressFrag.LastStressIncreaseTime);
                }
            }
        });
}