// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/GameMode.h"
#include "MP_LobbyGameMode.generated.h"

/**
 * 
 */
UCLASS()
class MP_SHOOTINGGAME_API AMP_LobbyGameMode : public AGameMode
{
	GENERATED_BODY()

public:
	virtual void PostLogin(APlayerController* NewPlayer) override;

protected:
	UPROPERTY(EditDefaultsOnly, Category = "Lobby")
	int32 MinPlayersToStart = 2;

	UPROPERTY(EditDefaultsOnly, Category = "Lobby")
	float StartDelaySeconds = 3.f;

	UFUNCTION()
	void StartMatchTravel();

};
