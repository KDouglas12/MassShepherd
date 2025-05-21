// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Subsystems/WorldSubsystem.h"
#include "Mass/Fragments/ShepherdSheepFragments.h"
#include "ShepherdPlayerSyncSubsystem.generated.h"

class UMassEntitySubsystem;
/**
 * 
 */
UCLASS()
class MASSSHEPHERD_API UShepherdPlayerSyncSubsystem : public UTickableWorldSubsystem {
    GENERATED_BODY()

    
public:
    UShepherdPlayerSyncSubsystem();
    
    virtual void Initialize(FSubsystemCollectionBase& Collection) override;
    virtual void PostInitialize() override;
    virtual void Deinitialize() override;
    virtual bool ShouldCreateSubsystem(UObject* Outer) const override;

    
    virtual void Tick(float DeltaTime) override;
    virtual TStatId GetStatId() const override;
    
private:
    UPROPERTY(Transient) // Transient because it's cached at runtime and not saved
    TObjectPtr<UMassEntitySubsystem> MassEntitySubsystem;
    
    APlayerController* GetFirstLocalPlayerController() const;
};
