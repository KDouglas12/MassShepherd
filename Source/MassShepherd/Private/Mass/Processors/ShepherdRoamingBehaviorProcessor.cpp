// Fill out your copyright notice in the Description page of Project Settings.

#include "Mass/Processors/ShepherdRoamingBehaviorProcessor.h"
#include "MassExecutionContext.h"
#include "MassCommonFragments.h"
#include "MassNavigationFragments.h"
#include "Mass/Tags/ShepherdSheepTags.h"
#include "Mass/Fragments/ShepherdSheepFragments.h"
#include "Mass/Fragments/ShepherdSpatialGridFragments.h" // For Grid access
#include "NavigationSystem.h"
#include "Engine/World.h"

UShepherdRoamingBehaviorProcessor::UShepherdRoamingBehaviorProcessor()
{
    ExecutionFlags = (int32)EProcessorExecutionFlags::Standalone;
    ProcessingPhase = EMassProcessingPhase::PrePhysics;
    ExecutionOrder.ExecuteInGroup = UE::Mass::ProcessorGroupNames::Behavior;
    // Runs after StateTransition (which adds FIsRoamingTag)
    // and before StateDecision (so StateDecision can see bIsRoamingComplete next frame)
    ExecutionOrder.ExecuteAfter.Add(TEXT("ShepherdStateTransitionProcessor"));
    ExecutionOrder.ExecuteBefore.Add(TEXT("MassSteerToMoveTargetProcessor"));

    bRequiresGameThreadExecution = true; // Kept true for UNavigationSystemV1 for now
                                         // If NavSys calls can be made non-game thread or batched, this could change.
}

void UShepherdRoamingBehaviorProcessor::ConfigureQueries(const TSharedRef<FMassEntityManager>& EntityManager)
{
    EntityQuery.Initialize(EntityManager);
    EntityQuery.AddTagRequirement<FSheepTag>(EMassFragmentPresence::All);
    EntityQuery.AddTagRequirement<FIsRoamingTag>(EMassFragmentPresence::All); // Only process Roaming sheep

    EntityQuery.AddRequirement<FTransformFragment>(EMassFragmentAccess::ReadOnly);
    EntityQuery.AddRequirement<FMassMoveTargetFragment>(EMassFragmentAccess::ReadWrite);
    EntityQuery.AddRequirement<FSheepRoamingStateFragment>(EMassFragmentAccess::ReadWrite); // For bIsRoamingComplete, wander state etc.

    EntityQuery.AddConstSharedRequirement<FSheepRoamingParams>(EMassFragmentPresence::All);
    EntityQuery.AddSharedRequirement<FCustomSpatialGridSharedFragment>(EMassFragmentAccess::ReadOnly); // For neighbor checking

    EntityQuery.RegisterWithProcessor(*this);
}

