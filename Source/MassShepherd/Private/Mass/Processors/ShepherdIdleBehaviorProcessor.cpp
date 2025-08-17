      
#include "Mass/Processors/ShepherdIdleBehaviorProcessor.h"
#include "MassExecutionContext.h"
#include "MassCommonFragments.h"   
#include "MassMovementFragments.h"
#include "MassNavigationFragments.h"
#include "Mass/Tags/ShepherdSheepTags.h" 
#include "Engine/World.h"


UShepherdIdleBehaviorProcessor::UShepherdIdleBehaviorProcessor()
{
    ExecutionFlags = (int32)EProcessorExecutionFlags::Standalone;
    ProcessingPhase = EMassProcessingPhase::PrePhysics; // Operates on MoveTarget
    ExecutionOrder.ExecuteInGroup = UE::Mass::ProcessorGroupNames::Behavior;
    
    ExecutionOrder.ExecuteAfter.Add(TEXT("ShepherdStateTransitionProcessor"));
    ExecutionOrder.ExecuteBefore.Add(TEXT("MassSteerToMoveTargetProcessor"));
    
    bRequiresGameThreadExecution = false; 
}

void UShepherdIdleBehaviorProcessor::ConfigureQueries(const TSharedRef<FMassEntityManager>& EntityManager)
{
    EntityQuery.Initialize(EntityManager);
    EntityQuery.AddTagRequirement<FSheepTag>(EMassFragmentPresence::All);
    EntityQuery.AddTagRequirement<FIsIdleTag>(EMassFragmentPresence::All); // Only process Idle sheep
    EntityQuery.AddRequirement<FMassVelocityFragment>(EMassFragmentAccess::ReadWrite); // For current velocity
    EntityQuery.AddRequirement<FMassForceFragment>(EMassFragmentAccess::ReadWrite);   // For current force

    EntityQuery.AddRequirement<FTransformFragment>(EMassFragmentAccess::ReadOnly);       // For current location
    EntityQuery.AddRequirement<FMassMoveTargetFragment>(EMassFragmentAccess::ReadWrite); // To ensure it's set to Stand

    EntityQuery.RegisterWithProcessor(*this);
}

void UShepherdIdleBehaviorProcessor::Execute(FMassEntityManager& EntityManager, FMassExecutionContext& Context)
{
    QUICK_SCOPE_CYCLE_COUNTER(STAT_ShepherdIdleBehaviorProcessor_Execute);

    EntityQuery.ForEachEntityChunk(Context,
        [](FMassExecutionContext& ChunkContext)
        {
            const TConstArrayView<FTransformFragment> TransformList = ChunkContext.GetFragmentView<FTransformFragment>();
            TArrayView<FMassMoveTargetFragment> MoveTargetList = ChunkContext.GetMutableFragmentView<FMassMoveTargetFragment>();
            TArrayView<FMassVelocityFragment> VelocityList = ChunkContext.GetMutableFragmentView<FMassVelocityFragment>();
            
            UWorld* World = ChunkContext.GetWorld(); // Get World for CreateNewAction

            const int32 NumEntities = ChunkContext.GetNumEntities();

            if (!World) // Should not happen in normal simulation but good practice
            {
                 UE_LOG(LogMass, Error, TEXT("ShepherdIdleBehaviorProcessor: World is null in ChunkContext!"));
                return;
            }

            for (int32 i = 0; i < NumEntities; ++i)
            {
                FMassMoveTargetFragment& MoveTarget = MoveTargetList[i];
                const FTransform& CurrentTransform = TransformList[i].GetTransform();
                const FVector CurrentLocation = CurrentTransform.GetLocation();

                MoveTarget.CreateNewAction(EMassMovementAction::Stand, *World);
                MoveTarget.Center = CurrentLocation;
                MoveTarget.Forward = CurrentTransform.GetRotation().GetForwardVector(); // Maintain current orientation
                MoveTarget.DesiredSpeed.Set(0.f);
                MoveTarget.DistanceToGoal = 0.f;
                MoveTarget.SlackRadius = 500.f; // No slack needed for standing still
                MoveTarget.IntentAtGoal = EMassMovementAction::Stand;
                VelocityList[i].Value.X = 0;
                VelocityList[i].Value.Y = 0;
                
            }
        });
}