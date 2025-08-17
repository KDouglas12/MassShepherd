#include "Mass/Processors/ShepherdGroundConstraintProcessor.h" // Adjust to your path
#include "MassExecutionContext.h"
#include "MassCommonFragments.h"
#include "MassMovementFragments.h"
#include "Engine/World.h"
#include "NavigationSystem.h"        // For UNavigationSystemV1
#include "NavigationData.h"          // For ANavigationData
//#include "NavigationQueryFilter.h"   // For UNavigationQueryFilter, FSharedConstNavQueryFilter
#include "DrawDebugHelpers.h"        // Optional: For debug drawing
#include "Mass/Tags/ShepherdSheepTags.h"

UShepherdGroundConstraintProcessor::UShepherdGroundConstraintProcessor()
{
    ProcessingPhase = EMassProcessingPhase::PostPhysics; // Good phase for snapping after movement
    ExecutionFlags = (int32)EProcessorExecutionFlags::Standalone;
    bRequiresGameThreadExecution = true; 
}

void UShepherdGroundConstraintProcessor::ConfigureQueries(const TSharedRef<FMassEntityManager>& EntityManager)
{
    EntityQuery.Initialize(EntityManager);
    EntityQuery.AddRequirement<FTransformFragment>(EMassFragmentAccess::ReadWrite);
    EntityQuery.AddRequirement<FAgentRadiusFragment>(EMassFragmentAccess::ReadOnly);
    EntityQuery.AddRequirement<FMassVelocityFragment>(EMassFragmentAccess::ReadWrite);
    EntityQuery.AddRequirement<FMassForceFragment>(EMassFragmentAccess::ReadWrite);
    EntityQuery.AddRequirement<FMassDesiredMovementFragment>(EMassFragmentAccess::ReadWrite);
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
    const float LocalMaxDownwardSearch = MaxDownwardSearchDistance;
    const float LocalGroundOffset = GroundOffset;

    FSharedConstNavQueryFilter DefaultQueryFilter; 

    EntityQuery.ForEachEntityChunk( Context,
        [this, World, NavSys, DefaultQueryFilter, LocalMaxDownwardSearch, LocalGroundOffset]
        (FMassExecutionContext& Context)
        {
            const int32 NumEntities = Context.GetNumEntities();
            const TArrayView<FTransformFragment> TransformList = Context.GetMutableFragmentView<FTransformFragment>();
            const TConstArrayView<FAgentRadiusFragment> RadiusList = Context.GetFragmentView<FAgentRadiusFragment>();
            const TArrayView<FMassVelocityFragment> VelocityList = Context.GetMutableFragmentView<FMassVelocityFragment>();
            const TArrayView<FMassDesiredMovementFragment> DesiredMovementList = Context.GetMutableFragmentView<FMassDesiredMovementFragment>();

            for (int32 i = 0; i < NumEntities; ++i)
            {
                FTransform& CurrentEntityTransform = TransformList[i].GetMutableTransform();
                const FVector CurrentLocation = CurrentEntityTransform.GetLocation();
                const float AgentRadius = RadiusList[i].Radius;
                FVector QueryStartLocation = CurrentLocation;
                
                const FVector QueryExtent(AgentRadius * 0.5f, AgentRadius * 0.5f, LocalMaxDownwardSearch);

                FNavLocation ProjectedHitLocation;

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


                    // Add a small tolerance to prevent Z-fighting if already very close
                    if (CurrentLocation.Z < TargetZ + KINDA_SMALL_NUMBER)
                    {
                        
                        FVector NewLocation = CurrentLocation;
                        NewLocation.Z = TargetZ;

                        CurrentEntityTransform.SetLocation(NewLocation);
                        VelocityList[i].Value.Z = 0.0f;
                        DesiredMovementList[i].DesiredVelocity.Z = 0.0f;
                        Context.Defer().AddTag<FIsGroundedTag>(Context.GetEntity(i));
                    }
                    
                }
                else
                {
                    Context.Defer().RemoveTag<FIsGroundedTag>(Context.GetEntity(i));
                }
            }
        });
}