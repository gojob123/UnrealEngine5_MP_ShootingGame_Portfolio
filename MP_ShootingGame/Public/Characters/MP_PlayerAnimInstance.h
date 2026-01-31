// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Animation/AnimInstance.h"
#include "EnumClasses/TurningInPlace.h"
#include "MP_PlayerAnimInstance.generated.h"

class APlayerCharacter;
class AMP_WeaponBase;

/**
 * 
 */
UCLASS()
class MP_SHOOTINGGAME_API UMP_PlayerAnimInstance : public UAnimInstance
{
	GENERATED_BODY()

public:
	virtual void NativeInitializeAnimation() override;

	virtual void NativeUpdateAnimation(float DeltaSeconds) override;

private:
	UPROPERTY(BlueprintReadOnly, Category = "AnimData", meta = (AllowPrivateAccess = "true"))
	APlayerCharacter* OwningCharacter;
	
	UPROPERTY(BlueprintReadOnly, Category = "AnimData", meta = (AllowPrivateAccess = "true"))
	float GroundSpeed;

	UPROPERTY(BlueprintReadOnly, Category = "AnimData", meta = (AllowPrivateAccess = "true"))
	bool bIsFalling;

	UPROPERTY(BlueprintReadOnly, Category = "AnimData", meta = (AllowPrivateAccess = "true"))
	bool bHasAcceleration;

	UPROPERTY(BlueprintReadOnly, Category = "AnimData", meta = (AllowPrivateAccess = "true"))
	bool bEquippedWeapon;

	AMP_WeaponBase* EquippedWeapon;

	UPROPERTY(BlueprintReadOnly, Category = "AnimData", meta = (AllowPrivateAccess = "true"))
	bool bIsCrouched;

	UPROPERTY(BlueprintReadOnly, Category = "AnimData", meta = (AllowPrivateAccess = "true"))
	bool bIsAiming;

	UPROPERTY(BlueprintReadOnly, Category = "AnimData", meta = (AllowPrivateAccess = "true"))
	float YawOffset;

	UPROPERTY(BlueprintReadOnly, Category = "AnimData", meta = (AllowPrivateAccess = "true"))
	float Lean;

	float InterpSpeed = 6.f;

	FRotator DeltaRotation;

	FRotator CharacterRotationLastFrame;
	FRotator CharacterRotation;

	UPROPERTY(BlueprintReadOnly, Category = "AnimData", meta = (AllowPrivateAccess = "true"))
	float AO_Yaw;

	UPROPERTY(BlueprintReadOnly, Category = "AnimData", meta = (AllowPrivateAccess = "true"))
	float AO_Pitch;

	UPROPERTY(BlueprintReadOnly, Category = "AnimData", meta = (AllowPrivateAccess = "true"))
	FTransform LeftHandTransform;

	UPROPERTY(BlueprintReadOnly, Category = "AnimData", meta = (AllowPrivateAccess = "true"))
	ETurningInPlace TurningInPlace;

	UPROPERTY(BlueprintReadOnly, Category = "AnimData", meta = (AllowPrivateAccess = "true"))
	FRotator RightHandRotation;

	UPROPERTY(BlueprintReadOnly, Category = "AnimData", meta = (AllowPrivateAccess = "true"))
	bool bLocallyControlled;

	UPROPERTY(BlueprintReadOnly, Category = "AnimData", meta = (AllowPrivateAccess = "true"))
	bool bRotateRootBone;

	UPROPERTY(BlueprintReadOnly, Category = "AnimData", meta = (AllowPrivateAccess = "true"))
	bool bElimmed;

	UPROPERTY(BlueprintReadOnly, Category = "AnimData", meta = (AllowPrivateAccess = "true"))
	bool bUseFABRIK;

	UPROPERTY(BlueprintReadOnly, Category = "AnimData", meta = (AllowPrivateAccess = "true"))
	bool bUseAimOffset;

	UPROPERTY(BlueprintReadOnly, Category = "AnimData", meta = (AllowPrivateAccess = "true"))
	bool bUseTransformRightHand;

};
