// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Pickups/MP_PickupBase.h"
#include "MP_PickupHealth.generated.h"

/**
 * 
 */
UCLASS()
class MP_SHOOTINGGAME_API AMP_PickupHealth : public AMP_PickupBase
{
	GENERATED_BODY()

public:
	AMP_PickupHealth();
	
protected:
	virtual void OnSphereOverlap(UPrimitiveComponent* OverlappedComponent, AActor* OtherActor, UPrimitiveComponent* OtherComp, int32 OtherBodyIndex, bool bFromSweep, const FHitResult& SweepResult) override;

private:
	UPROPERTY(EditAnywhere)
	float HealAmount = 100.f;

	UPROPERTY(EditAnywhere)
	float HealingTime = 5.f;

};
