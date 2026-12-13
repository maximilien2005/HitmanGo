#include "EnemyPawn_Base.h"

AEnemyPawn_Base::AEnemyPawn_Base()
{
	ConfigureAsPawn();
	PawnTeam = EGridPawnTeam_Base::Enemy;
}

void AEnemyPawn_Base::ExecutePawnTurn()
{
	MoveInDirection(CurrentDirection);
}
