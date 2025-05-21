#include "Mass/Traits/ShepherdPlayerDataAwarenessTrait.h" 
#include "MassEntityTemplateRegistry.h"
#include "MassEntityManager.h"
#include "Engine/World.h"
#include "Mass/Fragments/ShepherdSheepFragments.h"


void UShepherdPlayerDataAwarenessTrait::BuildTemplate(FMassEntityTemplateBuildContext& BuildContext, const UWorld& World) const
{
	
    FMassEntityManager& EntityManager = UE::Mass::Utils::GetEntityManagerChecked(World);

    const FPlayerDataSharedFragment DefaultPlayerDataFragment;
    const FSharedStruct& PlayerDataSharedStructWrapper = EntityManager.GetOrCreateSharedFragment(DefaultPlayerDataFragment);

    const FSheepParams SheepParams;
    const FConstSharedStruct& SheepParamsWrapper = EntityManager.GetOrCreateConstSharedFragment(SheepParams);
    

    BuildContext.AddSharedFragment(PlayerDataSharedStructWrapper);
    BuildContext.AddConstSharedFragment(SheepParamsWrapper);
	
}