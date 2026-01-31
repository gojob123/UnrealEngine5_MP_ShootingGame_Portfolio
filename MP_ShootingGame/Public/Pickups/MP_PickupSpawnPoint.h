// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "MP_PickupSpawnPoint.generated.h"

class AMP_PickupBase;

UCLASS()
class MP_SHOOTINGGAME_API AMP_PickupSpawnPoint : public AActor
{
	GENERATED_BODY()
	
public:	
	AMP_PickupSpawnPoint();

protected:
	virtual void BeginPlay() override;
	virtual void Tick(float DeltaTime) override;

	UPROPERTY(EditAnywhere)
	TArray<TSubclassOf<AMP_PickupBase>> PickupClasses;

	UPROPERTY()
	AMP_PickupBase* SpawnedPickup;

	void SpawnPickup();
	
	UFUNCTION()
	void StartSpawnPickupTimer(AActor* DestroyedActor);

	void SpawnPickupTimerFinished();

private:
	FTimerHandle SpawnPickupTimer;

	UPROPERTY(EditAnywhere)
	float SpawnTimeMin;

	UPROPERTY(EditAnywhere)
	float SpawnTimeMax;

public:
	

};
