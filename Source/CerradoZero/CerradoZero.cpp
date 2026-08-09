// Copyright Cerrado Zero. All Rights Reserved.

#include "CerradoZero.h"
#include "Modules/ModuleManager.h"

// Registers the primary game module. The macro's second argument MUST match
// the module name declared in the .uproject and .Build.cs ("CerradoZero").
IMPLEMENT_PRIMARY_GAME_MODULE(FDefaultGameModuleImpl, CerradoZero, "CerradoZero");

// Definition of the project-wide log category declared in CerradoZero.h.
DEFINE_LOG_CATEGORY(LogCerradoZero);