void UShepherdRoamingBehaviorProcessor::Execute(FMassEntityManager& EntityManager, FMassExecutionContext& Context)
{
    QUICK_SCOPE_CYCLE_COUNTER(STAT_ShepherdRoamingBehaviorProcessor_Execute);

    UWorld* World = GetWorld(); // bRequiresGameThreadExecution = true allows this
    if (!World) { /* UE_LOG ... */ return; }

    UNavigationSystemV1* NavSys = UNavigationSystemV1::GetCurrent(World);
    if (!NavSys) { /* UE_LOG ... */ return; }

    // Predefined offset for checking only the current cell for density.
    // If agents can be near edges, a 3x3 might be safer for density,
    // but for simplicity, "current cell" is often a starting point.
    //static const FIntPoint CurrentCellOffset(0, 0);
    // Or for 3x3 (more robust density check if agents are near cell borders):
    
    static const FIntPoint CellOffsets[] = {
        {-1, -1}, {0, -1}, {1, -1},
        {-1,  0}, {0,  0}, {1,  0},
        {-1,  1}, {0,  1}, {1,  1}
    };
    


    EntityQuery.ForEachEntityChunk(Context,
        [this, NavSys, World] // Capture necessary items
        (FMassExecutionContext& ChunkContext)
        {
            const FSheepRoamingParams& RoamingParams = ChunkContext.GetConstSharedFragment<FSheepRoamingParams>();
            const FCustomSpatialGridSharedFragment& Grid = ChunkContext.GetSharedFragment<FCustomSpatialGridSharedFragment>();
            const float DeltaTime = ChunkContext.GetDeltaTimeSeconds();

            const float DensityCheckRadiusSq = FMath::Square(RoamingParams.DensityCheckRadius);
            const int32 MaxNeighborsBeforeDispersion = RoamingParams.MaxNeighborsForDispersion; // Renamed for clarity
            const float MinDispersionWanderDist = RoamingParams.MinDispersionWanderDistance;
            const float MaxDispersionWanderDist = RoamingParams.MaxDispersionWanderDistance;
            const float WanderSpeed = RoamingParams.WanderSpeed;
            const float ArrivalThreshold = RoamingParams.WanderTargetArrivalThreshold;
            const float ArrivalThresholdSq = FMath::Square(ArrivalThreshold);
            FSharedConstNavQueryFilter NavFilter;

            const TConstArrayView<FTransformFragment> TransformList = ChunkContext.GetFragmentView<FTransformFragment>();
            TArrayView<FMassMoveTargetFragment> MoveTargetList = ChunkContext.GetMutableFragmentView<FMassMoveTargetFragment>();
            TArrayView<FSheepRoamingStateFragment> RoamingStateList = ChunkContext.GetMutableFragmentView<FSheepRoamingStateFragment>();
            const int32 NumEntities = ChunkContext.GetNumEntities();

            for (int32 i = 0; i < NumEntities; ++i)
            {
                FMassMoveTargetFragment& MoveTarget = MoveTargetList[i];
                FSheepRoamingStateFragment& RoamState = RoamingStateList[i];
                const FTransform& CurrentTransform = TransformList[i].GetTransform();
                const FVector CurrentLocation = CurrentTransform.GetLocation();
                const FMassEntityHandle Entity = ChunkContext.GetEntity(i);

                // If roaming is already marked complete, ensure it's standing and skip.
                if (RoamState.bIsRoamingComplete)
                {
                    if (MoveTarget.GetCurrentAction() != EMassMovementAction::Stand && World)
                    {
                        MoveTarget.CreateNewAction(EMassMovementAction::Stand, *World);
                        MoveTarget.Center = CurrentLocation;
                        MoveTarget.Forward = CurrentTransform.GetRotation().GetForwardVector();
                        MoveTarget.DesiredSpeed.Set(0.f);
                    }
                    continue;
                }

                // Timer for picking new wander sub-targets (still useful for pacing wander attempts)
                RoamState.TimeToNextDecision -= DeltaTime;

                bool bNeedsNewTargetDecision = (RoamState.TimeToNextDecision <= 0.0f) || !RoamState.bHasValidWanderTarget;

                // Check for arrival at current wander target
                if (RoamState.bHasValidWanderTarget && MoveTarget.GetCurrentAction() == EMassMovementAction::Move)
                {
                    if (FVector::DistSquared(CurrentLocation, RoamState.CurrentWanderTarget) < ArrivalThresholdSq)
                    {
                        bNeedsNewTargetDecision = true; // Arrived, so need a new decision (check density again or new target)
                        RoamState.bHasValidWanderTarget = false;
                        if (MoveTarget.GetCurrentAction() != EMassMovementAction::Stand && World)
                        {
                             MoveTarget.CreateNewAction(EMassMovementAction::Stand, *World);
                        }
                        MoveTarget.DesiredSpeed.Set(0.f);
                        // UE_LOG(LogMass, Verbose, TEXT("Entity %s Roaming: Arrived at %s. Standing. Will re-evaluate density/next move."), *Entity.DebugGetDescription(), *RoamState.CurrentWanderTarget.ToString());
                    }
                }

                if (bNeedsNewTargetDecision)
                {
                    RoamState.TimeToNextDecision = FMath::RandRange(RoamingParams.MinDecisionTime, RoamingParams.MaxDecisionTime);
                    RoamState.bHasValidWanderTarget = false; 

                    // --- Density Check ---
                    int32 CloseNeighborCount = 0;
                    const FIntPoint CurrentSheepCellCoords = Grid.CalculateCellCoords(CurrentLocation);

                    for (FIntPoint CurrentCellOffset : CellOffsets)
                    {
                        FIntPoint TargetCellCoords = CurrentSheepCellCoords + CurrentCellOffset; // Only current cell
                        if (const TArray<FMinimalAgentSpatialData>* CellDataArray = Grid.GetCellData(TargetCellCoords))
                        {
                            for (const FMinimalAgentSpatialData& NeighborData : *CellDataArray)
                            {
                                if (NeighborData.Entity == Entity) continue;
                                if (FVector::DistSquared(CurrentLocation, NeighborData.Location) < DensityCheckRadiusSq)
                                {
                                    CloseNeighborCount++;
                                }
                            }
                        }
                    }
                     // UE_LOG(LogMass, Log, TEXT("Entity %s Roaming: Density Check - Neighbors: %d, MaxAllowed: %d"), *Entity.DebugGetDescription(), CloseNeighborCount, MaxNeighborsBeforeDispersion);


                    if (CloseNeighborCount > MaxNeighborsBeforeDispersion)
                    {
                        // Too crowded, find a point to roam to
                        FNavLocation RandomReachablePoint;
                        const float SearchRadius = FMath::RandRange(MinDispersionWanderDist, MaxDispersionWanderDist);

                        if (NavSys->GetRandomReachablePointInRadius(CurrentLocation, SearchRadius, RandomReachablePoint, nullptr, NavFilter))
                        {
                            RoamState.CurrentWanderTarget = RandomReachablePoint.Location;
                            RoamState.bHasValidWanderTarget = true;
                            RoamState.bIsRoamingComplete = false; // Explicitly ensure not complete if we are moving

                            if (MoveTarget.GetCurrentAction() != EMassMovementAction::Move && World)
                            {
                                MoveTarget.CreateNewAction(EMassMovementAction::Move, *World);
                            }
                            MoveTarget.Center = RoamState.CurrentWanderTarget;
                            FVector DirectionToTarget = (RoamState.CurrentWanderTarget - CurrentLocation);
                            MoveTarget.DistanceToGoal = DirectionToTarget.Size();
                            MoveTarget.Forward = (MoveTarget.DistanceToGoal > KINDA_SMALL_NUMBER) ? DirectionToTarget.GetSafeNormal() : CurrentTransform.GetRotation().GetForwardVector();
                            MoveTarget.DesiredSpeed.Set(WanderSpeed);
                            MoveTarget.SlackRadius = ArrivalThreshold;
                            MoveTarget.IntentAtGoal = EMassMovementAction::Stand;
                            // UE_LOG(LogMass, Verbose, TEXT("Entity %s Roaming: Too crowded. Wandering to %s."), *Entity.DebugGetDescription(), *MoveTarget.Center.ToString());
                        }
                        else
                        {
                            // Failed to find dispersion point, just stand still for this decision cycle
                            // bIsRoamingComplete remains false, will try again after TimeToNextDecision
                            if (MoveTarget.GetCurrentAction() != EMassMovementAction::Stand && World)
                            {
                                MoveTarget.CreateNewAction(EMassMovementAction::Stand, *World);
                            }
                            MoveTarget.Center = CurrentLocation;
                            MoveTarget.Forward = CurrentTransform.GetRotation().GetForwardVector();
                            MoveTarget.DesiredSpeed.Set(0.f);
                             // UE_LOG(LogMass, Warning, TEXT("Entity %s Roaming: Too crowded, but failed to find dispersion point. Standing."), *Entity.DebugGetDescription());
                        }
                    }
                    else
                    {
                        // Not too crowded, roaming for dispersion is considered complete.
                        RoamState.bIsRoamingComplete = true;
                        if (MoveTarget.GetCurrentAction() != EMassMovementAction::Stand && World)
                        {
                            MoveTarget.CreateNewAction(EMassMovementAction::Stand, *World);
                        }
                        MoveTarget.Center = CurrentLocation;
                        MoveTarget.Forward = CurrentTransform.GetRotation().GetForwardVector();
                        MoveTarget.DesiredSpeed.Set(0.f);
                        // UE_LOG(LogMass, Verbose, TEXT("Entity %s Roaming: Density OK. Setting bIsRoamingComplete."), *Entity.DebugGetDescription());
                    }
                }
                // Else (not time for new target decision and has a valid target OR already completed roaming):
                // Continue towards current target or stand still if already completed.
                // The SteerToMoveTargetProcessor will handle the movement based on MoveTarget.
            }
        });
}