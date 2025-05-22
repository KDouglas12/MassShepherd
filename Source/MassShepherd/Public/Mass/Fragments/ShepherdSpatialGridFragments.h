#pragma once

#include "CoreMinimal.h"
#include "MassEntityTypes.h"
#include "ShepherdSheepFragments.h"
#include "Containers/Map.h"
#include "ShepherdSpatialGridFragments.generated.h"

USTRUCT()
struct MASSSHEPHERD_API FMinimalAgentSpatialData
{
    GENERATED_BODY()
    
    FMassEntityHandle Entity;
    FVector Location = FVector::ZeroVector;
    FVector Velocity = FVector::ZeroVector; 
    float Radius = 0.f;
    ESheepState CurrentAIState = ESheepState::Idle;


    float StressLevel = 0.0f;
    double LastStressIncreaseTime = 0.0;
    // Add any other small, frequently accessed data by grid consumers
    // For example, if many processors need to know if an entity is "fleeing":
    // bool bIsFleeing = false;
};

USTRUCT()
struct MASSSHEPHERD_API FCustomSpatialGridSharedFragment : public FMassSharedFragment
{
    GENERATED_BODY()
    
    FVector GridOrigin = FVector::ZeroVector;

    float CellSize = 500.0f; 

    /** The actual grid data: Maps 2D grid coordinates to a list of entity handles in that cell. */
    
    struct FCellBucket { TArray<FMassEntityHandle> Entities; };

    TMap<FIntPoint, TArray<FMinimalAgentSpatialData>> GridMapWithData;

    // --- Helper Methods ---

    /** Calculates the 2D grid cell coordinates for a given world location. */
    FIntPoint CalculateCellCoords(const FVector& Location) const
    {
        if (CellSize <= 0.0f) return FIntPoint::ZeroValue;
        // Offset by origin, divide by cell size, floor to get integer coords
        return FIntPoint(
            FMath::FloorToInt((Location.X - GridOrigin.X) / CellSize),
            FMath::FloorToInt((Location.Y - GridOrigin.Y) / CellSize)
        );
    }

    /** Adds snapshot data of an entity to the specified cell coordinates. */
    void AddEntityDataToCell(const FIntPoint& Cell, const FMinimalAgentSpatialData& Data)
    {
        // FindOrAdd returns a reference to the TArray<FMinimalAgentSpatialData>
        GridMapWithData.FindOrAdd(Cell).Add(Data);
    }

    /** Gets a const pointer to the array of entity data in a cell. Returns nullptr if cell is empty or invalid. */
    const TArray<FMinimalAgentSpatialData>* GetCellData(const FIntPoint& Cell) const
    {
        return GridMapWithData.Find(Cell);
        // If you want to ensure it's found or assert:
        // const TArray<FMinimalAgentSpatialData>* FoundArray = GridMapWithData.Find(Cell);
        // return FoundArray; // Caller checks for nullptr
    }
    
    void ResetGrid()
    {
        // Resetting the TMap clears all its elements. The TArrays within will also be cleared.
        GridMapWithData.Reset();
        // If you want to keep allocated memory in TArrays for reuse, you'd iterate and Clear() them:
        // for (auto& Pair : GridMapWithData) { Pair.Value.Reset(); /* or .Empty() with slack */ }
        // But GridMap.Reset() is simpler if you don't need that micro-optimization.
    }
};