// Fill out your copyright notice in the Description page of Project Settings.


#include "Weapons/MP_ProjectileGrenade.h"
#include "Kismet/GameplayStatics.h"
#include "Weapons/MP_RocketMovementComponent.h"
#include "Sound/SoundCue.h"

AMP_ProjectileGrenade::AMP_ProjectileGrenade()
{
	GrenadeMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("GrenadeMesh"));
	GrenadeMesh->SetupAttachment(RootComponent);
	GrenadeMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);

	ProjectileMovementComponent = CreateDefaultSubobject<UProjectileMovementComponent>(TEXT("ProjectileMovementComponent"));
	ProjectileMovementComponent->bRotationFollowsVelocity = true;
	ProjectileMovementComponent->SetIsReplicated(true);
	ProjectileMovementComponent->bShouldBounce = true;
}


void AMP_ProjectileGrenade::BeginPlay()
{
	AActor::BeginPlay();

	StartDestroyTimer();

	ProjectileMovementComponent->OnProjectileBounce.AddUniqueDynamic(this, &ThisClass::OnBounce);
}

void AMP_ProjectileGrenade::OnBounce(const FHitResult& ImpactResult, const FVector& ImpactVelocity)
{
	if (BounceSound)
	{
		UGameplayStatics::PlaySoundAtLocation(
			this,
			BounceSound,
			GetActorLocation()
		);
	}
}

void AMP_ProjectileGrenade::Destroyed()
{
	ExplodeDamage();

	Super::Destroyed();
}