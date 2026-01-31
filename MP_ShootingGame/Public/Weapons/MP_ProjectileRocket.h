// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Weapons/MP_Projectile.h"
#include "MP_ProjectileRocket.generated.h"

class UMP_RocketMovementComponent;

/**
 * 
 */
UCLASS()
class MP_SHOOTINGGAME_API AMP_ProjectileRocket : public AMP_Projectile
{
	GENERATED_BODY()

public:
	AMP_ProjectileRocket();

protected:
	virtual void OnHit(UPrimitiveComponent* HitComponent, AActor* OtherActor, UPrimitiveComponent* OtherComp, FVector NormalImpulse, const FHitResult& Hit) override;

	UPROPERTY(VisibleAnywhere)
	UMP_RocketMovementComponent* RocketMovementComponent;

private:
	UPROPERTY(VisibleAnywhere)
	UStaticMeshComponent* RocketMesh;

};
