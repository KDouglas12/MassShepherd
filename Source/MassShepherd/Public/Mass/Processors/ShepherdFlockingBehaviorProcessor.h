#pragma once

#include "CoreMinimal.h"
#include "MassProcessor.h"
#include "ShepherdFlockingBehaviorProcessor.generated.h"


// Forward declaration if needed, or include Sheep Tag header
// struct FSheepTag;

UCLASS()
class MASSSHEPHERD_API UShepherdFlockingBehaviorProcessor : public UMassProcessor
{
    GENERATED_BODY()

public:
    UShepherdFlockingBehaviorProcessor();

protected:
    virtual void ConfigureQueries(const TSharedRef<FMassEntityManager>&) override;
    virtual void Execute(FMassEntityManager& EntityManager, FMassExecutionContext& Context) override;

private:
    FMassEntityQuery EntityQuery;
};
