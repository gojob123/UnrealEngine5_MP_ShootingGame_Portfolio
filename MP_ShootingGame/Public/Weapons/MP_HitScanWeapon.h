// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Weapons/MP_WeaponBase.h"
#include "MP_HitScanWeapon.generated.h"

#define TRACE_LENGTH 80000.f

/**
 * 
 */
UCLASS()
class MP_SHOOTINGGAME_API AMP_HitScanWeapon : public AMP_WeaponBase
{
	GENERATED_BODY()
	
public:
	virtual void Fire(const FVector& HitTarget) override;

#pragma region Trace End With Scatter

	FVector TraceEndWithScatter(const FVector& HitTarget);

	UPROPERTY(EditAnywhere)
	float DistanceToSphere = 800.f;

	UPROPERTY(EditAnywhere)
	float SphereRadius = 75.f;

	UPROPERTY(EditAnywhere)
	bool bUseScatter = false;

#pragma endregion

protected:
	void LineTraceHit(const FVector& TraceStart, const FVector& HitTarget, FHitResult& OutHit);

	UPROPERTY(EditAnywhere)
	UParticleSystem* ImpactParticle;

	UPROPERTY(EditAnywhere)
	UParticleSystem* BeamParticle;

private:

};
