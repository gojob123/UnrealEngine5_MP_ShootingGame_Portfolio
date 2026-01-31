// Fill out your copyright notice in the Description page of Project Settings.


#include "Mode/MP_LobbyGameMode.h"
#include "GameFramework/GameStateBase.h"

void AMP_LobbyGameMode::PostLogin(APlayerController* NewPlayer)
{
	Super::PostLogin(NewPlayer);

	int32 NumOfPlayers = GameState.Get()->PlayerArray.Num();
	
	if (NumOfPlayers >= MinPlayersToStart)
	{
		bUseSeamlessTravel = true;

		if (StartDelaySeconds >= 0.f)
		{
			FTimerHandle Handle;
			GetWorldTimerManager().SetTimer(Handle, this, &ThisClass::StartMatchTravel, StartDelaySeconds, false);
		}
	}
}

void AMP_LobbyGameMode::StartMatchTravel()
{
	UWorld* World = GetWorld();
	
	if (World)
	{
		World->ServerTravel(FString("/Game/Maps/GameMap?listen"));
	}
}
