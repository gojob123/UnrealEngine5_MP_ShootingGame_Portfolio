// Fill out your copyright notice in the Description page of Project Settings.


#include "GameStates/MP_GameState.h"
#include "Net/UnrealNetwork.h"
#include "PlayerStates/MP_PlayerState.h"

void AMP_GameState::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);

	DOREPLIFETIME(ThisClass, TopScorePlayers);
}

void AMP_GameState::UpdateTopPlayer(AMP_PlayerState* TopPlayer)
{
	if (TopScorePlayers.Num() == 0)
	{
		TopScorePlayers.Add(TopPlayer);
		TopScore = TopPlayer->GetScore();
	}
	else if (TopPlayer->GetScore() == TopScore)
	{
		TopScorePlayers.AddUnique(TopPlayer);
	}
	else if (TopPlayer->GetScore() > TopScore)
	{
		TopScorePlayers.Empty();
		TopScorePlayers.AddUnique(TopPlayer);
		TopScore = TopPlayer->GetScore();
	}
}
