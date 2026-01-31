// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/GameState.h"
#include "MP_GameState.generated.h"

class AMP_PlayerState;

/**
 * 
 */
UCLASS()
class MP_SHOOTINGGAME_API AMP_GameState : public AGameState
{
	GENERATED_BODY()
	
public:
	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;

	UPROPERTY(Replicated)
	TArray<AMP_PlayerState*> TopScorePlayers;

	void UpdateTopPlayer(AMP_PlayerState* TopPlayer);

private:
	float TopScore = 0.f;

};
