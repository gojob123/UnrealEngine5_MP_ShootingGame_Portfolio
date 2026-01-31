// Fill out your copyright notice in the Description page of Project Settings.


#include "Pickups/MP_PickupAmmo.h"
#include "Characters/PlayerCharacter.h"
#include "Components/MP_CombatComponent.h"

void AMP_PickupAmmo::OnSphereOverlap(UPrimitiveComponent* OverlappedComponent, AActor* OtherActor, UPrimitiveComponent* OtherComp, int32 OtherBodyIndex, bool bFromSweep, const FHitResult& SweepResult)
{
	Super::OnSphereOverlap(OverlappedComponent, OtherActor, OtherComp, OtherBodyIndex, bFromSweep, SweepResult);

	APlayerCharacter* PlayerCharacter = Cast<APlayerCharacter>(OtherActor);
	if (PlayerCharacter)
	{
		UMP_CombatComponent* Combat = PlayerCharacter->GetCombatComponent();

		if (Combat)
		{
			Combat->PickupAmmo(WeaponType, AmmoAmount);
		}
	}

	Destroy();
}