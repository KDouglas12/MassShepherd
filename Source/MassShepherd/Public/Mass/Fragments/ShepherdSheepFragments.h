// Fill path to MassEntityTypes.h based on your project structure
#pragma once

#include "MassEntityTypes.h"
#include "ShepherdSheepFragments.generated.h"


USTRUCT()
struct MASSSHEPHERD_API FPlayerDataSharedFragment : public FMassSharedFragment
{
    GENERATED_BODY()

    FVector PlayerLocation = FVector::ZeroVector;

    bool bIsPlayerBarking = false;
    bool bIsPlayerStalking = false;
    bool bIsPlayerSprinting = false;
    bool bIsPlayerSneaking = false;
    bool bIsValid = false;
};

//TODO DELETE THIS AHHHHH
USTRUCT()
struct MASSSHEPHERD_API FSheepParams : public FMassConstSharedFragment
{
    GENERATED_BODY()

    float FleeDistance = 500.0f; // How close the player needs to be to trigger flee
    float FleeSpeed = 300.0f;    // How fast sheeps run
};


USTRUCT()
struct MASSSHEPHERD_API FFlockingParams : public FMassConstSharedFragment
{
    GENERATED_BODY()
    // NOTE: Due to a UE 5.5 PIE bug, values set via UPROPERTY in editor
    // may not persist correctly across play sessions. We patch values via GetValidated()
    // in the trait constructor only. This should be removed once the issue is resolved.
    FFlockingParams GetValidated() const
    {
        FFlockingParams Copy = *this;
        Copy.Update();
        return Copy;
    }

    void Update()
    {
        // Ensure all values are valid and consistent (optional, for safety)
        PerceptionRadius = FMath::Max(PerceptionRadius, 0.0f);
        SeparationWeight = FMath::Max(SeparationWeight, 0.0f);
        AlignmentWeight = FMath::Max(AlignmentWeight, 0.0f);
        CohesionWeight = FMath::Max(CohesionWeight, 0.0f);
        SteeringForceMultiplier = FMath::Max(SteeringForceMultiplier, 0.0f);
        MaxSteeringForce = FMath::Max(MaxSteeringForce, 0.0f);
        PredictionTime = FMath::Max(PredictionTime, 0.1f);
    }

    UPROPERTY(EditAnywhere, Category = "Flocking")
    float PerceptionRadius = 500.0f;
    UPROPERTY(EditAnywhere, Category = "Flocking")
    float SeparationWeight = 0.7f;
    UPROPERTY(EditAnywhere, Category = "Flocking")
    float AlignmentWeight = 30.0f;
    UPROPERTY(EditAnywhere, Category = "Flocking")
    float CohesionWeight = 1.5f;
    UPROPERTY(EditAnywhere, Category = "Flocking")
    float SteeringForceMultiplier = 1.0f;
    UPROPERTY(EditAnywhere, Category = "Flocking")
    float MaxSteeringForce = 500.0f;
    UPROPERTY(EditAnywhere, Category = "Flocking")
    float PredictionTime = 0.5f;
};

USTRUCT()
struct MASSSHEPHERD_API FSheepBehaviorParams : public FMassConstSharedFragment 
{
    GENERATED_BODY()

    
    UPROPERTY(EditAnywhere, Category = "Behavior") 
    float DirectThreatRadius = 100000.0f;

    UPROPERTY(EditAnywhere, Category = "Behavior") 
    float StressResetDelay = 5.0f;
    
    // We'll add more params (social radius, fear multipliers etc.) here later
};

UENUM()
enum class ESheepState : uint8
{
    Idle,
    Roaming,
    BeingHerded
    // Add Idle, Grazing later if they are sub-states of Roaming
    // or distinct top-level states.
};

USTRUCT()
struct MASSSHEPHERD_API FSheepStateFragment : public FMassFragment
{
    GENERATED_BODY()

    UPROPERTY(VisibleAnywhere, Category="State") 
    ESheepState CurrentAIState = ESheepState::Idle;
};

USTRUCT()
struct MASSSHEPHERD_API FSheepRoamingStateFragment : public FMassFragment
{
    GENERATED_BODY()

    UPROPERTY(VisibleAnywhere, Category = "Roaming State") // Visible in Mass Debugger
    FVector CurrentWanderTarget = FVector::ZeroVector;

    UPROPERTY(VisibleAnywhere, Category = "Roaming State")
    bool bHasValidWanderTarget = false;

    // Timer to decide when to pick a new wander target or switch sub-state
    UPROPERTY(VisibleAnywhere, Category = "Roaming State")
    float TimeToNextDecision = 1000.0f; 
};

USTRUCT()
struct MASSSHEPHERD_API FSheepRoamingParams : public FMassConstSharedFragment
{
    GENERATED_BODY()

    FSheepRoamingParams GetValidated() const
    {
        FSheepRoamingParams Copy = *this;
        Copy.Update();
        return Copy;
    }

    void Update()
    {
        MinWanderDistance = FMath::Max(MinWanderDistance, 100.0f);
        MaxWanderDistance = FMath::Max(MaxWanderDistance, 200.0f);
        WanderSpeed = FMath::Max(WanderSpeed, 50.0f);
        WanderTargetArrivalThreshold = FMath::Max(WanderTargetArrivalThreshold, 50.0f);
        MinDecisionTime = FMath::Max(MinDecisionTime, 1.0f);
        MaxDecisionTime = FMath::Max(MaxDecisionTime, 1.0f);
    }

    UPROPERTY(EditAnywhere, Category = "Behavior|Roaming")
    float MinWanderDistance = 500.0f;

    UPROPERTY(EditAnywhere, Category = "Behavior|Roaming")
    float MaxWanderDistance = 2000.0f;

    UPROPERTY(EditAnywhere, Category = "Behavior|Roaming")
    float WanderSpeed = 150.0f;

    UPROPERTY(EditAnywhere, Category = "Behavior|Roaming")
    float WanderTargetArrivalThreshold = 100.0f;

    UPROPERTY(EditAnywhere, Category = "Behavior|Roaming")
    float MinDecisionTime = 5.0f;

    UPROPERTY(EditAnywhere, Category = "Behavior|Roaming")
    float MaxDecisionTime = 10.0f;
};
