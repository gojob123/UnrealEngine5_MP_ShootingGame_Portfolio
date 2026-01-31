// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Weapons/MP_WeaponBase.h"
#include "MP_ProjectileWeapon.generated.h"

class AMP_Projectile;

/**
 * 
 */
UCLASS()
class MP_SHOOTINGGAME_API AMP_ProjectileWeapon : public AMP_WeaponBase
{
	GENERATED_BODY()

public:
	virtual void Fire(const FVector& HitTarget) override;

private:
	UPROPERTY(EditAnywhere)
	TSubclassOf<AMP_Projectile> ProjectileClass;

	UPROPERTY(EditAnywhere)
	TSubclassOf<AMP_Projectile> SSR_ProjectileClass;
	
};
