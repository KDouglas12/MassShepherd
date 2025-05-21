#include "Mass/Processors/ShepherdFlockingBehaviorProcessor.h"

#include "MassExecutionContext.h"
#include "MassMovementFragments.h" 
#include "MassCommonFragments.h"
#include "MassNavigationFragments.h"
#include "Math/UnrealMathUtility.h"
#include "Mass/Fragments/ShepherdSpatialGridFragments.h"
#include "Mass/Fragments/ShepherdSheepFragments.h"
#include "Mass/Tags/ShepherdSheepTags.h"

UShepherdFlockingBehaviorProcessor::UShepherdFlockingBehaviorProcessor()
{
    ProcessingPhase = EMassProcessingPhase::PrePhysics;
    ExecutionFlags = (int32)EProcessorExecutionFlags::Standalone;
    ExecutionOrder.ExecuteAfter.Add(TEXT("ShepherdCustomGridUpdateProcessor"));
    ExecutionOrder.ExecuteAfter.Add(TEXT("ShepherdStateDecisionProcessor"));
    ExecutionOrder.ExecuteBefore.Add(TEXT("SteerToMoveTargetProcessor"));
    bRequiresGameThreadExecution = false; // Can likely run on worker threads
}


void UShepherdFlockingBehaviorProcessor::ConfigureQueries()
{
    EntityQuery.AddRequirement<FTransformFragment>(EMassFragmentAccess::ReadOnly);
    EntityQuery.AddRequirement<FMassVelocityFragment>(EMassFragmentAccess::ReadOnly);
    EntityQuery.AddRequirement<FMassMoveTargetFragment>(EMassFragmentAccess::ReadWrite);
    EntityQuery.AddSharedRequirement<FCustomSpatialGridSharedFragment>(EMassFragmentAccess::ReadOnly);
    EntityQuery.AddConstSharedRequirement<FMassMovementParameters>(EMassFragmentPresence::All);
    EntityQuery.AddConstSharedRequirement<FFlockingParams>(EMassFragmentPresence::All);
    EntityQuery.AddTagRequirement<FIsFlockingTag>(EMassFragmentPresence::All);
    EntityQuery.AddTagRequirement<FSheepTag>(EMassFragmentPresence::All);
    EntityQuery.RegisterWithProcessor(*this);
}

