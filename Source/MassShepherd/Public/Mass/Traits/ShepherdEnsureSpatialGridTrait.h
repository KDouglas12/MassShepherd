#pragma once

#include "CoreMinimal.h"
#include "MassEntityTraitBase.h"
#include "ShepherdEnsureSpatialGridTrait.generated.h"

// Forward declare the fragment
struct FCustomSpatialGridSharedFragment;

UCLASS(meta = (DisplayName = "Ensure Custom Spatial Grid"))
class MASSSHEPHERD_API UShepherdEnsureSpatialGridTrait : public UMassEntityTraitBase
{
	GENERATED_BODY()

protected:
	/** This is the core function where we can interact with the EntityManager */
	virtual void BuildTemplate(FMassEntityTemplateBuildContext& BuildContext, const UWorld& World) const override;

public:
	/** Optional: Default configuration values that *this trait* could try to apply if it creates the fragment. */
	UPROPERTY(EditAnywhere, Category = "Grid Config", meta = (DisplayName = "Default Grid Origin"))
	FVector DefaultGridOrigin = FVector::ZeroVector;

	/** Optional: Default configuration values that *this trait* could try to apply if it creates the fragment. */
	UPROPERTY(EditAnywhere, Category = "Grid Config", meta = (DisplayName = "Default Cell Size", ClampMin = "1.0"))
	float DefaultCellSize = 500.0f;
};
