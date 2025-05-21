// Fill out your copyright notice in the Description page of Project Settings.


#include "Mass/Processors/ShepherdRoamingBehaviorProcessor.h"
#include "MassExecutionContext.h"
#include "MassCommonFragments.h"    // For FTransformFragment
#include "MassMovementFragments.h"  // For FMassMoveTargetFragment
#include "MassNavigationFragments.h"
#include "Mass/Tags/ShepherdSheepTags.h"    // For FIsRoamingTag
#include "Mass/Fragments/ShepherdSheepFragments.h" // For FSheepRoamingStateFragment, FSheepBehaviorParams
#include "NavigationSystem.h"       // For UNavigationSystemV1 and FNavLocation
#include "Engine/World.h"

UShepherdRoamingBehaviorProcessor::UShepherdRoamingBehaviorProcessor()
{
    ExecutionFlags = (int32)EProcessorExecutionFlags::Standalone;
    ProcessingPhase = EMassProcessingPhase::PrePhysics;
    ExecutionOrder.ExecuteAfter.Add(TEXT("ShepherdStateDecisionProcessor"));
    ExecutionOrder.ExecuteBefore.Add(TEXT("SteerToMoveTargetProcessor"));
    bRequiresGameThreadExecution = false; // For UNavigationSystemV1
}

void UShepherdRoamingBehaviorProcessor::ConfigureQueries()
{
    EntityQuery.AddTagRequirement<FSheepTag>(EMassFragmentPresence::All);
    EntityQuery.AddTagRequirement<FIsRoamingTag>(EMassFragmentPresence::All);

    EntityQuery.AddRequirement<FTransformFragment>(EMassFragmentAccess::ReadOnly);
    EntityQuery.AddRequirement<FMassMoveTargetFragment>(EMassFragmentAccess::ReadWrite);
    EntityQuery.AddRequirement<FSheepRoamingStateFragment>(EMassFragmentAccess::ReadWrite);

    EntityQuery.AddConstSharedRequirement<FSheepRoamingParams>(EMassFragmentPresence::All);

    EntityQuery.RegisterWithProcessor(*this);
}

