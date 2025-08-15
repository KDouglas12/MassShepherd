#pragma once

#include "CoreMinimal.h"
#include "MassEntityHandle.h"
#include "MassEntityTypes.h"
#include "ShepherdSheepFragments.h"
#include "Containers/Map.h"
#include "ShepherdSpatialGridFragments.generated.h"

USTRUCT()
struct MASSSHEPHERD_API FMinimalAgentSpatialData
{
    GENERATED_BODY()
    FVector Location = FVector::ZeroVector;
    FVector Velocity = FVector::ZeroVector;
    double LastStressIncreaseTime = 0.0;
    FMassEntityHandle Entity;
    float Radius = 0.f;
    float StressLevel = 0.0f;
    ESheepState CurrentAIState = ESheepState::Idle;
};

USTRUCT()
struct MASSSHEPHERD_API FCustomSpatialGridSharedFragment : public FMassSharedFragment
{
    GENERATED_BODY()
    
    FVector GridOrigin = FVector::ZeroVector;

    float CellSize = 500.0f; 

    /** The actual grid data: Maps 2D grid coordinates to a list of entity handles in that cell. */
    
    //struct FCellBucket { TArray<FMassEntityHandle> Entities; };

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
        TArray<FMinimalAgentSpatialData>& Arr = GridMapWithData.FindOrAdd(Cell);
        
        
        // TODO Pre-Allocation
        GridMapWithData.FindOrAdd(Cell).Add(Data);
    }

    /** Gets a const pointer to the array of entity data in a cell. Returns nullptr if cell is empty or invalid. */
    const TArray<FMinimalAgentSpatialData>* GetCellData(const FIntPoint& Cell) const
    {
        return GridMapWithData.Find(Cell);
    }

    //TODO shrink after all data allocated to cells
    void ShrinkCellArrays(const FIntPoint& Cell)
    {
        
    }
    
    void ResetGrid()
    {
        for (auto& Kv : GridMapWithData)
            Kv.Value.Reset();  
    }
};