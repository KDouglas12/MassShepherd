#pragma once

#include "MassProcessor.h"
#include "ShepherdGravityProcessor.generated.h"

UCLASS()
class MASSSHEPHERD_API UShepherdGravityProcessor : public UMassProcessor
{
	GENERATED_BODY()

public:
	UShepherdGravityProcessor();

protected:
	virtual void ConfigureQueries(const TSharedRef<FMassEntityManager>&) override;
	virtual void Execute(FMassEntityManager& EntityManager, FMassExecutionContext& Context) override;

private:
	FMassEntityQuery EntityQuery;

};