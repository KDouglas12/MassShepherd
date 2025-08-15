// Fill out your copyright notice in the Description page of Project Settings.


#include "Mass/Processors/ShepherdObstacleAvoidanceProcessor.h" 
#include "MassExecutionContext.h"
#include "MassCommonFragments.h"
#include "MassMovementFragments.h"      
#include "MassNavigationTypes.h"      
#include "NavigationSystem.h"          
#include "DrawDebugHelpers.h"          
// Constructor: Initialize parameters here
UShepherdObstacleAvoidanceProcessor::UShepherdObstacleAvoidanceProcessor()
    : PredictionTime(0.25f)
    , SideFeelerOffsetMultiplier(0.8f)
    , ProjectionDeviationThreshold(30.0f)
    , AvoidanceSteeringStrength(3000.0f) 
    , FeelerProjectionVerticalExtent(100.0f)
{
    ExecutionFlags = (int32)EProcessorExecutionFlags::Standalone; 
    ProcessingPhase = EMassProcessingPhase::PrePhysics; 
    
    ExecutionOrder.ExecuteInGroup = UE::Mass::ProcessorGroupNames::Avoidance; 

    bRequiresGameThreadExecution = false;

    ProjectionDeviationThresholdSq = FMath::Square(ProjectionDeviationThreshold);
}

void UShepherdObstacleAvoidanceProcessor::ConfigureQueries(const TSharedRef<FMassEntityManager>& EntityManager)
{
    EntityQuery.Initialize(EntityManager);
    EntityQuery.AddRequirement<FTransformFragment>(EMassFragmentAccess::ReadOnly);
    EntityQuery.AddRequirement<FMassVelocityFragment>(EMassFragmentAccess::ReadOnly);
    EntityQuery.AddRequirement<FAgentRadiusFragment>(EMassFragmentAccess::ReadOnly);
    EntityQuery.AddRequirement<FMassForceFragment>(EMassFragmentAccess::ReadWrite); 
    // EntityQuery.AddConstSharedRequirement<FMassMovementParameters>(EMassFragmentPresence::All); 

    EntityQuery.RegisterWithProcessor(*this);
}

void UShepherdObstacleAvoidanceProcessor::Execute(FMassEntityManager& EntityManager, FMassExecutionContext& Context)
{
    QUICK_SCOPE_CYCLE_COUNTER(STAT_MSObstacleAvoidanceProcessor_Execute);

    UWorld* World = GetWorld();
    UNavigationSystemV1* NavSys = UNavigationSystemV1::GetCurrent(World);

    if (!World || !NavSys)
    {
        static bool bLoggedMissingNavSys = false;
        if (!bLoggedMissingNavSys)
        {
            UE_LOG(LogMass, Warning, TEXT("%s: World or NavigationSystemV1 is null. Obstacle avoidance will not run."), *GetName());
            bLoggedMissingNavSys = true;
        }
        return;
    }

    FSharedConstNavQueryFilter DefaultQueryFilter;

    EntityQuery.ParallelForEachEntityChunk(Context,
        [&, this](FMassExecutionContext& Context)
        {
            const int32 NumEntities = Context.GetNumEntities();
            const TConstArrayView<FTransformFragment> TransformList = Context.GetFragmentView<FTransformFragment>();
            const TConstArrayView<FMassVelocityFragment> VelocityList = Context.GetFragmentView<FMassVelocityFragment>();
            const TConstArrayView<FAgentRadiusFragment> RadiusList = Context.GetFragmentView<FAgentRadiusFragment>();
            TArrayView<FMassForceFragment> ForceList = Context.GetMutableFragmentView<FMassForceFragment>(); 

            for (int32 i = 0; i < NumEntities; ++i)
            {
                const FTransform& CurrentEntityTransform = TransformList[i].GetTransform();
                const FVector CurrentLocation = CurrentEntityTransform.GetLocation();
                const FVector CurrentVelocity = VelocityList[i].Value;
                const float AgentRadius = RadiusList[i].Radius;
                FMassForceFragment& AgentForce = ForceList[i]; // Get reference to current agent's force

                if (CurrentVelocity.SizeSquared() < FMath::Square(0.1f)) // Skip if not moving significantly
                {
                    continue;
                }

                FVector VelocityNormal = CurrentVelocity.GetSafeNormal();
                FVector AgentRightVector = FVector::CrossProduct(VelocityNormal, CurrentEntityTransform.GetUnitAxis(EAxis::Z)).GetSafeNormal();
                FVector BasePredictedPos = CurrentLocation + VelocityNormal * CurrentVelocity.Size() * PredictionTime;

                FVector FeelerTargets[3];
                FeelerTargets[0] = BasePredictedPos;
                FeelerTargets[1] = BasePredictedPos + AgentRightVector * AgentRadius * SideFeelerOffsetMultiplier;
                FeelerTargets[2] = BasePredictedPos - AgentRightVector * AgentRadius * SideFeelerOffsetMultiplier;

                FVector AccumulatedAvoidanceForce = FVector::ZeroVector; // Renamed from Vector to Force
                int32 ObstacleHitCount = 0;
                const FVector FeelerQueryExtent(AgentRadius * 0.25f, AgentRadius * 0.25f, FeelerProjectionVerticalExtent);

                for (int j = 0; j < 3; ++j)
                {
                    FNavLocation ProjectedFeelerLocation;
                    bool bFeelerHitNavmesh = NavSys->ProjectPointToNavigation(FeelerTargets[j], ProjectedFeelerLocation, FeelerQueryExtent, nullptr, DefaultQueryFilter);
                    bool bIsObstacleInPath = !bFeelerHitNavmesh;
                    if (bFeelerHitNavmesh && FVector::DistSquared(FeelerTargets[j], ProjectedFeelerLocation.Location) > ProjectionDeviationThresholdSq)
                    {
                        bIsObstacleInPath = true;
                    }
                    
                    #if ENABLE_DRAW_DEBUG
                    // ... debug drawing ...
                    #endif

                    if (bIsObstacleInPath)
                    {
                        ObstacleHitCount++;
                        FVector RepulsionDirection = (CurrentLocation - FeelerTargets[j]);
                        RepulsionDirection.Z = 0; // Keep repulsion primarily 2D
                        // The closer the feeler is, the stronger the repulsion contribution (simple inverse proportion)
                        float DistanceToFeeler = FMath::Max(RepulsionDirection.Size(), KINDA_SMALL_NUMBER);
                        AccumulatedAvoidanceForce += RepulsionDirection.GetSafeNormal() / DistanceToFeeler; 
                    }
                }

                if (ObstacleHitCount > 0)
                {
                    
                    AccumulatedAvoidanceForce.Normalize(); // Get the average direction
                    
                    // Apply as a force
                    FVector FinalAvoidanceForce = AccumulatedAvoidanceForce * AvoidanceSteeringStrength;
                    AgentForce.Value += FinalAvoidanceForce; // Add to existing forces
                    //AgentForce.Value.Z = 0;// Keep avoidance 2D

                    
                    #if ENABLE_DRAW_DEBUG
                    // DrawDebugDirectionalArrow(World, CurrentLocation, CurrentLocation + FinalAvoidanceForce.GetSafeNormal() * 100.f, 50.f, FColor::Magenta, false, 0.f, 0, 3.f);
                    #endif
                }
                
            }
        });
}