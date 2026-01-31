// Fill out your copyright notice in the Description page of Project Settings.


#include "Weapons/MP_RocketMovementComponent.h"

UProjectileMovementComponent::EHandleBlockingHitResult UMP_RocketMovementComponent::HandleBlockingHit(const FHitResult& Hit, float TimeTick, const FVector& MoveDelta, float& SubTickTimeRemaining)
{
	Super::HandleBlockingHit(Hit, TimeTick, MoveDelta, SubTickTimeRemaining);

	return EHandleBlockingHitResult::AdvanceNextSubstep;
}

void UMP_RocketMovementComponent::HandleImpact(const FHitResult& Hit, float TimeSlice, const FVector& MoveDelta)
{

}