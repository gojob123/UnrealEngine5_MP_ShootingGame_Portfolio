// Fill out your copyright notice in the Description page of Project Settings.


#include "Mode/MP_GameMode.h"
#include "Characters/PlayerCharacter.h"
#include "Controllers/MP_PlayerController.h"
#include "Kismet/GameplayStatics.h"
#include "GameFramework/PlayerStart.h"
#include "PlayerStates/MP_PlayerState.h"
#include "GameStates/MP_GameState.h"
#include "Components/MP_CombatComponent.h"

namespace MatchState
{
	const FName PostMatch = FName(TEXT("PostMatch"));
}

AMP_GameMode::AMP_GameMode()
{
	bDelayedStart = true;
}

void AMP_GameMode::BeginPlay()
{
	Super::BeginPlay();

	LevelStartingTime = GetWorld()->GetTimeSeconds();
}

void AMP_GameMode::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);

	if (MatchState == MatchState::WaitingToStart)
	{
		CountdownTime = WarmupTime - GetWorld()->GetTimeSeconds() + LevelStartingTime;

		if (CountdownTime < 0.f)
		{
			StartMatch();
		}
	}
	else if (MatchState == MatchState::InProgress)
	{
		CountdownTime = WarmupTime - GetWorld()->GetTimeSeconds() + LevelStartingTime + MatchTime;

		if (CountdownTime < 0.f)
		{
			SetMatchState(MatchState::PostMatch);
		}
	}
	else if (MatchState == MatchState::PostMatch)
	{
		CountdownTime = WarmupTime - GetWorld()->GetTimeSeconds() + LevelStartingTime + MatchTime + PostMatchTime;

		if (CountdownTime < 0.f)
		{
			ReturnToMainMenuHost();
		}
	}
}

void AMP_GameMode::PlayerEliminated(APlayerCharacter* ElimmedCharacter, AMP_PlayerController* ElimmedController, AMP_PlayerController* AttackerController)
{
	AMP_PlayerState* AttackerPS = AttackerController ? Cast<AMP_PlayerState>(AttackerController->PlayerState) : nullptr;
	AMP_PlayerState* ElimmedPS = ElimmedController ? Cast<AMP_PlayerState>(ElimmedController->PlayerState) : nullptr;

	AMP_GameState* GS = GetGameState<AMP_GameState>();

	if (AttackerPS && AttackerPS != ElimmedPS && GS)
	{
		AttackerPS->AddToScore(1.f);
		GS->UpdateTopPlayer(AttackerPS);
	}

	if (ElimmedPS)
	{
		ElimmedPS->AddToDeath(1);
	}
	
	if (ElimmedCharacter)
	{
		if (UMP_CombatComponent* CombatComponent = ElimmedCharacter->GetCombatComponent())
		{
			CombatComponent->HandleAmmoToZero();
		}

		ElimmedCharacter->Elim(false);
	}

	for (FConstPlayerControllerIterator It = GetWorld()->GetPlayerControllerIterator(); It; ++It)
	{
		AMP_PlayerController* PlayerController = Cast<AMP_PlayerController>(*It);
		if (PlayerController && AttackerPS && ElimmedPS)
		{
			PlayerController->BroadcastElim(AttackerPS, ElimmedPS);
		}
	}
}

void AMP_GameMode::RequestRespawn(ACharacter* ElimmedCharacter, AController* ElimmedController)
{
	if (ElimmedCharacter)
	{ 
		ElimmedCharacter->Reset();
		ElimmedCharacter->Destroy();
	}

	if (ElimmedController)
	{
		TArray<AActor*> PlayerStarts;
		UGameplayStatics::GetAllActorsOfClass(this, APlayerStart::StaticClass(), PlayerStarts);

		if (PlayerStarts.Num() == 0) return;

		int32 Selection = FMath::RandRange(0, PlayerStarts.Num() - 1);

		RestartPlayerAtPlayerStart(ElimmedController, PlayerStarts[Selection]);

		if (MatchState == MatchState::PostMatch)
		{
			if (AMP_PlayerController* PlayerController = Cast<AMP_PlayerController>(ElimmedController))
			{
				PlayerController->ClientSetDisableInput(true);
			}
		}
	}
}

void AMP_GameMode::OnMatchStateSet()
{
	Super::OnMatchStateSet();

	for (FConstPlayerControllerIterator It = GetWorld()->GetPlayerControllerIterator(); It; ++It)
	{
		AMP_PlayerController* PlayerController = Cast<AMP_PlayerController>(*It);

		if (PlayerController)
		{
			PlayerController->OnMatchStateSet(MatchState);
		}
	}
}

void AMP_GameMode::PlayerLeaveGame(AMP_PlayerState* PlayerState)
{
	if (!PlayerState) return;

	AMP_GameState* GS = GetGameState<AMP_GameState>();
	if (GS && GS->TopScorePlayers.Contains(PlayerState))
	{
		GS->TopScorePlayers.Remove(PlayerState);
	}

	APlayerCharacter* PlayerCharacter = Cast<APlayerCharacter>(PlayerState->GetPawn());
	if (PlayerCharacter)
	{
		PlayerCharacter->Elim(true);
	}
}