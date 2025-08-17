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
    int32 DefaultCellCapacity = 32;

    TMap<FIntPoint, TArray<FMinimalAgentSpatialData>> GridMapWithData;

    // Calculates the 2D grid cell coordinates for a given world location. 
    FIntPoint CalculateCellCoords(const FVector& Location) const
    {
        if (CellSize <= 0.0f) return FIntPoint::ZeroValue;
        // Offset by origin, divide by cell size, floor to get integer coords
        return FIntPoint(
            FMath::FloorToInt((Location.X - GridOrigin.X) / CellSize),
            FMath::FloorToInt((Location.Y - GridOrigin.Y) / CellSize)
        );
    }

    // Adds snapshot data of an entity to the specified cell coordinates. 
    void AddEntityDataToCell(const FIntPoint& Cell, const FMinimalAgentSpatialData& Data)
    {
        TArray<FMinimalAgentSpatialData>& CellArray = GridMapWithData.FindOrAdd(Cell);

        if (CellArray.Num() == 0)
        {
            CellArray.Reserve(DefaultCellCapacity);
        }
        
        CellArray.Add(Data);
    }

    /** Gets a const pointer to the array of entity data in a cell. Returns nullptr if cell is empty or invalid. */
    const TArray<FMinimalAgentSpatialData>* GetCellData(const FIntPoint& Cell) const
    {
        return GridMapWithData.Find(Cell);
    }
    
    void ResetGrid()
    {
        TArray<FIntPoint> StaleCellsToRemove;
        StaleCellsToRemove.Reserve(GridMapWithData.Num());
        
        for (auto& Kv : GridMapWithData)
        {
            if (Kv.Value.Num() > 0)
            {
                // This cell was used last frame. Reset it but keep the memory.
                Kv.Value.Reset();
            }
            else
            {
                // It's a stale cell that we can now safely remove.
                StaleCellsToRemove.Add(Kv.Key);
            }
        }
        // Now, remove all the stale cells we identified.
        for (const FIntPoint& CellKey : StaleCellsToRemove)
        {
            GridMapWithData.Remove(CellKey);
        }   
    }
};