#pragma once

#include "MassProcessor.h"
#include "ShepherdFleeProcessor.generated.h"

UCLASS()
class MASSSHEPHERD_API UShepherdFleeProcessor : public UMassProcessor
{
	GENERATED_BODY()

public:
	UShepherdFleeProcessor();

protected:
	virtual void ConfigureQueries(const TSharedRef<FMassEntityManager>&) override;
	virtual void Execute(FMassEntityManager& EntityManager, FMassExecutionContext& Context) override;

private:
	FMassEntityQuery EntityQuery;

};