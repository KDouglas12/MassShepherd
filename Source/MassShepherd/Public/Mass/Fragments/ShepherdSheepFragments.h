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

//TODO DELETE THIS AHHHHH FIND A BETTER WAY AHHH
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
    float PerceptionRadius = 600.0f;
    UPROPERTY(EditAnywhere, Category = "Flocking")
    float SeparationWeight = 0.8f;
    UPROPERTY(EditAnywhere, Category = "Flocking")
    float AlignmentWeight = 30.0f;
    UPROPERTY(EditAnywhere, Category = "Flocking")
    float CohesionWeight = 3.f;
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

    //These Params are for controlling AI State transitions for the sheep.


    UPROPERTY(EditAnywhere, Category = "Behavior") 
    float DirectThreatRadius = 1000.0f;
    UPROPERTY(EditAnywhere, Category = "Behavior")
    float SocialStressPropagationRadius = 1000.0f;
    UPROPERTY(EditAnywhere, Category = "Behavior") 
    float StressResetDelay = 5.0f;

    float StressThresholdForFlocking = 0.5f;
    float StressThresholdForExitFlocking = 0.2f;
    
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

    UPROPERTY(VisibleAnywhere, Category="State")
    ESheepState DesiredAIState = ESheepState::Idle;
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

    bool bIsRoamingComplete = false;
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
        MinDispersionWanderDistance = FMath::Max(MinDispersionWanderDistance, 100.0f);
        MaxDispersionWanderDistance = FMath::Max(MaxDispersionWanderDistance, 200.0f);
        WanderSpeed = FMath::Max(WanderSpeed, 50.0f);
        WanderTargetArrivalThreshold = FMath::Max(WanderTargetArrivalThreshold, 50.0f);
        MinDecisionTime = FMath::Max(MinDecisionTime, 1.0f);
        MaxDecisionTime = FMath::Max(MaxDecisionTime, 1.0f);
        MaxNeighborsForDispersion = FMath::Max(MaxNeighborsForDispersion, 1);
        DensityCheckRadius = FMath::Max(DensityCheckRadius, 1.0f);
    }

    UPROPERTY(EditAnywhere, Category = "Behavior|Roaming")
    float MinDispersionWanderDistance = 500.0f;

    UPROPERTY(EditAnywhere, Category = "Behavior|Roaming")
    float MaxDispersionWanderDistance = 2000.0f;

    UPROPERTY(EditAnywhere, Category = "Behavior|Roaming")
    float WanderSpeed = 150.0f;

    UPROPERTY(EditAnywhere, Category = "Behavior|Roaming")
    float WanderTargetArrivalThreshold = 100.0f;

    UPROPERTY(EditAnywhere, Category = "Behavior|Roaming")
    float MinDecisionTime = 5.0f;

    UPROPERTY(EditAnywhere, Category = "Behavior|Roaming")
    float MaxDecisionTime = 10.0f;

    UPROPERTY(EditAnywhere, Category = "Behavior|Roaming")
    int32 MaxNeighborsForDispersion = 5;

    UPROPERTY(EditAnywhere, Category = "Behavior|Roaming")
    float DensityCheckRadius = 200.0f;
};

USTRUCT()
struct MASSSHEPHERD_API FSheepStressFragment : public FMassFragment
{
    GENERATED_BODY()

    UPROPERTY(VisibleAnywhere, Category="Stress")
    float StressLevel = 0.0f; // Normalized 0.0 (calm) to 1.0 (max stress), or some other range.

    UPROPERTY(VisibleAnywhere, Category="Stress")
    float LastStressIncreaseTime = 0.0f; // Time of the last event that *increased* stress. Used for decay.

    // Optional: Could add EStressSource if needed later.
};

USTRUCT()
struct MASSSHEPHERD_API FSheepMovementFragment : public FMassFragment
{
    GENERATED_BODY()

    UPROPERTY(VisibleAnywhere, Category = "Movement")
    float Friction = 1.0f;
};