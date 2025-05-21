#include "Mass/Traits/ShepherdEnsureSpatialGridTrait.h"
#include "Mass/Fragments/ShepherdSpatialGridFragments.h" 
#include "MassEntityTemplateRegistry.h"
#include "MassEntityManager.h"
#include "Engine/World.h"


void UShepherdEnsureSpatialGridTrait::BuildTemplate(FMassEntityTemplateBuildContext& BuildContext, const UWorld& World) const
{
    
	FMassEntityManager& EntityManager = UE::Mass::Utils::GetEntityManagerChecked(World);
    
	FCustomSpatialGridSharedFragment DefaultGridFragment;
    
	DefaultGridFragment.GridOrigin = DefaultGridOrigin; 
	DefaultGridFragment.CellSize = DefaultCellSize;

	const FSharedStruct& GridSharedStructWrapper = EntityManager.GetOrCreateSharedFragment(DefaultGridFragment);
    
	BuildContext.AddSharedFragment(GridSharedStructWrapper);


}