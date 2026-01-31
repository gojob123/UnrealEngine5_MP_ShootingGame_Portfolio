// Fill out your copyright notice in the Description page of Project Settings.


#include "Characters/MP_PlayerAnimInstance.h"
#include "Characters/PlayerCharacter.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Kismet/KismetMathLibrary.h"
#include "Weapons/MP_WeaponBase.h"
#include "EnumClasses/CombatState.h"

void UMP_PlayerAnimInstance::NativeInitializeAnimation()
{
	Super::NativeInitializeAnimation();

	OwningCharacter = Cast<APlayerCharacter>(TryGetPawnOwner());
}

void UMP_PlayerAnimInstance::NativeUpdateAnimation(float DeltaSeconds)
{
	Super::NativeUpdateAnimation(DeltaSeconds);

	if (!OwningCharacter) return;

	GroundSpeed = OwningCharacter->GetVelocity().Size2D();

	bIsFalling = OwningCharacter->GetCharacterMovement()->IsFalling();

	bHasAcceleration = OwningCharacter->GetCharacterMovement()->GetCurrentAcceleration().SizeSquared2D() > 0.f;

	bEquippedWeapon = OwningCharacter->IsEquippedWeapon();

	EquippedWeapon = OwningCharacter->GetEquippedWeapon();

	bIsCrouched = OwningCharacter->bIsCrouched;

	bIsAiming = OwningCharacter->IsAiming();

	TurningInPlace = OwningCharacter->GetTurningInPlace();

	bRotateRootBone = OwningCharacter->GetRotateRootBone();

	bElimmed = OwningCharacter->GetElimmed();

	// Strafing
	FRotator AimRotation = OwningCharacter->GetBaseAimRotation();
	FRotator MovementRotation = UKismetMathLibrary::MakeRotFromX(OwningCharacter->GetVelocity());
	const FRotator Offset = UKismetMathLibrary::NormalizedDeltaRotator(MovementRotation, AimRotation);
	DeltaRotation = FMath::RInterpTo(DeltaRotation, Offset, DeltaSeconds, InterpSpeed);
	YawOffset = DeltaRotation.Yaw;

	// Leaning
	CharacterRotationLastFrame = CharacterRotation;
	CharacterRotation = OwningCharacter->GetActorRotation();
	const FRotator Delta = UKismetMathLibrary::NormalizedDeltaRotator(CharacterRotation, CharacterRotationLastFrame);
	const float Target = Delta.Yaw / DeltaSeconds;
	const float Interp = FMath::FInterpTo(Lean, Target, DeltaSeconds, InterpSpeed);
	Lean = FMath::Clamp(Interp, -90.f, 90.f);

	// AimOffset
	AO_Yaw = OwningCharacter->GetAO_Yaw();
	AO_Pitch = OwningCharacter->GetAO_Pitch();

	// FABRIK IK
	if (bEquippedWeapon && EquippedWeapon && EquippedWeapon->GetWeaponMesh() && OwningCharacter->GetMesh())
	{
		LeftHandTransform = EquippedWeapon->GetWeaponMesh()->GetSocketTransform(FName("LeftHandSocket"), RTS_World);
		FVector OutPosition;
		FRotator OutRotation;
		OwningCharacter->GetMesh()->TransformToBoneSpace(FName("hand_r"), LeftHandTransform.GetLocation(), FRotator::ZeroRotator, OutPosition, OutRotation);
		LeftHandTransform.SetLocation(OutPosition);
		LeftHandTransform.SetRotation(FQuat(OutRotation));

		if (OwningCharacter->IsLocallyControlled())
		{
			bLocallyControlled = true;
			FTransform RightHandTransform = EquippedWeapon->GetWeaponMesh()->GetSocketTransform(FName("hand_r"), RTS_World);
			FRotator LookAtRot = UKismetMathLibrary::FindLookAtRotation(
				RightHandTransform.GetLocation(),
				RightHandTransform.GetLocation() + (RightHandTransform.GetLocation() - OwningCharacter->GetHitTarget())
			);
			RightHandRotation = FMath::RInterpTo(RightHandRotation, LookAtRot, DeltaSeconds, 30.f);
		}		
	}

	// bUseFABRIK = false -> Reloading
	bUseFABRIK = OwningCharacter->GetCombatState() == ECombatState::ECS_Default;
	if (OwningCharacter->IsLocallyControlled() && OwningCharacter->GetCombatState() != ECombatState::ECS_ThrowingGrenade)
	{
		bUseFABRIK = !OwningCharacter->IsLocallyReloading();
	}
	bUseAimOffset = OwningCharacter->GetCombatState() == ECombatState::ECS_Default;
	bUseTransformRightHand = OwningCharacter->GetCombatState() == ECombatState::ECS_Default;
}