void UShepherdRoamingBehaviorProcessor::Execute(FMassEntityManager& EntityManager, FMassExecutionContext& Context)
{
    QUICK_SCOPE_CYCLE_COUNTER(STAT_ShepherdRoamingBehaviorProcessor_Execute);
    
    UWorld* World = GetWorld();
    if (!World)
    {
        UE_LOG(LogMass, Error, TEXT("%s: World is null."), *GetName());
        return;
    }

    UNavigationSystemV1* NavSys = UNavigationSystemV1::GetCurrent(World);
    if (!NavSys)
    {
        static bool bLoggedMissingNavSys = false;
        if (!bLoggedMissingNavSys)
        {
            UE_LOG(LogMass, Warning, TEXT("%s: NavigationSystemV1 not found. Roaming will not operate."), *GetName());
            bLoggedMissingNavSys = true;
        }
        return;
    }

    EntityQuery.ForEachEntityChunk(EntityManager, Context,
        [this, NavSys, World] // Capture 'this' to access GetWorld() if needed by lambda, or pass World directly
                               // NavSys is captured from the outer scope.
        (FMassExecutionContext& ChunkContext)
        {
            // GET SHARED FRAGMENTS AND DELTA TIME INSIDE THE LAMBDA, using ChunkContext
            const FSheepRoamingParams& RoamingParams = ChunkContext.GetConstSharedFragment<FSheepRoamingParams>();
            const float DeltaTime = ChunkContext.GetDeltaTimeSeconds();

            // Cache derived parameters from RoamingParams for this chunk execution
            const float MinWanderSearchRadius = RoamingParams.MinWanderDistance;
            const float MaxWanderSearchRadius = RoamingParams.MaxWanderDistance;
            const float WanderSpeed = RoamingParams.WanderSpeed;
            const float ArrivalThreshold = RoamingParams.WanderTargetArrivalThreshold;
            const float ArrivalThresholdSq = FMath::Square(ArrivalThreshold);
            FSharedConstNavQueryFilter NavFilter; // Can be default initialized here or outside if truly const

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

                RoamState.TimeToNextDecision -= DeltaTime;

                bool bNeedsNewTargetDecision = (RoamState.TimeToNextDecision <= 0.0f) || !RoamState.bHasValidWanderTarget;

                if (RoamState.bHasValidWanderTarget && MoveTarget.GetCurrentAction() == EMassMovementAction::Move)
                {
                    if (FVector::DistSquared(CurrentLocation, RoamState.CurrentWanderTarget) < ArrivalThresholdSq)
                    {
                        bNeedsNewTargetDecision = true;
                        RoamState.bHasValidWanderTarget = false;
                        if (MoveTarget.GetCurrentAction() != EMassMovementAction::Stand)
                        {
                             MoveTarget.CreateNewAction(EMassMovementAction::Stand, *World); // World captured
                        }
                        MoveTarget.DesiredSpeed.Set(0.f);
                    }
                }

                if (bNeedsNewTargetDecision)
                {
                    RoamState.TimeToNextDecision = FMath::RandRange(RoamingParams.MinDecisionTime, RoamingParams.MaxDecisionTime);
                    RoamState.bHasValidWanderTarget = false;

                    FNavLocation RandomReachablePoint;
                    const float SearchRadius = (MaxWanderSearchRadius > MinWanderSearchRadius) ?
                                               FMath::RandRange(MinWanderSearchRadius, MaxWanderSearchRadius) : MaxWanderSearchRadius;

                    if (NavSys->GetRandomReachablePointInRadius(CurrentLocation, SearchRadius, RandomReachablePoint, nullptr, NavFilter))
                    {
                        RoamState.CurrentWanderTarget = RandomReachablePoint.Location;
                        RoamState.bHasValidWanderTarget = true;

                        if (MoveTarget.GetCurrentAction() != EMassMovementAction::Move)
                        {
                            MoveTarget.CreateNewAction(EMassMovementAction::Move, *World); // World captured
                        }
                        MoveTarget.Center = RoamState.CurrentWanderTarget;
                        FVector DirectionToTarget = (RoamState.CurrentWanderTarget - CurrentLocation);
                        MoveTarget.DistanceToGoal = DirectionToTarget.Size();

                        if (MoveTarget.DistanceToGoal > KINDA_SMALL_NUMBER)
                        {
                            MoveTarget.Forward = DirectionToTarget / MoveTarget.DistanceToGoal;
                        }
                        else
                        {
                            MoveTarget.Forward = CurrentTransform.GetRotation().GetForwardVector();
                            RoamState.bHasValidWanderTarget = false;
                            if (MoveTarget.GetCurrentAction() != EMassMovementAction::Stand)
                            {
                                MoveTarget.CreateNewAction(EMassMovementAction::Stand, *World); // World captured
                            }
                        }
                        
                        MoveTarget.DesiredSpeed.Set(WanderSpeed);
                        MoveTarget.SlackRadius = ArrivalThreshold;
                        MoveTarget.IntentAtGoal = EMassMovementAction::Stand;
                        MoveTarget.bOffBoundaries = false;
                        MoveTarget.bSteeringFallingBehind = false;
                    }
                    else
                    {
                        RoamState.bHasValidWanderTarget = false;
                        if (MoveTarget.GetCurrentAction() != EMassMovementAction::Stand)
                        {
                            MoveTarget.CreateNewAction(EMassMovementAction::Stand, *World); // World captured
                        }
                        MoveTarget.Center = CurrentLocation;
                        MoveTarget.Forward = CurrentTransform.GetRotation().GetForwardVector();
                        MoveTarget.DesiredSpeed.Set(0.f);
                        MoveTarget.DistanceToGoal = 0.f;
                        MoveTarget.SlackRadius = 0.f;
                    }
                }
            }
        });
}