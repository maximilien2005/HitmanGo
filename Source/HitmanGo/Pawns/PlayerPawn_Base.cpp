#include "PlayerPawn_Base.h"

APlayerPawn_Base::APlayerPawn_Base()
{
	ConfigureAsPawn();
	PawnTeam = EGridPawnTeam_Base::Player;
}

void APlayerPawn_Base::SetFacingDirection(const EGridDirection_Base NewDirection)
{
	// Le joueur ne tourne pas : la fonction reste vide
}
