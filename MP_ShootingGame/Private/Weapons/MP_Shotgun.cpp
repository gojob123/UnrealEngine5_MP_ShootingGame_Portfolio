// Fill out your copyright notice in the Description page of Project Settings.


#include "Weapons/MP_Shotgun.h"
#include "Engine/SkeletalMeshSocket.h"
#include "Characters/PlayerCharacter.h"
#include "Kismet/GameplayStatics.h"
#include "Particles/ParticleSystemComponent.h"
#include "Kismet/KismetMathLibrary.h"
#include "Components/MP_LagCompensationComponent.h"
#include "Controllers/MP_PlayerController.h"

void AMP_Shotgun::FireShotgun(const TArray<FVector_NetQuantize>& HitTargets)
{
	AMP_WeaponBase::Fire(FVector());

	APawn* OwningPawn = Cast<APawn>(GetOwner());
	if (!OwningPawn) return;
	AController* OwningController = OwningPawn->GetController();

	const USkeletalMeshSocket* MuzzleFlashSocket = GetWeaponMesh()->GetSocketByName(FName("MuzzleFlash"));

	if (MuzzleFlashSocket)
	{
		const FTransform SocketTransform = MuzzleFlashSocket->GetSocketTransform(GetWeaponMesh());
		const FVector Start = SocketTransform.GetLocation();

		TMap<APlayerCharacter*, int32> HitMap;
		TMap<APlayerCharacter*, int32> HeadShotHitMap;

		for (auto HitTarget : HitTargets)
		{
			FHitResult HitResult;
			LineTraceHit(Start, HitTarget, HitResult);

			APlayerCharacter* DamagedCharacter = Cast<APlayerCharacter>(HitResult.GetActor());

			if (DamagedCharacter)
			{
				const bool bHeadShot = HitResult.BoneName.ToString() == FString("head");

				if (bHeadShot)
				{
					if (HeadShotHitMap.Contains(DamagedCharacter)) HeadShotHitMap[DamagedCharacter]++;
					else HeadShotHitMap.Emplace(DamagedCharacter, 1);
				}
				else
				{
					if (HitMap.Contains(DamagedCharacter)) HitMap[DamagedCharacter]++;
					else HitMap.Emplace(DamagedCharacter, 1);
				}
			}

			if (ImpactParticle)
			{
				UGameplayStatics::SpawnEmitterAtLocation(
					GetWorld(),
					ImpactParticle,
					HitResult.ImpactPoint,
					HitResult.ImpactNormal.Rotation()
				);
			}
		}

		TArray<APlayerCharacter*> HitCharacters;
		TMap<APlayerCharacter*, float> DamageMap;

		// Total HeadShot Damage
		for (auto HeadShotHit : HeadShotHitMap)
		{
			if (HeadShotHit.Key)
			{
				DamageMap.Emplace(HeadShotHit.Key, HeadShotHit.Value * HeadShotDamage);

				HitCharacters.AddUnique(HeadShotHit.Key);
			}
		}
		// Total BodyShot Damage
		for (auto Hit : HitMap)
		{
			if (Hit.Key)
			{
				if (DamageMap.Contains(Hit.Key)) DamageMap[Hit.Key] += Hit.Value * Damage;
				else DamageMap.Emplace(Hit.Key, Hit.Value * Damage);

				HitCharacters.AddUnique(Hit.Key);
			}
		}

		// Apply Damage
		for (auto DamagePair : DamageMap)
		{
			if (DamagePair.Key && OwningController)
			{
				bool bCauseAuthDamage = !bUseServerSideRewind || OwningPawn->IsLocallyControlled();
				if (HasAuthority() && bCauseAuthDamage)
				{
					UGameplayStatics::ApplyDamage(
						DamagePair.Key,
						DamagePair.Value,
						OwningController,
						this,
						UDamageType::StaticClass()
					);
				}
			}
		}

		if (!HasAuthority() && bUseServerSideRewind)
		{
			PlayerCharacter = !PlayerCharacter ? Cast<APlayerCharacter>(GetOwner()) : PlayerCharacter;
			PlayerController = !PlayerController ? Cast<AMP_PlayerController>(OwningController) : PlayerController;
			if (PlayerCharacter && PlayerController && PlayerCharacter->GetLagCompensationComponent() && PlayerCharacter->IsLocallyControlled())
			{
				PlayerCharacter->GetLagCompensationComponent()->ShotgunServerScoreRequest(
					HitCharacters,
					Start, 
					HitTargets, 
					PlayerController->GetServerTime() - PlayerController->SingleTripTime
				);
			}
		}
	}
}

void AMP_Shotgun::ShotgunTraceEndWithScatter(const FVector& HitTarget, TArray<FVector_NetQuantize>& HitTargets)
{
	const USkeletalMeshSocket* MuzzleFlashSocket = GetWeaponMesh()->GetSocketByName(FName("MuzzleFlash"));
	if (!MuzzleFlashSocket) return;

	const FTransform SocketTransform = MuzzleFlashSocket->GetSocketTransform(GetWeaponMesh());
	const FVector TraceStart = SocketTransform.GetLocation();

	const FVector ToTargetNormalized = (HitTarget - TraceStart).GetSafeNormal();
	const FVector SphereCenter = TraceStart + ToTargetNormalized * DistanceToSphere;

	for (int32 i = 0; i < NumberOfPellets; i++)
	{
		const FVector RandVec = UKismetMathLibrary::RandomUnitVector() * FMath::FRandRange(0.f, SphereRadius);
		const FVector EndLoc = SphereCenter + RandVec;
		FVector ToEndLoc = EndLoc - TraceStart;
		ToEndLoc = FVector(TraceStart + ToEndLoc * TRACE_LENGTH / ToEndLoc.Size());

		HitTargets.Add(ToEndLoc);
	}
}