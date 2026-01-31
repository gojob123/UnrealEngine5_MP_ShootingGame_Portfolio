// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Weapons/MP_HitScanWeapon.h"
#include "MP_Shotgun.generated.h"

/**
 * 
 */
UCLASS()
class MP_SHOOTINGGAME_API AMP_Shotgun : public AMP_HitScanWeapon
{
	GENERATED_BODY()
	
public:
	virtual void FireShotgun(const TArray<FVector_NetQuantize>& HitTargets);

	void ShotgunTraceEndWithScatter(const FVector& HitTarget, TArray<FVector_NetQuantize>& HitTargets);

private:
	UPROPERTY(EditAnywhere)
	int32 NumberOfPellets = 12.f;

};
