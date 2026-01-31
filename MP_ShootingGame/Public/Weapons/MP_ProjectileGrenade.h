// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Weapons/MP_Projectile.h"
#include "MP_ProjectileGrenade.generated.h"

/**
 * 
 */
UCLASS()
class MP_SHOOTINGGAME_API AMP_ProjectileGrenade : public AMP_Projectile
{
	GENERATED_BODY()

public:
	AMP_ProjectileGrenade();

protected:
	virtual void BeginPlay() override;

	virtual void Destroyed() override;

	UFUNCTION()
	void OnBounce(const FHitResult& ImpactResult, const FVector& ImpactVelocity);

private:
	UPROPERTY(VisibleAnywhere)
	UStaticMeshComponent* GrenadeMesh;

	UPROPERTY(EditAnywhere)
	USoundCue* BounceSound;
	
};
