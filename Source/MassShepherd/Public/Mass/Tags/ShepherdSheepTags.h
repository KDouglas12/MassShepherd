// Fill path to MassEntityTypes.h based on your project structure
#pragma once

#include "MassEntityTypes.h"
#include "ShepherdSheepTags.generated.h"

// Tag to identify all Sheep entities
USTRUCT()
struct FSheepTag : public FMassTag
{
	GENERATED_BODY()
};

USTRUCT()
struct FAffectedByGravityTag : public FMassTag
{
	GENERATED_BODY()
};

USTRUCT()
struct FIsFlockingTag : public FMassTag
{
    GENERATED_BODY()   
};

USTRUCT()
struct FIsRoamingTag : public FMassTag
{
    GENERATED_BODY()  
};

USTRUCT()
struct FIsIdleTag : public FMassTag
{
    GENERATED_BODY()
};

USTRUCT()
struct FIsGroundedTag : public FMassTag
{
    GENERATED_BODY()
};