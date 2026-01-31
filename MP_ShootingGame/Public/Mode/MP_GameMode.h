// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/GameMode.h"
#include "MP_GameMode.generated.h"

class APlayerCharacter;
class AMP_PlayerController;
class AMP_PlayerState;

namespace MatchState
{
	extern MP_SHOOTINGGAME_API const FName PostMatch;
}

/**
 * 
 */
UCLASS()
class MP_SHOOTINGGAME_API AMP_GameMode : public AGameMode
{
	GENERATED_BODY()
	
public:
	AMP_GameMode();

	virtual void PlayerEliminated(APlayerCharacter* ElimmedCharacter, AMP_PlayerController* ElimmedController, AMP_PlayerController* AttackerController);

	virtual void RequestRespawn(ACharacter* ElimmedCharacter, AController* ElimmedController);

	UPROPERTY(EditDefaultsOnly)
	float MatchTime = 120.f;

	UPROPERTY(EditDefaultsOnly)
	float WarmupTime = 10.f;

	UPROPERTY(EditDefaultsOnly)
	float PostMatchTime = 10.f;

	float LevelStartingTime = 0.f;

	void PlayerLeaveGame(AMP_PlayerState* PlayerState);

protected:
	virtual void BeginPlay() override;

	virtual void Tick(float DeltaTime) override;

	virtual void OnMatchStateSet() override;

private:
	float CountdownTime = 0.f;
	
};
