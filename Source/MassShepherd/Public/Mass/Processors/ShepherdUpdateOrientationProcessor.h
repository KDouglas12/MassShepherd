#pragma once

#include "CoreMinimal.h"
#include "MassProcessor.h"
#include "ShepherdUpdateOrientationProcessor.generated.h"

UCLASS()
class MASSSHEPHERD_API UShepherdUpdateOrientationProcessor : public UMassProcessor
{
    GENERATED_BODY()

public:
    UShepherdUpdateOrientationProcessor();

protected:
    virtual void InitializeInternal(UObject& Owner, const TSharedRef<FMassEntityManager>& EntityManager) override;
    virtual void ConfigureQueries(const TSharedRef<FMassEntityManager>&) override;
    virtual void Execute(FMassEntityManager& EntityManager, FMassExecutionContext& Context) override;

private:
    FMassEntityQuery EntityQuery;
};