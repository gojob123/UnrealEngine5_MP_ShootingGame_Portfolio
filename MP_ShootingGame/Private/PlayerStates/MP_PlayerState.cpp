// Fill out your copyright notice in the Description page of Project Settings.


#include "PlayerStates/MP_PlayerState.h"
#include "Characters/PlayerCharacter.h"
#include "Controllers/MP_PlayerController.h"
#include "Net/UnrealNetwork.h"

void AMP_PlayerState::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);

	DOREPLIFETIME(ThisClass, Death);
}

void AMP_PlayerState::AddToScore(float ScoreAmount)
{
	SetScore(GetScore() + ScoreAmount);
	PlayerCharacter = !PlayerCharacter ? Cast<APlayerCharacter>(GetPawn()) : PlayerCharacter;

	if (PlayerCharacter)
	{
		PlayerController = !PlayerController ? Cast<AMP_PlayerController>(PlayerCharacter->GetController()) : PlayerController;

		if (PlayerController)
		{
			PlayerController->SetHUDScore(GetScore());
		}
	}
}

void AMP_PlayerState::OnRep_Score()
{
	PlayerCharacter = !PlayerCharacter ? Cast<APlayerCharacter>(GetPawn()) : PlayerCharacter;

	if (PlayerCharacter)
	{
		PlayerController = !PlayerController ? Cast<AMP_PlayerController>(PlayerCharacter->GetController()) : PlayerController;
		
		if (PlayerController)
		{
			PlayerController->SetHUDScore(GetScore());
		}
	}
}

void AMP_PlayerState::AddToDeath(float DeathAmount)
{
	Death += DeathAmount;
	PlayerCharacter = !PlayerCharacter ? Cast<APlayerCharacter>(GetPawn()) : PlayerCharacter;

	if (PlayerCharacter)
	{
		PlayerController = !PlayerController ? Cast<AMP_PlayerController>(PlayerCharacter->GetController()) : PlayerController;

		if (PlayerController)
		{
			PlayerController->SetHUDDeath(Death);
		}
	}
}

void AMP_PlayerState::OnRep_Death()
{
	PlayerCharacter = !PlayerCharacter ? Cast<APlayerCharacter>(GetPawn()) : PlayerCharacter;

	if (PlayerCharacter)
	{
		PlayerController = !PlayerController ? Cast<AMP_PlayerController>(PlayerCharacter->GetController()) : PlayerController;

		if (PlayerController)
		{
			PlayerController->SetHUDDeath(Death);
		}
	}
}