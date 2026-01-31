// Fill out your copyright notice in the Description page of Project Settings.


#include "Weapons/MP_HitScanWeapon.h"
#include "Engine/SkeletalMeshSocket.h"
#include "Characters/PlayerCharacter.h"
#include "Kismet/GameplayStatics.h"
#include "Particles/ParticleSystemComponent.h"
#include "Kismet/KismetMathLibrary.h"
#include "Components/MP_LagCompensationComponent.h"
#include "Controllers/MP_PlayerController.h"

#include "DrawDebugHelpers.h"

void AMP_HitScanWeapon::Fire(const FVector& HitTarget)
{
	Super::Fire(HitTarget);

	APawn* OwningPawn = Cast<APawn>(GetOwner());
	if (!OwningPawn) return;
	AController* OwningController = OwningPawn->GetController();

	const USkeletalMeshSocket* MuzzleFlashSocket = GetWeaponMesh()->GetSocketByName(FName("MuzzleFlash"));

	if (MuzzleFlashSocket)
	{
		FTransform SocketTransform = MuzzleFlashSocket->GetSocketTransform(GetWeaponMesh());
		FVector Start = SocketTransform.GetLocation();
		//FVector End = Start + (HitTarget - Start) * 1.25f;

		FHitResult HitResult;
		LineTraceHit(Start, HitTarget, HitResult);

		APlayerCharacter* DamagedCharacter = Cast<APlayerCharacter>(HitResult.GetActor());

		if (DamagedCharacter && OwningController)
		{
			bool bCauseAuthDamage = !bUseServerSideRewind || OwningPawn->IsLocallyControlled();
			if (HasAuthority() && bCauseAuthDamage)
			{
				const float DamageResult = HitResult.BoneName.ToString() == FString("head") ? HeadShotDamage : Damage;

				UGameplayStatics::ApplyDamage(
					DamagedCharacter,
					DamageResult,
					OwningController,
					this,
					UDamageType::StaticClass()
				);
			}
			
			if (!HasAuthority() && bUseServerSideRewind)
			{
				PlayerCharacter = !PlayerCharacter ? Cast<APlayerCharacter>(GetOwner()) : PlayerCharacter;
				PlayerController = !PlayerController ? Cast<AMP_PlayerController>(OwningController) : PlayerController;
				if (PlayerCharacter && PlayerController && PlayerCharacter->GetLagCompensationComponent() && PlayerCharacter->IsLocallyControlled())
				{
					PlayerCharacter->GetLagCompensationComponent()->ServerScoreRequest(
						DamagedCharacter,
						Start,
						HitResult.ImpactPoint,
						PlayerController->GetServerTime() - PlayerController->SingleTripTime
					);
				}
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
}

void AMP_HitScanWeapon::LineTraceHit(const FVector& TraceStart, const FVector& HitTarget, FHitResult& OutHit)
{
	UWorld* World = GetWorld();

	if (World)
	{
		FVector End = TraceStart + (HitTarget - TraceStart) * 1.25f;

		World->LineTraceSingleByChannel(
			OutHit,
			TraceStart,
			End,
			ECollisionChannel::ECC_Visibility
		);

		FVector BeamEnd = End;

		if (OutHit.bBlockingHit)
		{
			BeamEnd = OutHit.ImpactPoint;
		}
		else
		{
			OutHit.ImpactPoint = End;
		}

		if (BeamParticle)
		{
			UParticleSystemComponent* Beam = UGameplayStatics::SpawnEmitterAtLocation(
				World,
				BeamParticle,
				TraceStart,
				FRotator::ZeroRotator,
				true
			);

			if (Beam)
			{
				Beam->SetVectorParameter(FName("Target"), BeamEnd);
			}
		}
	}
}

FVector AMP_HitScanWeapon::TraceEndWithScatter(const FVector& HitTarget)
{
	const USkeletalMeshSocket* MuzzleFlashSocket = GetWeaponMesh()->GetSocketByName(FName("MuzzleFlash"));
	if (!MuzzleFlashSocket) return FVector();

	const FTransform SocketTransform = MuzzleFlashSocket->GetSocketTransform(GetWeaponMesh());
	const FVector TraceStart = SocketTransform.GetLocation();

	const FVector ToTargetNormalized = (HitTarget - TraceStart).GetSafeNormal();
	const FVector SphereCenter = TraceStart + ToTargetNormalized * DistanceToSphere;

	const FVector RandVec = UKismetMathLibrary::RandomUnitVector() * FMath::FRandRange(0.f, SphereRadius);
	const FVector EndLoc = SphereCenter + RandVec;
	const FVector ToEndLoc = EndLoc - TraceStart;

	/*DrawDebugSphere(GetWorld(), SphereCenter, SphereRadius, 12, FColor::Red, true);
	DrawDebugSphere(GetWorld(), EndLoc, 4.f, 12, FColor::Orange, true);
	DrawDebugLine(GetWorld(), TraceStart, FVector(TraceStart + ToEndLoc * TRACE_LENGTH / ToEndLoc.Size()), FColor::Cyan, true);*/

	return FVector(TraceStart + ToEndLoc * TRACE_LENGTH / ToEndLoc.Size());
}