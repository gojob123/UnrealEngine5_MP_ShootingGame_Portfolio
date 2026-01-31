// Fill out your copyright notice in the Description page of Project Settings.


#include "Pickups/MP_PickupSpeedBuff.h"
#include "Characters/PlayerCharacter.h"
#include "Components/MP_BuffComponent.h"

AMP_PickupSpeedBuff::AMP_PickupSpeedBuff()
{
	bReplicates = true;
}

void AMP_PickupSpeedBuff::OnSphereOverlap(UPrimitiveComponent* OverlappedComponent, AActor* OtherActor, UPrimitiveComponent* OtherComp, int32 OtherBodyIndex, bool bFromSweep, const FHitResult& SweepResult)
{
	Super::OnSphereOverlap(OverlappedComponent, OtherActor, OtherComp, OtherBodyIndex, bFromSweep, SweepResult);

	APlayerCharacter* PlayerCharacter = Cast<APlayerCharacter>(OtherActor);
	if (PlayerCharacter)
	{
		PlayerCharacter->GetBuffComponent()->BuffSpeed(BuffBaseSpeed, BuffCrouchSpeed, BuffTime);
	}

	Destroy();
}