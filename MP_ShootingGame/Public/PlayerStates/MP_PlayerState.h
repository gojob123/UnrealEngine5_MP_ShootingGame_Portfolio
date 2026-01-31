// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/PlayerState.h"
#include "MP_PlayerState.generated.h"

class APlayerCharacter;
class AMP_PlayerController;

/**
 * 
 */
UCLASS()
class MP_SHOOTINGGAME_API AMP_PlayerState : public APlayerState
{
	GENERATED_BODY()

public:
	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;

	virtual void OnRep_Score() override;

	void AddToScore(float ScoreAmount);

	void AddToDeath(float DeathAmount);

private:
	UPROPERTY()
	APlayerCharacter* PlayerCharacter;
	
	UPROPERTY()
	AMP_PlayerController* PlayerController;

	UPROPERTY(ReplicatedUsing = OnRep_Death)
	int32 Death;

	UFUNCTION()
	void OnRep_Death();

};