void UShepherdFlockingBehaviorProcessor::Execute(FMassEntityManager& EntityManager, FMassExecutionContext& Context)
{
    QUICK_SCOPE_CYCLE_COUNTER(STAT_MassFlockingProcessor_Execute_Total); // For profiling

    // Cache parameters frequently accessed inside the loop

    static const FIntPoint Offsets[9] =
        {
        {-1,-1},{0,-1},{1,-1},
        {-1,0},{0,0},{1,0},
        {-1,1},{0,1},{1,1}
        };

    EntityQuery.ParallelForEachEntityChunk(EntityManager, Context,
        [this] // Capture Offsets
        (FMassExecutionContext& Context)
        {
            const FCustomSpatialGridSharedFragment& GridFragment = Context.GetSharedFragment<FCustomSpatialGridSharedFragment>();
            const int32 NumEntitiesInChunk = Context.GetNumEntities(); // Corrected variable name
            const TConstArrayView<FTransformFragment> TransformList = Context.GetFragmentView<FTransformFragment>();
            const TConstArrayView<FMassVelocityFragment> VelocityList = Context.GetFragmentView<FMassVelocityFragment>();
            TArrayView<FMassMoveTargetFragment> MoveTargetList = Context.GetMutableFragmentView<FMassMoveTargetFragment>();
            const FMassMovementParameters& MovementParams = Context.GetConstSharedFragment<FMassMovementParameters>();
            const FFlockingParams& FlockingParams = Context.GetConstSharedFragment<FFlockingParams>();
    
            // Cache flocking parameters locally for the parallel loop scope
            const float LocalMaxSteeringForce = FlockingParams.MaxSteeringForce;
            const float LocalSeparationWeight = FlockingParams.SeparationWeight; // Corrected: was float LocalSeparationWeight
            const float LocalAlignmentWeight = FlockingParams.AlignmentWeight;
            const float LocalCohesionWeight = FlockingParams.CohesionWeight;
            const float LocalPerceptionRadiusSq = FMath::Square(FlockingParams.PerceptionRadius);
            const float LocalPredictionTime = FlockingParams.PredictionTime;
            const float LocalSteeringForceMultiplier = FlockingParams.SteeringForceMultiplier;

            const float ActualMaxSpeed = MovementParams.MaxSpeed;
            
            for (int32 EntityIdx = 0; EntityIdx < NumEntitiesInChunk; ++EntityIdx) // Iterate using EntityIdx
            {
                const FTransform& CurrentTransform = TransformList[EntityIdx].GetTransform();
                const FVector CurrentLocation = CurrentTransform.GetLocation();
                const FMassEntityHandle CurrentEntityHandle = Context.GetEntity(EntityIdx);
                const FMassVelocityFragment& CurrentVelocityComponent = VelocityList[EntityIdx]; // Renamed for clarity
                FMassMoveTargetFragment& MoveTarget = MoveTargetList[EntityIdx];
            
                FVector SeparationSum = FVector::ZeroVector; 
                FVector AlignmentSum = FVector::ZeroVector;
                FVector CohesionSum = FVector::ZeroVector;
                int32 NeighborCount = 0;
            
                const FIntPoint CurrentCellCoords = GridFragment.CalculateCellCoords(CurrentLocation);

                for (const FIntPoint& Off : Offsets)
                {
                    // Use the new GetCellData (or whatever you named it) that returns TArray<FMinimalAgentSpatialData>*
                    if (const TArray<FMinimalAgentSpatialData>* CellEntityDataList = GridFragment.GetCellData(CurrentCellCoords + Off))
                    {
                        for (const FMinimalAgentSpatialData& NeighborData : *CellEntityDataList)
                        {
                            if (NeighborData.Entity == CurrentEntityHandle || NeighborData.CurrentAIState != ESheepState::BeingHerded)
                            {
                                continue;
                            }
                            
                            // NeighborData now directly contains Location and Velocity
                            const FVector& NeighborLocation = NeighborData.Location;
                            const FVector& NeighborVelocity = NeighborData.Velocity;
                            // const float NeighborRadius = NeighborData.Radius; // If you added Radius to FMinimalAgentSpatialData

                            const float DistSq = FVector::DistSquared(CurrentLocation, NeighborLocation);
                            
                            if (DistSq > 0.0f && DistSq < LocalPerceptionRadiusSq)
                            {
                                NeighborCount++;
                            
                                // 1. Separation
                                FVector AwayVector = CurrentLocation - NeighborLocation;
                                SeparationSum += AwayVector.GetSafeNormal();
                                // 2. Alignment
                                AlignmentSum += NeighborVelocity;
                                // 3. Cohesion
                                CohesionSum += NeighborLocation;

                                // Keep flocking 2D for now
                                SeparationSum.Z = 0.0f;
                                AlignmentSum.Z = 0.0f;
                                CohesionSum.Z = 0.0f;
                            }
                        }
                    }
                }
                
                FVector SteeringVector = FVector::ZeroVector;

                if (NeighborCount > 0)
                {
                    // Average the accumulated sums
                    FVector AverageSeparation = SeparationSum / NeighborCount; // This is already an average of normals
                    FVector AverageAlignment = AlignmentSum / NeighborCount;
                    FVector AverageCohesionPos = CohesionSum / NeighborCount;

                    // Calculate steering components
                    // Note: CurrentVelocityComponent.Value is the FVector for velocity
                    FVector AlignmentSteering = AverageAlignment - CurrentVelocityComponent.Value; 
                    FVector CohesionSteering = AverageCohesionPos - CurrentLocation;
                    // SeparationSteering is directly the AverageSeparation vector (average direction away)
                    FVector SeparationSteering = AverageSeparation; 
                
                    SteeringVector =
                        (AlignmentSteering.GetSafeNormal() * LocalAlignmentWeight) +
                        (CohesionSteering.GetSafeNormal() * LocalCohesionWeight) +
                        (SeparationSteering.GetSafeNormal() * LocalSeparationWeight);

                    SteeringVector *= LocalSteeringForceMultiplier; // Apply overall multiplier
                    SteeringVector = SteeringVector.GetClampedToMaxSize(LocalMaxSteeringForce);
                }

                if (!SteeringVector.IsNearlyZero())
                {
                    FVector DesiredVelocity = CurrentVelocityComponent.Value + SteeringVector;
                    DesiredVelocity = DesiredVelocity.GetClampedToMaxSize(ActualMaxSpeed);

                    MoveTarget.Center = CurrentLocation + DesiredVelocity * LocalPredictionTime;
                    MoveTarget.Forward = DesiredVelocity.GetSafeNormal();
                    MoveTarget.DesiredSpeed.Set(DesiredVelocity.Size());
                    MoveTarget.SlackRadius = 50.f; // Or from params
                    MoveTarget.bOffBoundaries = false;
                    MoveTarget.bSteeringFallingBehind = false;
                }
                else // Steering is zero (no neighbors or forces balanced out)
                {
                    // Stand Still or maintain current movement if no flocking influence
                    // For now, let's make them stand still if no flocking input.
                    // If you want them to continue their previous MoveTarget, you might skip this 'else'
                    // or have a different logic.
                    MoveTarget.Center = CurrentLocation;
                    MoveTarget.Forward = CurrentTransform.GetRotation().GetForwardVector(); // Maintain current orientation
                    MoveTarget.DesiredSpeed.Set(0.f);
                    MoveTarget.DistanceToGoal = 0.f;
                    MoveTarget.SlackRadius = 0.f;
                }
            } // End loop through entities in chunk
        }); // End ParallelForEachEntityChunk

}