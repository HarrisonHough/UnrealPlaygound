// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "Modules/ModuleManager.h"

DRIFTLINE_API DECLARE_LOG_CATEGORY_EXTERN(LogDriftline, Log, All);

class FDriftlineModule : public IModuleInterface
{
public:

	/** IModuleInterface implementation */
	virtual void StartupModule() override;
	virtual void ShutdownModule() override;
};
