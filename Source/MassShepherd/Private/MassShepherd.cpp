// Copyright Epic Games, Inc. All Rights Reserved.

#include "MassShepherd.h"

#define LOCTEXT_NAMESPACE "FMassShepherdModule"

void FMassShepherdModule::StartupModule()
{
	// This code will execute after your module is loaded into memory; the exact timing is specified in the .uplugin file per-module
	UE_LOG(LogTemp, Log, TEXT("MassShepherdAI Plugin Module Started"));
}

void FMassShepherdModule::ShutdownModule()
{
	// This function may be called during shutdown to clean up your module.  For modules that support dynamic reloading,
	// we call this function before unloading the module.
	UE_LOG(LogTemp, Log, TEXT("MassShepherdAI Plugin Module Shutdown"));
}

#undef LOCTEXT_NAMESPACE
	
IMPLEMENT_MODULE(FMassShepherdModule, MassShepherd)