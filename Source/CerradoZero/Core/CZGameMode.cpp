// Copyright Cerrado Zero. All Rights Reserved.

#include "Core/CZGameMode.h"
#include "Player/CZPlayerCharacter.h"

ACZGameMode::ACZGameMode()
{
	// Spawn the first-person survivor by default. A BP subclass of the pawn
	// (with meshes/input assets assigned) should override this in the editor.
	DefaultPawnClass = ACZPlayerCharacter::StaticClass();
}
