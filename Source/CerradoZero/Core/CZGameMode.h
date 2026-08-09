// Copyright Cerrado Zero. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/GameModeBase.h"
#include "CZGameMode.generated.h"

/**
 * ACZGameMode
 * -----------
 * Minimal game mode for the survival foundation. Its only job in C++ is to
 * establish sensible defaults (the player pawn / controller). Wave spawning,
 * scoring and win/lose flow are left as designer-facing systems to build on
 * top, but this gives the project a compilable, playable entry point.
 *
 * Set the DefaultPawnClass to your BP_PlayerCharacter in the derived
 * BP_CZGameMode (see Docs/EditorSetup.md).
 */
UCLASS()
class CERRADOZERO_API ACZGameMode : public AGameModeBase
{
	GENERATED_BODY()

public:
	ACZGameMode();
};
