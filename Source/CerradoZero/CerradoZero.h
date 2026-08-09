// Copyright Cerrado Zero. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"

/**
 * Primary module header for Cerrado Zero.
 *
 * Declares a project-wide log category so every gameplay system can log
 * through a single, filterable channel:  UE_LOG(LogCerradoZero, Log, ...)
 */
DECLARE_LOG_CATEGORY_EXTERN(LogCerradoZero, Log, All);
