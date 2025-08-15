#include "Mass/Processors/ShepherdUpdateOrientationProcessor.h" // Adjust to your path
#include "MassExecutionContext.h"
#include "MassCommonFragments.h"   // For FTransformFragment
#include "MassMovementFragments.h" // For FMassVelocityFragment
#include "Math/RotationMatrix.h"   // For FRotationMatrix

UShepherdUpdateOrientationProcessor::UShepherdUpdateOrientationProcessor()
{
    ExecutionFlags = (int32)EProcessorExecutionFlags::All;
    ProcessingPhase = EMassProcessingPhase::PrePhysics;

    ExecutionOrder.ExecuteInGroup = UE::Mass::ProcessorGroupNames::Movement;
    ExecutionOrder.ExecuteAfter.Add(TEXT("MassForceIntegrationProcessor"));
    ExecutionOrder.ExecuteAfter.Add(TEXT("ShepherdFleeProcessor"));
    bRequiresGameThreadExecution = false;
}

void UShepherdUpdateOrientationProcessor::InitializeInternal(UObject& Owner, const TSharedRef<FMassEntityManager>& Manager)
{
    Super::InitializeInternal(Owner, Manager);
}

void UShepherdUpdateOrientationProcessor::ConfigureQueries(const TSharedRef<FMassEntityManager>& EntityManager)
{
    EntityQuery.Initialize(EntityManager);
    EntityQuery.AddRequirement<FTransformFragment>(EMassFragmentAccess::ReadWrite);
    EntityQuery.AddRequirement<FMassVelocityFragment>(EMassFragmentAccess::ReadOnly);
    EntityQuery.RegisterWithProcessor(*this);
}

void UShepherdUpdateOrientationProcessor::Execute(FMassEntityManager& EntityManager, FMassExecutionContext& Context)
{
    QUICK_SCOPE_CYCLE_COUNTER(STAT_MassUpdateOrientationProcessor_Execute);

    EntityQuery.ForEachEntityChunk(Context,
        [](FMassExecutionContext& Context)
        {
            const TArrayView<FTransformFragment> TransformList = Context.GetMutableFragmentView<FTransformFragment>();
            const TConstArrayView<FMassVelocityFragment> VelocityList = Context.GetFragmentView<FMassVelocityFragment>();
            const int32 NumEntities = Context.GetNumEntities();

            for (int32 i = 0; i < NumEntities; ++i)
            {
                FTransform& CurrentEntityTransform = TransformList[i].GetMutableTransform();
                const FVector& CurrentVelocity = VelocityList[i].Value;
                
                if (CurrentVelocity.SizeSquared() > KINDA_SMALL_NUMBER)
                {
                    FVector ForwardDirection = CurrentVelocity;

                    ForwardDirection.Z = 0.0f;
                    if (ForwardDirection.SizeSquared() < KINDA_SMALL_NUMBER) 
                    {
                        continue;
                    }
                    
                    ForwardDirection = ForwardDirection.GetSafeNormal();
                    CurrentEntityTransform.SetRotation(FRotationMatrix::MakeFromX(ForwardDirection).ToQuat());
                }
                // Else: If velocity is zero, the entity keeps its last orientation.
            }
        });
}