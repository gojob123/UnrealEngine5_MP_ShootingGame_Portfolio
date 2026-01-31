// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Pickups/MP_PickupBase.h"
#include "EnumClasses/WeaponTypes.h"
#include "MP_PickupAmmo.generated.h"

/**
 * 
 */
UCLASS()
class MP_SHOOTINGGAME_API AMP_PickupAmmo : public AMP_PickupBase
{
	GENERATED_BODY()

public:


protected:
	virtual void OnSphereOverlap(UPrimitiveComponent* OverlappedComponent, AActor* OtherActor, UPrimitiveComponent* OtherComp, int32 OtherBodyIndex, bool bFromSweep, const FHitResult& SweepResult) override;
	
private:
	UPROPERTY(EditAnywhere)
	int32 AmmoAmount = 30;

	UPROPERTY(EditAnywhere)
	EWeaponType WeaponType;

};
