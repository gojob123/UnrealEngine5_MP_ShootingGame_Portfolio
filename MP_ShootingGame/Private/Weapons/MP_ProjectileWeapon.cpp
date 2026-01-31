// Fill out your copyright notice in the Description page of Project Settings.


#include "Weapons/MP_ProjectileWeapon.h"
#include "Engine/SkeletalMeshSocket.h"
#include "Weapons/MP_Projectile.h"

void AMP_ProjectileWeapon::Fire(const FVector& HitTarget)
{
	Super::Fire(HitTarget);

	// Spawn Projectile
	const USkeletalMeshSocket* MuzzleFlashSocket = GetWeaponMesh()->GetSocketByName(FName("MuzzleFlash"));
	APawn* InstigatorPawn = Cast<APawn>(GetOwner());
	UWorld* World = GetWorld();

	if (MuzzleFlashSocket && World && ProjectileClass && SSR_ProjectileClass)
	{
		FTransform SocketTransform = MuzzleFlashSocket->GetSocketTransform(GetWeaponMesh());
		FVector ToTarget = HitTarget - SocketTransform.GetLocation();

		FActorSpawnParameters Params;
		Params.Owner = GetOwner();
		Params.Instigator = InstigatorPawn;

		AMP_Projectile* SpawnedProjectile = nullptr;

		if (bUseServerSideRewind)
		{
			if (InstigatorPawn->HasAuthority())
			{
				if (InstigatorPawn->IsLocallyControlled())  // Server + LocallyControlled
				{
					SpawnedProjectile = World->SpawnActor<AMP_Projectile>(ProjectileClass, SocketTransform.GetLocation(), ToTarget.Rotation(), Params);
					SpawnedProjectile->bUseServerSideRewind = false;
					SpawnedProjectile->Damage = Damage;
					SpawnedProjectile->HeadShotDamage = HeadShotDamage;
				}
				else  // Server + !LocallyControlled
				{
					SpawnedProjectile = World->SpawnActor<AMP_Projectile>(SSR_ProjectileClass, SocketTransform.GetLocation(), ToTarget.Rotation(), Params);
					SpawnedProjectile->bUseServerSideRewind = true;
				}
			}
			else
			{
				if (InstigatorPawn->IsLocallyControlled())  // Client + LocallyControlled
				{
					SpawnedProjectile = World->SpawnActor<AMP_Projectile>(SSR_ProjectileClass, SocketTransform.GetLocation(), ToTarget.Rotation(), Params);
					SpawnedProjectile->bUseServerSideRewind = true;
					SpawnedProjectile->TraceStart = SocketTransform.GetLocation();
					SpawnedProjectile->InitialVelocity = SpawnedProjectile->GetActorForwardVector() * SpawnedProjectile->InitialSpeed;
				}
				else  // Client + !LocallyControlled
				{
					SpawnedProjectile = World->SpawnActor<AMP_Projectile>(SSR_ProjectileClass, SocketTransform.GetLocation(), ToTarget.Rotation(), Params);
					SpawnedProjectile->bUseServerSideRewind = false;
				}
			}
		}
		else
		{
			if (InstigatorPawn->HasAuthority())
			{
				SpawnedProjectile = World->SpawnActor<AMP_Projectile>(ProjectileClass, SocketTransform.GetLocation(), ToTarget.Rotation(), Params);
				SpawnedProjectile->bUseServerSideRewind = false;
				SpawnedProjectile->Damage = Damage;
				SpawnedProjectile->HeadShotDamage = HeadShotDamage;
			}
		}
	}
}
