// Fill out your copyright notice in the Description page of Project Settings.


#include "Pickups/MP_PickupJumpBuff.h"
#include "Characters/PlayerCharacter.h"
#include "Components/MP_BuffComponent.h"

AMP_PickupJumpBuff::AMP_PickupJumpBuff()
{
	bReplicates = true;
}

void AMP_PickupJumpBuff::OnSphereOverlap(UPrimitiveComponent* OverlappedComponent, AActor* OtherActor, UPrimitiveComponent* OtherComp, int32 OtherBodyIndex, bool bFromSweep, const FHitResult& SweepResult)
{
	Super::OnSphereOverlap(OverlappedComponent, OtherActor, OtherComp, OtherBodyIndex, bFromSweep, SweepResult);

	APlayerCharacter* PlayerCharacter = Cast<APlayerCharacter>(OtherActor);
	if (PlayerCharacter)
	{
		PlayerCharacter->GetBuffComponent()->BuffJump(BuffJumpPower, BuffTime);
	}

	Destroy();
}