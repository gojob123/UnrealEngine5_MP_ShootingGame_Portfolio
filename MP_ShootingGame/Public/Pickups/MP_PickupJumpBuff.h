// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Pickups/MP_PickupBase.h"
#include "MP_PickupJumpBuff.generated.h"

/**
 * 
 */
UCLASS()
class MP_SHOOTINGGAME_API AMP_PickupJumpBuff : public AMP_PickupBase
{
	GENERATED_BODY()
	
public:
	AMP_PickupJumpBuff();

protected:
	virtual void OnSphereOverlap(UPrimitiveComponent* OverlappedComponent, AActor* OtherActor, UPrimitiveComponent* OtherComp, int32 OtherBodyIndex, bool bFromSweep, const FHitResult& SweepResult) override;

private:
	UPROPERTY(EditAnywhere)
	float BuffJumpPower = 4000.f;

	UPROPERTY(EditAnywhere)
	float BuffTime = 10.f;

};
