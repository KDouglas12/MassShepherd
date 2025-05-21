#pragma once

#include "CoreMinimal.h"
#include "MassProcessor.h"
#include "ShepherdGridUpdateProcessor.generated.h"

// Forward declare our fragment
struct FCustomSpatialGridSharedFragment;

UCLASS()
class MASSSHEPHERD_API UShepherdGridUpdateProcessor : public UMassProcessor
{
	GENERATED_BODY()

public:
	UShepherdGridUpdateProcessor();

protected:
	virtual void ConfigureQueries() override;
	virtual void Execute(FMassEntityManager& EntityManager, FMassExecutionContext& Context) override;

private:
	FMassEntityQuery EntityQuery;
};