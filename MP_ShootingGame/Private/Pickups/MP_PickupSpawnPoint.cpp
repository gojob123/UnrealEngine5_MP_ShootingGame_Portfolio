// Fill out your copyright notice in the Description page of Project Settings.


#include "Pickups/MP_PickupSpawnPoint.h"
#include "Pickups/MP_PickupBase.h"

AMP_PickupSpawnPoint::AMP_PickupSpawnPoint()
{
	PrimaryActorTick.bCanEverTick = true;
	bReplicates = true;
}

void AMP_PickupSpawnPoint::BeginPlay()
{
	Super::BeginPlay();
	StartSpawnPickupTimer((AActor*) nullptr);
}

void AMP_PickupSpawnPoint::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);

}

void AMP_PickupSpawnPoint::SpawnPickup()
{
	int32 NumPickupClass = PickupClasses.Num();

	if (NumPickupClass > 0)
	{
		int32 Idx = FMath::RandRange(0, NumPickupClass - 1);
		SpawnedPickup = GetWorld()->SpawnActor<AMP_PickupBase>(PickupClasses[Idx], GetActorTransform());

		if (HasAuthority() && SpawnedPickup)
		{
			SpawnedPickup->OnDestroyed.AddUniqueDynamic(this, &ThisClass::StartSpawnPickupTimer);
		}
	}
}

void AMP_PickupSpawnPoint::StartSpawnPickupTimer(AActor* DestroyedActor)
{
	const float SpawnTime = FMath::RandRange(SpawnTimeMin, SpawnTimeMax);

	GetWorldTimerManager().SetTimer(
		SpawnPickupTimer,
		this,
		&ThisClass::SpawnPickupTimerFinished,
		SpawnTime
	);
}

void AMP_PickupSpawnPoint::SpawnPickupTimerFinished()
{
	if (HasAuthority())
	{
		SpawnPickup();
	}
}