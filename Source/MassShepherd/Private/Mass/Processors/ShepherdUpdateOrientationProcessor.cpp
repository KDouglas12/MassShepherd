#include "Mass/Processors/ShepherdUpdateOrientationProcessor.h" // Adjust to your path
#include "MassExecutionContext.h"
#include "MassCommonFragments.h"   // For FTransformFragment
#include "MassMovementFragments.h" // For FMassVelocityFragment
#include "Math/RotationMatrix.h"   // For FRotationMatrix

UShepherdUpdateOrientationProcessor::UShepherdUpdateOrientationProcessor()
{
    ExecutionFlags = (int32)EProcessorExecutionFlags::All;
    // This should run after velocity has been calculated/applied for the frame,
    // but before visualization. PrePhysics is a good phase.
    ProcessingPhase = EMassProcessingPhase::PrePhysics;

    // Ensure it runs after any processors that modify velocity or move target.
    // Running it in the Movement group, or after it, is usually safe.
    ExecutionOrder.ExecuteInGroup = UE::Mass::ProcessorGroupNames::Movement; // Good general place
    ExecutionOrder.ExecuteAfter.Add(TEXT("MassForceIntegrationProcessor")); // After forces become velocity
    ExecutionOrder.ExecuteAfter.Add(TEXT("ShepherdFleeProcessor")); // If Flee directly sets velocity
    // It implicitly runs before the visualization processors which are usually later or in their own phase.
    bRequiresGameThreadExecution = false; // Safe for worker threads
}

void UShepherdUpdateOrientationProcessor::ConfigureQueries()
{
    EntityQuery.AddRequirement<FTransformFragment>(EMassFragmentAccess::ReadWrite);
    EntityQuery.AddRequirement<FMassVelocityFragment>(EMassFragmentAccess::ReadOnly);
    // Optional: You could add a tag requirement if you only want specific entities to orient this way
    // EntityQuery.AddTagRequirement<FOrientToMovementTag>(EMassFragmentPresence::All);
    EntityQuery.RegisterWithProcessor(*this);
}

void UShepherdUpdateOrientationProcessor::Execute(FMassEntityManager& EntityManager, FMassExecutionContext& Context)
{
    QUICK_SCOPE_CYCLE_COUNTER(STAT_MassUpdateOrientationProcessor_Execute);

    EntityQuery.ForEachEntityChunk(EntityManager, Context,
        [](FMassExecutionContext& Context)
        {
            const TArrayView<FTransformFragment> TransformList = Context.GetMutableFragmentView<FTransformFragment>();
            const TConstArrayView<FMassVelocityFragment> VelocityList = Context.GetFragmentView<FMassVelocityFragment>();
            const int32 NumEntities = Context.GetNumEntities();

            for (int32 i = 0; i < NumEntities; ++i)
            {
                FTransform& CurrentEntityTransform = TransformList[i].GetMutableTransform();
                const FVector& CurrentVelocity = VelocityList[i].Value;

                // Only update rotation if there's significant movement
                // and the velocity vector is not zero (to avoid issues with GetSafeNormal/NaNs in rotation)
                if (CurrentVelocity.SizeSquared() > KINDA_SMALL_NUMBER)
                {
                    // Create a rotation from the velocity vector.
                    // This makes the mesh's X-axis point in the direction of velocity.
                    FVector ForwardDirection = CurrentVelocity;

                    // If you want entities to always stay upright (not pitch or roll with Z velocity):
                    ForwardDirection.Z = 0.0f;
                    if (ForwardDirection.SizeSquared() < KINDA_SMALL_NUMBER) // If velocity was purely vertical
                    {
                        // Keep current orientation if 2D projection is zero (e.g. moving straight up/down)
                        // Or, you could use the previous X forward vector:
                        // ForwardDirection = CurrentEntityTransform.GetRotation().GetForwardVector();
                        // ForwardDirection.Z = 0.0f; // Ensure it's flat again
                        // if (ForwardDirection.SizeSquared() < KINDA_SMALL_NUMBER) continue; // Still no valid direction
                        continue; // Skip rotation update if velocity is purely vertical or zero after flattening
                    }
                    
                    ForwardDirection = ForwardDirection.GetSafeNormal();
                    CurrentEntityTransform.SetRotation(FRotationMatrix::MakeFromX(ForwardDirection).ToQuat());
                }
                // Else: If velocity is zero, the entity keeps its last orientation.
            }
        });
}