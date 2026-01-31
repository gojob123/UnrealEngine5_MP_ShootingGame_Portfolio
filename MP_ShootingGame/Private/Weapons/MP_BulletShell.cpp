// Fill out your copyright notice in the Description page of Project Settings.


#include "Weapons/MP_BulletShell.h"
#include "Kismet/GameplayStatics.h"
#include "Sound/SoundCue.h"

AMP_BulletShell::AMP_BulletShell()
{
	PrimaryActorTick.bCanEverTick = false;

	BulletShellMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("BulletShellMesh"));
	SetRootComponent(BulletShellMesh);
	BulletShellMesh->SetCollisionResponseToChannel(ECollisionChannel::ECC_Camera, ECollisionResponse::ECR_Ignore);
	BulletShellMesh->SetCollisionResponseToChannel(ECollisionChannel::ECC_Pawn, ECollisionResponse::ECR_Ignore);
	BulletShellMesh->SetSimulatePhysics(true);
	BulletShellMesh->SetEnableGravity(true);
	BulletShellMesh->SetNotifyRigidBodyCollision(true);
	BulletShellMesh->SetUseCCD(true);
	EjectionImpulse = 8.f;
}

void AMP_BulletShell::BeginPlay()
{
	Super::BeginPlay();
	
	BulletShellMesh->AddImpulse(GetActorForwardVector() * EjectionImpulse);

	BulletShellMesh->OnComponentHit.AddUniqueDynamic(this, &ThisClass::OnHit);

	SetLifeSpan(3.f);
}

void AMP_BulletShell::OnHit(UPrimitiveComponent* HitComponent, AActor* OtherActor, UPrimitiveComponent* OtherComp, FVector NormalImpulse, const FHitResult& Hit)
{
	if (ShellSound)
	{
		UGameplayStatics::PlaySoundAtLocation(
			this,
			ShellSound,
			GetActorLocation()
		);
	}

	BulletShellMesh->SetNotifyRigidBodyCollision(false);
}

