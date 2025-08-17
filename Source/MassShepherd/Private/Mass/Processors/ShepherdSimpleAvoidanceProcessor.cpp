#include "Mass/Processors/ShepherdSimpleAvoidanceProcessor.h"
#include "MassExecutionContext.h"
#include "MassEntityManager.h"
#include "MassCommonFragments.h" 
#include "MassMovementFragments.h"
#include "MassNavigationFragments.h"
#include "Mass/Fragments/ShepherdSpatialGridFragments.h"
#include "Math/UnrealMathUtility.h"

#include "Mass/Processors/ShepherdGridUpdateProcessor.h" 

UShepherdSimpleAvoidanceProcessor::UShepherdSimpleAvoidanceProcessor()
{
    ExecutionFlags = (int32)EProcessorExecutionFlags::Standalone;
    ProcessingPhase = EMassProcessingPhase::PrePhysics;
    ExecutionOrder.ExecuteInGroup = UE::Mass::ProcessorGroupNames::Avoidance;
    
    bRequiresGameThreadExecution = false;
}

void UShepherdSimpleAvoidanceProcessor::ConfigureQueries(const TSharedRef<FMassEntityManager>& EntityManager)
{
    EntityQuery.Initialize(EntityManager);
    EntityQuery.AddRequirement<FTransformFragment>(EMassFragmentAccess::ReadOnly);
    EntityQuery.AddRequirement<FAgentRadiusFragment>(EMassFragmentAccess::ReadOnly); 
    EntityQuery.AddRequirement<FMassForceFragment>(EMassFragmentAccess::ReadWrite);  
    EntityQuery.AddSharedRequirement<FCustomSpatialGridSharedFragment>(EMassFragmentAccess::ReadOnly);
    EntityQuery.RegisterWithProcessor(*this);
}

void UShepherdSimpleAvoidanceProcessor::Execute(FMassEntityManager& EntityManager, FMassExecutionContext& Context)
{
    QUICK_SCOPE_CYCLE_COUNTER(STAT_CustomSimpleAvoidanceProcessor_Execute);

    EntityQuery.ParallelForEachEntityChunk(Context,
        [this] 
        (FMassExecutionContext& Context)
        {
            const FCustomSpatialGridSharedFragment& GridFragment = Context.GetSharedFragment<FCustomSpatialGridSharedFragment>();
            const int32 NumEntities = Context.GetNumEntities();
            
            const TConstArrayView<FTransformFragment> TransformList = Context.GetFragmentView<FTransformFragment>();
            const TConstArrayView<FAgentRadiusFragment> RadiusList = Context.GetFragmentView<FAgentRadiusFragment>();
            TArrayView<FMassForceFragment> ForceList = Context.GetMutableFragmentView<FMassForceFragment>();

            
            static const FIntPoint CellCheckOffsets[] =
                { 
                {-1,-1},{0,-1},{1,-1},
                {-1,0 },{0,0 },{1,0 },
                {-1,1 },{0,1 },{1,1 }
                };


            for (int32 i = 0; i < NumEntities; ++i)
            {
                const FMassEntityHandle CurrentEntityHandle = Context.GetEntity(i);
                const FVector CurrentLocation = TransformList[i].GetTransform().GetLocation();
                const float CurrentRadius = RadiusList[i].Radius;
                FMassForceFragment& CurrentAgentForce = ForceList[i]; 

                FVector AccumulatedAvoidanceForceThisFrame = FVector::ZeroVector;
                const FIntPoint CurrentCellCoords = GridFragment.CalculateCellCoords(CurrentLocation);

                for (const FIntPoint& Offset : CellCheckOffsets)
                {
                    // GetCellData returns const TArray<FMinimalAgentSpatialData>*
                    if (const TArray<FMinimalAgentSpatialData>* CellEntityDataList = GridFragment.GetCellData(CurrentCellCoords + Offset))
                    {
                        for (const FMinimalAgentSpatialData& NeighborData : *CellEntityDataList)
                        {
                            if (NeighborData.Entity == CurrentEntityHandle)
                            {
                                continue;
                            }

                            // NeighborData directly contains Location and Radius
                            const FVector& NeighborLocation = NeighborData.Location;
                            const float NeighborRadius = NeighborData.Radius; // Assuming FMinimalAgentSpatialData has Radius

                            FVector DirectionToNeighbor = NeighborLocation - CurrentLocation;
                            DirectionToNeighbor.Z = 0; // Make avoidance 2D
                            const float DistanceSq = DirectionToNeighbor.SizeSquared2D(); // Use 2D distance for 2D avoidance

                            const float CombinedRadii = CurrentRadius + NeighborRadius;
                            const float RequiredSeparation = (MinSeparationDistance > KINDA_SMALL_NUMBER) ? MinSeparationDistance : CombinedRadii;
                            const float RequiredSeparationSq = FMath::Square(RequiredSeparation);

                            if (DistanceSq < RequiredSeparationSq && DistanceSq > KINDA_SMALL_NUMBER) 
                            {
                                
                                const float Distance = FMath::Sqrt(DistanceSq);
                                // Repel on the XY plane from the neighbor
                                FVector RepulsionDirection = (CurrentLocation - NeighborLocation); // Vector from neighbor to current
                                RepulsionDirection.Z = 0; // Ensure 2D
                                RepulsionDirection = RepulsionDirection.GetSafeNormal();


                                const float Overlap = RequiredSeparation - Distance;
                                float RepulsionMagnitude = RepulsionForceStrength * (Overlap / RequiredSeparation); // Proportional to normalized overlap
                                RepulsionMagnitude = FMath::Min(RepulsionMagnitude, MaxIndividualRepulsionForce);

                                AccumulatedAvoidanceForceThisFrame += RepulsionDirection * RepulsionMagnitude;
                            }
                        }
                    }
                }
                // Add the calculated avoidance force for this frame to any existing forces
                CurrentAgentForce.Value += AccumulatedAvoidanceForceThisFrame;
            }
        });
}