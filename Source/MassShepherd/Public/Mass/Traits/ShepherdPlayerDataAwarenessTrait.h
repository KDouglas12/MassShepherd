#pragma once

#include "CoreMinimal.h"
#include "MassEntityTraitBase.h"
#include "ShepherdPlayerDataAwarenessTrait.generated.h"

UCLASS(meta = (DisplayName = "Player Data Awareness"))
class MASSSHEPHERD_API UShepherdPlayerDataAwarenessTrait : public UMassEntityTraitBase
{
	GENERATED_BODY()

protected:
    // Ensure signature matches base: uses 'const UWorld& World'
    virtual void BuildTemplate(FMassEntityTemplateBuildContext& BuildContext, const UWorld& World) const override;
};