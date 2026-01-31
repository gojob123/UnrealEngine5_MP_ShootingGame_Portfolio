// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Weapons/MP_Projectile.h"
#include "MP_ProjectileBullet.generated.h"

/**
 * 
 */
UCLASS()
class MP_SHOOTINGGAME_API AMP_ProjectileBullet : public AMP_Projectile
{
	GENERATED_BODY()

public:
	AMP_ProjectileBullet();

#if WITH_EDITOR
	virtual void PostEditChangeProperty(struct FPropertyChangedEvent& PropertyChangedEvent) override;
#endif

protected:
	virtual void OnHit(UPrimitiveComponent* HitComponent, AActor* OtherActor, UPrimitiveComponent* OtherComp, FVector NormalImpulse, const FHitResult& Hit) override;

	virtual void BeginPlay() override;
	
};
