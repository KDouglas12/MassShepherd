// Fill out your copyright notice in the Description page of Project Settings.


#include "Mass/Processors/ShepherdDampingProcessor.h"
#include "MassExecutionContext.h"
#include "MassMovementFragments.h"
#include "MassCommonTypes.h"
#include "Mass/Fragments/ShepherdSheepFragments.h"


UShepherdDampingProcessor::UShepherdDampingProcessor() : EntityQuery(*this)
{
    ExecutionFlags = (int32)EProcessorExecutionFlags::Standalone;
    ExecutionOrder.ExecuteInGroup = UE::Mass::ProcessorGroupNames::Movement;
    ExecutionOrder.ExecuteAfter.Add(TEXT("MassApplyMovementProcessor"));
    LinearDamping = 3.f; 
}

void UShepherdDampingProcessor::ConfigureQueries(const TSharedRef<FMassEntityManager>& EntityManager)
{
    EntityQuery.Initialize(EntityManager);
    EntityQuery.AddRequirement<FMassVelocityFragment>(EMassFragmentAccess::ReadWrite);
    EntityQuery.AddRequirement<FSheepMovementFragment>(EMassFragmentAccess::ReadOnly); // For LinearDamping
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

        const TArrayView<FMassVelocityFragment> VelocityList = Context.GetMutableFragmentView<FMassVelocityFragment>();
        const int32 NumEntities = Context.GetNumEntities();

        const float DampingFactor = FMath::Exp(-LinearDamping * DeltaTime);

        for (int32 i = 0; i < NumEntities; ++i)
        {
            VelocityList[i].Value.X *= DampingFactor;
            VelocityList[i].Value.Y *= DampingFactor;

            // Optional: If velocity is very small, zero it out to prevent tiny drifts
            if (VelocityList[i].Value.SizeSquared() < FMath::Square(0.01f)) // Threshold, make it a param if needed
            {
                VelocityList[i].Value = FVector::ZeroVector;
            }
        }
    });
}