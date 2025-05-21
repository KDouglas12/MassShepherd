#include "Subsystems/ShepherdPlayerSyncSubsystem.h"
#include "MassEntitySubsystem.h"
#include "MassEntityManager.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/Character.h"
#include "Stats/Stats.h" // Crucial for any stat macros
//#include "MassSubsystemAccess.h" // For UE::Mass::Subsystems::FInitializationState

UShepherdPlayerSyncSubsystem::UShepherdPlayerSyncSubsystem()
{
}

void UShepherdPlayerSyncSubsystem::Initialize(FSubsystemCollectionBase& Collection)
{
    Super::Initialize(Collection);
    UE_LOG(LogTemp, Log, TEXT("UShepherdPlayerSyncSubsystem Initialized"));
}

void UShepherdPlayerSyncSubsystem::PostInitialize()
{
    Super::PostInitialize(); // Call super

    UWorld* MyWorld = GetWorld();
    if (MyWorld)
    {
        MassEntitySubsystem = MyWorld->GetSubsystem<UMassEntitySubsystem>();
        if (!MassEntitySubsystem)
        {
            UE_LOG(LogTemp, Error, TEXT("UShepherdPlayerSyncSubsystem: UMassEntitySubsystem not found in PostInitialize!"));
        }
        else
        {
            UE_LOG(LogTemp, Log, TEXT("UShepherdPlayerSyncSubsystem: Successfully got UMassEntitySubsystem in PostInitialize."));
        }
    }
    else
    {
        UE_LOG(LogTemp, Error, TEXT("UShepherdPlayerSyncSubsystem: GetWorld() returned NULL during PostInitialize."));
    }
}

void UShepherdPlayerSyncSubsystem::Deinitialize()
{
    MassEntitySubsystem = nullptr;
    UE_LOG(LogTemp, Warning, TEXT("UShepherdPlayerSyncSubsystem Deinitialized"));
    Super::Deinitialize();
}

bool UShepherdPlayerSyncSubsystem::ShouldCreateSubsystem(UObject* Outer) const
{
    if (!Super::ShouldCreateSubsystem(Outer))
    {
        return false;
    }
    if (const UWorld* World = Cast<UWorld>(Outer))
    {
        return World->IsGameWorld() && !(World->WorldType == EWorldType::EditorPreview || World->WorldType == EWorldType::Inactive);
    }
    return false;
}

TStatId UShepherdPlayerSyncSubsystem::GetStatId() const
{
    RETURN_QUICK_DECLARE_CYCLE_STAT(UShepherdPlayerSyncSubsystem, STATGROUP_Tickables);
}

APlayerController* UShepherdPlayerSyncSubsystem::GetFirstLocalPlayerController() const
{
    UWorld* MyWorld = GetWorld();
    if (MyWorld)
    {
        return MyWorld->GetFirstPlayerController();
    }
    return nullptr;
}

void UShepherdPlayerSyncSubsystem::Tick(float DeltaTime)
{
    Super::Tick(DeltaTime); 

    if (!MassEntitySubsystem)
    {
        return;
    }

    const UE::Mass::Subsystems::FInitializationState InitState = MassEntitySubsystem->GetInitializationState();
    if (!InitState.bInitializeCalled)
    {
        return;
    }
    
    FMassEntityManager& EntityManager = MassEntitySubsystem->GetMutableEntityManager();

    FSharedStruct PlayerDataView = EntityManager.GetOrCreateSharedFragment<FPlayerDataSharedFragment>();
    FPlayerDataSharedFragment& PlayerDataToUpdate = PlayerDataView.Get<FPlayerDataSharedFragment>();

    APlayerController* PC = GetFirstLocalPlayerController();
    if (!PC)
    {
        PlayerDataToUpdate.bIsValid = false; 
        return;
    }

    ACharacter* PlayerCharacter = PC->GetCharacter();
    if (!PlayerCharacter)
    {
        PlayerDataToUpdate.bIsValid = false; 
        return;
    }

    PlayerDataToUpdate.bIsValid = true;
    PlayerDataToUpdate.PlayerLocation = PlayerCharacter->GetActorLocation();
    // PlayerDataToUpdate.PlayerForward = PlayerCharacter->GetActorForwardVector(); 
    // PlayerDataToUpdate.PlayerVelocity = PlayerCharacter->GetVelocity();     

    PlayerDataToUpdate.bIsPlayerBarking = false;
    PlayerDataToUpdate.bIsPlayerStalking = false;
    PlayerDataToUpdate.bIsPlayerSprinting = false;
    PlayerDataToUpdate.bIsPlayerSneaking = false;

    //UE_LOG(LogTemp, Warning, TEXT("Player Sync: Loc %s"), *PlayerDataToUpdate.PlayerLocation.ToString());
}