#include "Mass/Processors/ShepherdGroundConstraintProcessor.h" // Adjust to your path
#include "MassExecutionContext.h"
#include "MassCommonFragments.h"
#include "MassMovementFragments.h"
#include "Engine/World.h"
#include "NavigationSystem.h"        // For UNavigationSystemV1
#include "NavigationData.h"          // For ANavigationData
//#include "NavigationQueryFilter.h"   // For UNavigationQueryFilter, FSharedConstNavQueryFilter
#include "DrawDebugHelpers.h"        // Optional: For debug drawing

UShepherdGroundConstraintProcessor::UShepherdGroundConstraintProcessor()
{
    ProcessingPhase = EMassProcessingPhase::PostPhysics; // Good phase for snapping after movement
    ExecutionFlags = (int32)EProcessorExecutionFlags::Standalone;
    bRequiresGameThreadExecution = false; // Required for GetWorld() and NavigationSystem access
}

void UShepherdGroundConstraintProcessor::ConfigureQueries(const TSharedRef<FMassEntityManager>& EntityManager)
{
    EntityQuery.Initialize(EntityManager);
    EntityQuery.AddRequirement<FTransformFragment>(EMassFragmentAccess::ReadWrite);
    EntityQuery.AddRequirement<FAgentRadiusFragment>(EMassFragmentAccess::ReadOnly); // Used for XY query extent
    // Consider adding FAgentHalfHeightFragment if your agent pivots aren't at their base
    EntityQuery.AddRequirement<FMassVelocityFragment>(EMassFragmentAccess::ReadWrite);
    EntityQuery.RegisterWithProcessor(*this);
}

void UShepherdGroundConstraintProcessor::Execute(FMassEntityManager& EntityManager, FMassExecutionContext& Context)
{
    QUICK_SCOPE_CYCLE_COUNTER(STAT_MassGroundConstraintProcessor_Execute);

    UWorld* World = GetWorld();
    if (!World)
    {
        UE_LOG(LogMass, Error, TEXT("%s: Cannot execute, World is null."), *GetName());
        return;
    }

    UNavigationSystemV1* NavSys = UNavigationSystemV1::GetCurrent(World);
    if (!NavSys)
    {
        UE_LOG(LogMass, Warning, TEXT("%s: NavigationSystemV1 not found. Ground constraint will not operate."), *GetName());
        return;
    }

    // Cache UPROPERTY values to avoid repeated fetching inside the loop
    const float LocalMaxDownwardSearch = MaxDownwardSearchDistance;
    const float LocalGroundOffset = GroundOffset;
    const bool bLocalZeroVelocity = bZeroVelocityOnGrounding;
    // const float LocalAgentHalfHeight = AssumedAgentHalfHeight; // If using a fixed half-height

    // Default query filter (can be null, ProjectPointToNavigation will use its default)
    // For more specific behavior, you might want to get a filter from the agent or a config.
    FSharedConstNavQueryFilter DefaultQueryFilter; // An empty one, nav system will use default.
                                                // If you have a specific filter class:
                                                // DefaultQueryFilter = UNavigationQueryFilter::GetQueryFilter(*NavSys, nullptr, YourFilterClass);

    EntityQuery.ParallelForEachEntityChunk( Context,
        [this, World, NavSys, DefaultQueryFilter, LocalMaxDownwardSearch, LocalGroundOffset, bLocalZeroVelocity /*, LocalAgentHalfHeight*/]
        (FMassExecutionContext& Context)
        {
            const int32 NumEntities = Context.GetNumEntities();
            const TArrayView<FTransformFragment> TransformList = Context.GetMutableFragmentView<FTransformFragment>();
            const TConstArrayView<FAgentRadiusFragment> RadiusList = Context.GetFragmentView<FAgentRadiusFragment>();
            TArrayView<FMassVelocityFragment> VelocityList = Context.GetMutableFragmentView<FMassVelocityFragment>();

            for (int32 i = 0; i < NumEntities; ++i)
            {
                FTransform& CurrentEntityTransform = TransformList[i].GetMutableTransform();
                const FVector CurrentLocation = CurrentEntityTransform.GetLocation();
                const float AgentRadius = RadiusList[i].Radius;
                // If you have FAgentHalfHeightFragment:
                // const float AgentHalfHeight = HalfHeightList[i].Value;
                // Else, use a configurable value or derive from radius (less accurate)
                const float AgentFeetOffsetZ = RadiusList[i].Radius; // Or LocalAgentHalfHeight, or from a dedicated component

                // Define the query start point (e.g., at the agent's perceived feet)
                // Adjust this if your agent's pivot point is not at its base.
                FVector QueryStartLocation = CurrentLocation;
                // QueryStartLocation.Z -= AgentFeetOffsetZ; // If pivot is at center, subtract half-height

                // Define the extent of the search volume for ProjectPointToNavigation
                // Small XY extent (e.g., based on agent radius), Z extent is your search distance.
                const FVector QueryExtent(AgentRadius * 0.5f, AgentRadius * 0.5f, LocalMaxDownwardSearch);

                FNavLocation ProjectedHitLocation;

                // TODO: Add heuristic here to only query if needed (e.g., agent is airborne or moving significantly downwards)
                // For now, query every agent every frame for simplicity.
                bool bProjected = NavSys->ProjectPointToNavigation(
                    QueryStartLocation,      // Point to project
                    ProjectedHitLocation,    // Out: Result location
                    QueryExtent,             // Search extent (how far to look in Z and around XY)
                    nullptr,                 // ANavigationData* NavData (nullptr for default/any)
                    DefaultQueryFilter       // FSharedConstNavQueryFilter QueryFilter
                );
                
                if (bProjected)
                {
                    // ProjectedHitLocation.Location.Z is the Z of the navmesh surface found
                    const float TargetZ = ProjectedHitLocation.Location.Z + LocalGroundOffset;

                    // Snap to ground if below target Z (or always snap if desired)
                    // Add a small tolerance to prevent Z-fighting if already very close
                    if (CurrentLocation.Z < TargetZ + KINDA_SMALL_NUMBER)
                    {
                        FVector NewLocation = CurrentLocation;
                        NewLocation.Z = TargetZ;

                        CurrentEntityTransform.SetLocation(NewLocation);

                        if (bLocalZeroVelocity)
                        {
                            VelocityList[i].Value.Z = 0.0f;
                        }
                    }
                    // ELSE: Agent is above the navmesh + offset. Let gravity pull it down.
                    // If you wanted to snap *down* as well, you'd modify this condition.
                }
                // ELSE: No navmesh found below within the search distance. Agent is airborne.
                // Gravity processor will continue to act.
            }
        });
}