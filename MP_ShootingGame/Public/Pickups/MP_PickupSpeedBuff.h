// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Pickups/MP_PickupBase.h"
#include "MP_PickupSpeedBuff.generated.h"

/**
 * 
 */
UCLASS()
class MP_SHOOTINGGAME_API AMP_PickupSpeedBuff : public AMP_PickupBase
{
	GENERATED_BODY()

public:
	AMP_PickupSpeedBuff();
	
protected:
	virtual void OnSphereOverlap(UPrimitiveComponent* OverlappedComponent, AActor* OtherActor, UPrimitiveComponent* OtherComp, int32 OtherBodyIndex, bool bFromSweep, const FHitResult& SweepResult) override;

private:
	UPROPERTY(EditAnywhere)
	float BuffBaseSpeed = 1600.f;

	UPROPERTY(EditAnywhere)
	float BuffCrouchSpeed = 800.f;

	UPROPERTY(EditAnywhere)
	float BuffTime = 10.f;

};
