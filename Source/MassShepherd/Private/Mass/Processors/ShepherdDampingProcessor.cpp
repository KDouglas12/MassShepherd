// Fill out your copyright notice in the Description page of Project Settings.


#include "Mass/Processors/ShepherdDampingProcessor.h"
#include "MassExecutionContext.h"
#include "MassMovementFragments.h"
#include "MassCommonTypes.h"
#include "Mass/Fragments/ShepherdSheepFragments.h"


UShepherdDampingProcessor::UShepherdDampingProcessor() : EntityQuery(*this)
{
    ProcessingPhase = EMassProcessingPhase::PrePhysics;
    ExecutionFlags = (int32)EProcessorExecutionFlags::Standalone;
    ExecutionOrder.ExecuteInGroup = UE::Mass::ProcessorGroupNames::Movement;
    ExecutionOrder.ExecuteAfter.Add(TEXT("MassApplyMovementProcessor"));
    LinearDamping = 3.f; 
}

void UShepherdDampingProcessor::ConfigureQueries(const TSharedRef<FMassEntityManager>& EntityManager)
{
    EntityQuery.Initialize(EntityManager);
    EntityQuery.AddRequirement<FMassDesiredMovementFragment>(EMassFragmentAccess::ReadWrite);
    EntityQuery.AddRequirement<FSheepMovementFragment>(EMassFragmentAccess::ReadOnly);
    EntityQuery.RegisterWithProcessor(*this);
}

void UShepherdDampingProcessor::Execute(FMassEntityManager& EntityManager, FMassExecutionContext& Context)
{
    const float DeltaTime = Context.GetDeltaTimeSeconds();

    EntityQuery.ForEachEntityChunk(Context, [this, DeltaTime](FMassExecutionContext& Context)
    {
        if (LinearDamping <= 0.f) 
        {
            return;
        }

        const TArrayView<FMassDesiredMovementFragment> DesiredMovementList = Context.GetMutableFragmentView<FMassDesiredMovementFragment>();
        const int32 NumEntities = Context.GetNumEntities();

        const float DampingFactor = FMath::Exp(-LinearDamping * DeltaTime);

        for (int32 i = 0; i < NumEntities; ++i)
        {
            DesiredMovementList[i].DesiredVelocity.X *= DampingFactor;
            DesiredMovementList[i].DesiredVelocity.Y *= DampingFactor;

            // Optional: If velocity is very small, zero it out to prevent tiny drifts
            if (DesiredMovementList[i].DesiredVelocity.SizeSquared() < FMath::Square(0.01f)) // Threshold, make it a param if needed
            {
                DesiredMovementList[i].DesiredVelocity.X = 0.0f;
                DesiredMovementList[i].DesiredVelocity.Y = 0.0f;
            }
        }
    });
}