#include "Mass/Processors/ShepherdGridUpdateProcessor.h"

#include "MassCommonFragments.h"
#include "Mass/Fragments/ShepherdSpatialGridFragments.h"
#include "MassExecutionContext.h"
#include "MassEntityManager.h"
#include "MassMovementFragments.h"
#include "Mass/Processors/ShepherdSimpleAvoidanceProcessor.h"


UShepherdGridUpdateProcessor::UShepherdGridUpdateProcessor()
{
    ExecutionFlags = (int32)EProcessorExecutionFlags::All; 
    ProcessingPhase = EMassProcessingPhase::PrePhysics;
    ExecutionOrder.ExecuteBefore.Add(TEXT("ShepherdCustomSimpleAvoidanceProcessor"));
    ExecutionOrder.ExecuteBefore.Add(TEXT("ShepherdFleeProcessor"));
    ExecutionOrder.ExecuteBefore.Add(TEXT("ShepherdFlockingProcessor"));
    ExecutionOrder.ExecuteBefore.Add(TEXT("ShepherdGravityProcessor"));
    bRequiresGameThreadExecution = false;
}

void UShepherdGridUpdateProcessor::ConfigureQueries(const TSharedRef<FMassEntityManager>& EntityManager)
{
    EntityQuery.Initialize(EntityManager);
    EntityQuery.AddRequirement<FTransformFragment>(EMassFragmentAccess::ReadOnly);
    EntityQuery.AddRequirement<FMassVelocityFragment>(EMassFragmentAccess::ReadOnly);
    EntityQuery.AddRequirement<FAgentRadiusFragment>(EMassFragmentAccess::ReadOnly);
    EntityQuery.AddRequirement<FSheepStateFragment>(EMassFragmentAccess::ReadOnly);
    EntityQuery.AddRequirement<FSheepStressFragment>(EMassFragmentAccess::ReadOnly);
    
    EntityQuery.AddSharedRequirement<FCustomSpatialGridSharedFragment>(EMassFragmentAccess::ReadWrite);

    EntityQuery.RegisterWithProcessor(*this); 
}

void UShepherdGridUpdateProcessor::Execute(FMassEntityManager& EntityManager, FMassExecutionContext& Context)
{
    QUICK_SCOPE_CYCLE_COUNTER(STAT_CustomGridUpdateProcessor_Execute);
    FCustomSpatialGridSharedFragment& GridFragment = EntityManager.GetOrCreateSharedFragment<FCustomSpatialGridSharedFragment>().Get<FCustomSpatialGridSharedFragment>();

    // Clear the grid at the start of execution
    GridFragment.ResetGrid();
    if (GridFragment.CellSize <= 0) return; // Prevent division by zero
    
    EntityQuery.ForEachEntityChunk(Context,
    [&GridFragment](FMassExecutionContext& LocalContext) // GridFragmentRef is FCustomSpatialGridSharedFragment&
    {
        const int32 NumEntities = LocalContext.GetNumEntities();
        const TConstArrayView<FTransformFragment> TransformList = LocalContext.GetFragmentView<FTransformFragment>();
        const TConstArrayView<FMassVelocityFragment> VelocityList = LocalContext.GetFragmentView<FMassVelocityFragment>();
        const TConstArrayView<FAgentRadiusFragment> RadiusList = LocalContext.GetFragmentView<FAgentRadiusFragment>();
        const TConstArrayView<FSheepStateFragment> StateList = LocalContext.GetFragmentView<FSheepStateFragment>();
        const TConstArrayView<FSheepStressFragment> StressList = LocalContext.GetFragmentView<FSheepStressFragment>();

        for (int32 i = 0; i < NumEntities; ++i)
        {
            FMinimalAgentSpatialData Snapshot; 
            Snapshot.Entity = LocalContext.GetEntity(i);
            Snapshot.Location = TransformList[i].GetTransform().GetLocation();
            Snapshot.Velocity = VelocityList[i].Value;
            Snapshot.Radius = RadiusList[i].Radius;
            Snapshot.CurrentAIState = StateList[i].CurrentAIState;
            Snapshot.StressLevel = StressList[i].StressLevel;
            Snapshot.LastStressIncreaseTime = StressList[i].LastStressIncreaseTime;
            

            const FIntPoint CellCoords = GridFragment.CalculateCellCoords(Snapshot.Location);
            GridFragment.AddEntityDataToCell(CellCoords, Snapshot); 
        }
    });

    // Shrink cell arrays after execution'
    //TODO SHRINK

}
