// Fill out your copyright notice in the Description page of Project Settings.


#include "Weapons/MP_ProjectileRocket.h"
#include "Kismet/GameplayStatics.h"
#include "Weapons/MP_RocketMovementComponent.h"

AMP_ProjectileRocket::AMP_ProjectileRocket()
{
	RocketMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("RocketMesh"));
	RocketMesh->SetupAttachment(RootComponent);
	RocketMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);

	RocketMovementComponent = CreateDefaultSubobject<UMP_RocketMovementComponent>(TEXT("RocketMovementComponent"));
	RocketMovementComponent->bRotationFollowsVelocity = true;
	RocketMovementComponent->SetIsReplicated(true);
}

void AMP_ProjectileRocket::OnHit(UPrimitiveComponent* HitComponent, AActor* OtherActor, UPrimitiveComponent* OtherComp, FVector NormalImpulse, const FHitResult& Hit)
{
	if (OtherActor == GetOwner())
	{
		return;
	}

	ExplodeDamage();

	Super::OnHit(HitComponent, OtherActor, OtherComp, NormalImpulse, Hit);
}