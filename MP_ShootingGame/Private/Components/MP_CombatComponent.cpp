// Fill out your opyright notice in the Description page of Project Settings.


#include "Components/MP_CombatComponent.h"
#include "Weapons/MP_WeaponBase.h"
#include "Characters/PlayerCharacter.h"
#include "Engine/SkeletalMeshSocket.h"
#include "Components/SphereComponent.h"
#include "Net/UnrealNetwork.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Kismet/GameplayStatics.h"
#include "DrawDebugHelpers.h"
#include "Controllers/MP_PlayerController.h"
#include "Camera/CameraComponent.h"
#include "Sound/SoundCue.h"
#include "Weapons/MP_Projectile.h"
#include "Weapons/MP_HitScanWeapon.h"
#include "Weapons/MP_Shotgun.h"

UMP_CombatComponent::UMP_CombatComponent()
{
	PrimaryComponentTick.bCanEverTick = true;

	BaseWalkSpeed = 600.f;
	AimWalkSpeed = 400.f;

	CrosshairsDefaultSpread = 0.5f;
}

void UMP_CombatComponent::BeginPlay()
{
	Super::BeginPlay();

	if (PlayerCharacter)
	{
		PlayerCharacter->GetCharacterMovement()->MaxWalkSpeed = BaseWalkSpeed;

		if (PlayerCharacter->GetFollowCamera())
		{
			DefaultFOV = PlayerCharacter->GetFollowCamera()->FieldOfView;
			CurrentFOV = DefaultFOV;
		}

		if (PlayerCharacter->HasAuthority())
		{
			InitCarriedAmmo();
		}
	}
}

void UMP_CombatComponent::TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);

	if (PlayerCharacter && PlayerCharacter->IsLocallyControlled())
	{
		FHitResult HitResult;
		LineTraceUnderCrosshair(HitResult);
		HitTargets = HitResult.ImpactPoint;

		SetCrosshairs(DeltaTime);
		InterpFOV(DeltaTime);
	}
}

void UMP_CombatComponent::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);

	DOREPLIFETIME(ThisClass, EquippedWeapon);
	DOREPLIFETIME(ThisClass, bIsAiming);
	DOREPLIFETIME_CONDITION(ThisClass, CarriedAmmo, COND_OwnerOnly);
	DOREPLIFETIME(ThisClass, CombatState);
	DOREPLIFETIME(ThisClass, Grenades);
}

void UMP_CombatComponent::SetCrosshairs(float DeltaTime)
{
	if (!PlayerCharacter || !PlayerCharacter->Controller) return;

	PlayerController = !PlayerController ? Cast<AMP_PlayerController>(PlayerCharacter->Controller) : PlayerController;

	if (PlayerController)
	{
		MainHUD = !MainHUD ? Cast<AMP_MainHUD>(PlayerController->GetHUD()) : MainHUD;
		if (MainHUD)
		{
			if (EquippedWeapon)
			{
				Crosshairs.CrosshairsCenter = EquippedWeapon->CrosshairsCenter;
				Crosshairs.CrosshairsTop = EquippedWeapon->CrosshairsTop;
				Crosshairs.CrosshairsBottom = EquippedWeapon->CrosshairsBottom;
				Crosshairs.CrosshairsRight = EquippedWeapon->CrosshairsRight;
				Crosshairs.CrosshairsLeft = EquippedWeapon->CrosshairsLeft;
			}
			else
			{
				Crosshairs.CrosshairsCenter = nullptr;
				Crosshairs.CrosshairsTop = nullptr;
				Crosshairs.CrosshairsBottom = nullptr;
				Crosshairs.CrosshairsRight = nullptr;
				Crosshairs.CrosshairsLeft = nullptr;
			}

			// MoveSpread
			FVector2D WalkSpeedRange(0.f, PlayerCharacter->GetCharacterMovement()->MaxWalkSpeed);
			FVector2D ClampedRange(0.f, 1.f);
			float Speed = PlayerCharacter->GetVelocity().Size2D();
			
			CrosshairsMoveSpread = FMath::GetMappedRangeValueClamped(WalkSpeedRange, ClampedRange, Speed);

			// JumpSpread
			if (PlayerCharacter->GetCharacterMovement()->IsFalling())
			{
				CrosshairsJumpSpread = FMath::FInterpTo(CrosshairsJumpSpread, 2.5f, DeltaTime, 2.5f);
			}
			else
			{
				CrosshairsJumpSpread = FMath::FInterpTo(CrosshairsJumpSpread, 0.f, DeltaTime, 30.f);
			}

			// AimSpread
			if (bIsAiming)
			{
				CrosshairsAimSpread = FMath::FInterpTo(CrosshairsAimSpread, 0.6f, DeltaTime, 30.f);
			}
			else
			{
				CrosshairsAimSpread = FMath::FInterpTo(CrosshairsAimSpread, 0.f, DeltaTime, 30.f);
			}

			// FireSpread
			CrosshairsFireSpread = FMath::FInterpTo(CrosshairsFireSpread, 0.f, DeltaTime, 40.f);

			Crosshairs.CrosshairsSpread = CrosshairsDefaultSpread + CrosshairsMoveSpread + CrosshairsJumpSpread - CrosshairsAimSpread + CrosshairsFireSpread;

			MainHUD->SetCrosshairsHUD(Crosshairs);
		}
	}
}

void UMP_CombatComponent::SetAiming(bool bAiming)
{
	if (!PlayerCharacter || !EquippedWeapon) return;

	bIsAiming = bAiming;
	ServerSetAiming(bAiming);
	if (PlayerCharacter)
	{
		PlayerCharacter->GetCharacterMovement()->MaxWalkSpeed = bIsAiming ? AimWalkSpeed : BaseWalkSpeed;
	}

	if (PlayerCharacter->IsLocallyControlled() && EquippedWeapon->GetWeaponType() == EWeaponType::EWT_Sniper)
	{
		PlayerCharacter->ShowScopeWidget(bAiming);
	}

	if (PlayerCharacter->IsLocallyControlled())
	{
		bAimButtonPressed = bAiming;
	}
}

void UMP_CombatComponent::Fire(bool bPressed)
{
	bFirePressed = bPressed;

	if (bFirePressed)
	{
		FireFunction();
	}	
}

void UMP_CombatComponent::FireFunction()
{
	if (!EquippedWeapon) return;

	if ((bCanFire && HasAmmo() && CombatState == ECombatState::ECS_Default && !bLocallyReloading) || 
		(bCanFire && HasAmmo() && CombatState == ECombatState::ECS_Reloading && EquippedWeapon->GetWeaponType() == EWeaponType::EWT_Shotgun))
	{
		bCanFire = false;

		switch (EquippedWeapon->FireType)
		{
		case EFireType::EFT_Projectile:
			FireProjectileWeapon();
			break;
		case EFireType::EFT_HitScan:
			FireHitScanWeapon();
			break;
		case EFireType::EFT_Shotgun:
			FireShotgun();
			break;
		}

		CrosshairsFireSpread = 0.5f;

		StartFireTimer();
	}
}

void UMP_CombatComponent::FireProjectileWeapon()
{
	if (EquippedWeapon && PlayerCharacter)
	{
		if (!PlayerCharacter->HasAuthority()) LocalFire(HitTargets);
		ServerFire(HitTargets, EquippedWeapon->FireDelay);
	}
}

void UMP_CombatComponent::FireHitScanWeapon()
{
	HitScanWeapon = !HitScanWeapon ? Cast<AMP_HitScanWeapon>(EquippedWeapon) : HitScanWeapon;

	if (HitScanWeapon && PlayerCharacter)
	{
		HitTargets = HitScanWeapon->bUseScatter ? HitScanWeapon->TraceEndWithScatter(HitTargets) : HitTargets;

		if (!PlayerCharacter->HasAuthority()) LocalFire(HitTargets);
		ServerFire(HitTargets, EquippedWeapon->FireDelay);
	}
}

void UMP_CombatComponent::FireShotgun()
{
	AMP_Shotgun* Shotgun = Cast<AMP_Shotgun>(EquippedWeapon);
	if (Shotgun && PlayerCharacter)
	{
		TArray<FVector_NetQuantize> TraceHitTargets;
		Shotgun->ShotgunTraceEndWithScatter(HitTargets, TraceHitTargets);
		if (!PlayerCharacter->HasAuthority()) LocalShotgunFire(TraceHitTargets);
		ServerShotgunFire(TraceHitTargets, EquippedWeapon->FireDelay);
	}
}

void UMP_CombatComponent::ServerFire_Implementation(const FVector_NetQuantize& HitTarget, float FireDelay)
{
	MulticastFire(HitTarget);
}

bool UMP_CombatComponent::ServerFire_Validate(const FVector_NetQuantize& HitTarget, float FireDelay)
{
	if (EquippedWeapon)
	{
		bool bNearlyEqual = FMath::IsNearlyEqual(EquippedWeapon->FireDelay, FireDelay, 0.001f);
		return bNearlyEqual;
	}
	return true;
}

void UMP_CombatComponent::MulticastFire_Implementation(const FVector_NetQuantize& HitTarget)
{
	if (PlayerCharacter && PlayerCharacter->IsLocallyControlled() && !PlayerCharacter->HasAuthority()) return;
	LocalFire(HitTarget);
}

void UMP_CombatComponent::ServerShotgunFire_Implementation(const TArray<FVector_NetQuantize>& HitTarget, float FireDelay)
{
	MulticastShotgunFire(HitTarget);
}

bool UMP_CombatComponent::ServerShotgunFire_Validate(const TArray<FVector_NetQuantize>& HitTarget, float FireDelay)
{
	if (EquippedWeapon)
	{
		bool bNearlyEqual = FMath::IsNearlyEqual(EquippedWeapon->FireDelay, FireDelay, 0.001f);
		return bNearlyEqual;
	}
	return true;
}

void UMP_CombatComponent::MulticastShotgunFire_Implementation(const TArray<FVector_NetQuantize>& HitTarget)
{
	if (PlayerCharacter && PlayerCharacter->IsLocallyControlled() && !PlayerCharacter->HasAuthority()) return;
	LocalShotgunFire(HitTarget);
}

void UMP_CombatComponent::LocalFire(const FVector_NetQuantize& HitTarget)
{
	if (!EquippedWeapon) return;

	if (PlayerCharacter)
	{
		PlayerCharacter->PlayFireMontage(bIsAiming);
		EquippedWeapon->Fire(HitTarget);
	}
}

void UMP_CombatComponent::LocalShotgunFire(const TArray<FVector_NetQuantize>& HitTarget)
{
	AMP_Shotgun* Shotgun = Cast<AMP_Shotgun>(EquippedWeapon);
	
	if (!Shotgun || !PlayerCharacter) return;

	if (CombatState == ECombatState::ECS_Reloading || CombatState == ECombatState::ECS_Default)
	{
		bLocallyReloading = false;
		PlayerCharacter->PlayFireMontage(bIsAiming);
		Shotgun->FireShotgun(HitTarget);
		CombatState = ECombatState::ECS_Default;
	}
}

void UMP_CombatComponent::StartFireTimer()
{
	if (!EquippedWeapon || !PlayerCharacter) return;

	PlayerCharacter->GetWorldTimerManager().SetTimer(FireTimer, this, &ThisClass::FireTimerFinished, EquippedWeapon->FireDelay);
}

void UMP_CombatComponent::FireTimerFinished()
{
	if (!EquippedWeapon) return;

	bCanFire = true;
	if (bFirePressed && EquippedWeapon->bAutomatic)
	{
		FireFunction();
	}

	if (EquippedWeapon->IsAmmoEmpty())
	{
		Reload();
	}
}

void UMP_CombatComponent::HandleReload()
{
	if (PlayerCharacter)
	{
		PlayerCharacter->PlayReloadMontage();
	}
}

void UMP_CombatComponent::Reload()
{
	if (!EquippedWeapon || EquippedWeapon->IsAmmoFull()) return;

	if (CarriedAmmo > 0 && CombatState == ECombatState::ECS_Default && !bLocallyReloading)
	{
		ServerReload();
		HandleReload();
		bLocallyReloading = true;
	}
}

void UMP_CombatComponent::ServerReload_Implementation()
{
	if (!PlayerCharacter) return;

	CombatState = ECombatState::ECS_Reloading;

	if (!PlayerCharacter->IsLocallyControlled())
	{
		HandleReload();
	}
}

void UMP_CombatComponent::OnRep_CombatState()
{
	switch (CombatState)
	{
	case ECombatState::ECS_Reloading:
		if (PlayerCharacter && !PlayerCharacter->IsLocallyControlled())
		{
			HandleReload();
		}
		break;
	case ECombatState::ECS_Default:
		if (bFirePressed)
		{
			FireFunction();
		}
		break;
	case ECombatState::ECS_ThrowingGrenade:
		if (PlayerCharacter && !PlayerCharacter->IsLocallyControlled())
		{
			PlayerCharacter->PlayThrowGrenadeMontage();
			AttachActorToLeftHand(EquippedWeapon);
			ShowAttachedGrenade(true);
		}
		break;
	}
}

void UMP_CombatComponent::FinishReload()
{
	if (!PlayerCharacter) return;

	bLocallyReloading = false;

	if (PlayerCharacter->HasAuthority())
	{
		CombatState = ECombatState::ECS_Default;

		UpdateReloadAmmo();
	}

	if (bFirePressed)
	{
		FireFunction();
	}
}

void UMP_CombatComponent::UpdateReloadAmmo()
{
	int32 ReloadAmmo = AmountToReload();

	if (CarriedAmmoMap.Contains(EquippedWeapon->GetWeaponType()))
	{
		CarriedAmmoMap[EquippedWeapon->GetWeaponType()] -= ReloadAmmo;
		CarriedAmmo = CarriedAmmoMap[EquippedWeapon->GetWeaponType()];
	}

	EquippedWeapon->AddReloadAmmo(ReloadAmmo);
	PlayerController = !PlayerController ? Cast<AMP_PlayerController>(PlayerCharacter->GetController()) : PlayerController;

	if (PlayerController)
	{
		PlayerController->SetHUDCarriedAmmo(CarriedAmmo);
	}
}

void UMP_CombatComponent::UpdateShotgunReloadAmmo()
{
	if (CarriedAmmoMap.Contains(EquippedWeapon->GetWeaponType()))
	{
		CarriedAmmoMap[EquippedWeapon->GetWeaponType()] -= 1;
		CarriedAmmo = CarriedAmmoMap[EquippedWeapon->GetWeaponType()];
	}

	EquippedWeapon->AddReloadAmmo(1);
	PlayerController = !PlayerController ? Cast<AMP_PlayerController>(PlayerCharacter->GetController()) : PlayerController;

	if (PlayerController)
	{
		PlayerController->SetHUDCarriedAmmo(CarriedAmmo);
	}

	bCanFire = true;

	if (EquippedWeapon->IsAmmoFull() || CarriedAmmo == 0)
	{
		JumpToShotgunEnd();
	}
}

void UMP_CombatComponent::ThrowGrenade()
{
	if (Grenades == 0) return;

	if (CombatState != ECombatState::ECS_Default || !EquippedWeapon) return;

	CombatState = ECombatState::ECS_ThrowingGrenade;

	if (PlayerCharacter)
	{
		PlayerCharacter->PlayThrowGrenadeMontage();
		AttachActorToLeftHand(EquippedWeapon);
		ShowAttachedGrenade(true);
	}
	
	// Server는 이미 동작함
	if (PlayerCharacter && !PlayerCharacter->HasAuthority())
	{
		ServerThrowGrenade();
	}

	// Server HUD 갱신
	if (PlayerCharacter && PlayerCharacter->HasAuthority())
	{
		Grenades = FMath::Clamp(Grenades - 1, 0, MaxGrenades);
		UpdateHUDGrenades();
	}
}

void UMP_CombatComponent::ServerThrowGrenade_Implementation()
{
	if (Grenades == 0) return;

	CombatState = ECombatState::ECS_ThrowingGrenade;

	if (PlayerCharacter)
	{
		PlayerCharacter->PlayThrowGrenadeMontage();
		AttachActorToLeftHand(EquippedWeapon);
		ShowAttachedGrenade(true);
	}

	Grenades = FMath::Clamp(Grenades - 1, 0, MaxGrenades);
	UpdateHUDGrenades();
}

void UMP_CombatComponent::ThrowGrenadeFinished()
{
	CombatState = ECombatState::ECS_Default;
	AttachActorToRightHand(EquippedWeapon);
}

void UMP_CombatComponent::ShowAttachedGrenade(bool bShow)
{
	if (PlayerCharacter && PlayerCharacter->GetAttachedGrenade())
	{
		PlayerCharacter->GetAttachedGrenade()->SetVisibility(bShow);
	}
}

void UMP_CombatComponent::LaunchGrenade()
{
	ShowAttachedGrenade(false);

	if (PlayerCharacter && PlayerCharacter->IsLocallyControlled())
	{
		ServerLaunchGrenade(HitTargets);
	}
}

void UMP_CombatComponent::ServerLaunchGrenade_Implementation(const FVector_NetQuantize& Target)
{
	if (PlayerCharacter && GrenadeClass && PlayerCharacter->GetAttachedGrenade())
	{
		const FVector StartLocation = PlayerCharacter->GetAttachedGrenade()->GetComponentLocation();
		FVector ToTarget = Target - StartLocation;

		FActorSpawnParameters Params;
		Params.Owner = PlayerCharacter;
		Params.Instigator = PlayerCharacter;

		UWorld* World = GetWorld();

		if (World)
		{
			World->SpawnActor<AMP_Projectile>(
				GrenadeClass,
				StartLocation,
				ToTarget.Rotation(),
				Params
			);
		}
	}
}

void UMP_CombatComponent::OnRep_Grenades()
{
	UpdateHUDGrenades();
}

void UMP_CombatComponent::UpdateHUDGrenades()
{
	PlayerController = !PlayerController ? Cast<AMP_PlayerController>(PlayerCharacter->GetController()) : PlayerController;

	if (PlayerController)
	{
		PlayerController->SetHUDGrenades(Grenades);
	}
}

void UMP_CombatComponent::JumpToShotgunEnd()
{
	UAnimInstance* AnimInstance = PlayerCharacter->GetMesh()->GetAnimInstance();

	if (AnimInstance && PlayerCharacter->GetReloadAnimMontage())
	{
		AnimInstance->Montage_JumpToSection(FName("ShotgunEnd"));
	}
}

void UMP_CombatComponent::PickupAmmo(EWeaponType WeaponType, int32 AmmoAmount)
{
	if (CarriedAmmoMap.Contains(WeaponType))
	{
		CarriedAmmoMap[WeaponType] += AmmoAmount;

		// 무기를 들고 있을 때만 HUD 업데이트
		if (EquippedWeapon)
		{
			CarriedAmmo = CarriedAmmoMap[EquippedWeapon->GetWeaponType()];

			PlayerController = !PlayerController ? Cast<AMP_PlayerController>(PlayerCharacter->GetController()) : PlayerController;

			if (PlayerController)
			{
				PlayerController->SetHUDCarriedAmmo(CarriedAmmo);
			}
		}
	}
}

int32 UMP_CombatComponent::AmountToReload()
{
	if (!EquippedWeapon) return 0;

	int32 ReloadAmount = EquippedWeapon->GetMaxAmmo() - EquippedWeapon->GetCurrentAmmo();

	if (CarriedAmmoMap.Contains(EquippedWeapon->GetWeaponType()))
	{
		int32 LeastAmmo = FMath::Min(ReloadAmount, CarriedAmmoMap[EquippedWeapon->GetWeaponType()]);

		return FMath::Clamp(ReloadAmount, 0, LeastAmmo);
	}

	return 0;
}

void UMP_CombatComponent::LineTraceUnderCrosshair(FHitResult& HitResult)
{
	FVector2D ViewportSize;
	GEngine->GameViewport->GetViewportSize(ViewportSize);

	FVector2D CrosshairLocation(ViewportSize.X / 2.f, ViewportSize.Y / 2.f);
	FVector CrosshairWorldPosition;
	FVector CrosshairWorldDirection;
	bool bScreenToWorld = UGameplayStatics::DeprojectScreenToWorld(
		UGameplayStatics::GetPlayerController(this, 0),
		CrosshairLocation,
		CrosshairWorldPosition,
		CrosshairWorldDirection
	);

	if (bScreenToWorld)
	{
		FVector Start = CrosshairWorldPosition;

		if (PlayerCharacter)
		{
			float DistToPlayer = (PlayerCharacter->GetActorLocation() - Start).Size();
			Start += CrosshairWorldDirection * (DistToPlayer + 100.f);
		}

		FVector End = Start + CrosshairWorldDirection * TRACE_LENGTH;
		GetWorld()->LineTraceSingleByChannel(
			HitResult,
			Start,
			End,
			ECollisionChannel::ECC_Visibility
		);
		
		if (!HitResult.bBlockingHit)
		{
			HitResult.ImpactPoint = End;
		}
	}

	if (HitResult.GetActor() && HitResult.GetActor()->Implements<UMP_CrosshairsInterface>())
	{
		Crosshairs.CrosshairsColor = FColor::Red;
	}
	else
	{
		Crosshairs.CrosshairsColor = FColor::White;
	}
}

void UMP_CombatComponent::ServerSetAiming_Implementation(bool bAiming)
{
	bIsAiming = bAiming;
	if (PlayerCharacter)
	{
		PlayerCharacter->GetCharacterMovement()->MaxWalkSpeed = bIsAiming ? AimWalkSpeed : BaseWalkSpeed;
	}
}

void UMP_CombatComponent::InterpFOV(float DeltaTime)
{
	if (!EquippedWeapon) return;

	if (bIsAiming)
	{
		CurrentFOV = FMath::FInterpTo(CurrentFOV, EquippedWeapon->GetZoomedFOV(), DeltaTime, EquippedWeapon->GetZoomInterpSpeed());
	}
	else
	{
		CurrentFOV = FMath::FInterpTo(CurrentFOV, DefaultFOV, DeltaTime, ZoomInterpDefaultSpeed);
	}

	PlayerCharacter->GetFollowCamera()->SetFieldOfView(CurrentFOV);
}

void UMP_CombatComponent::EquipWeapon(AMP_WeaponBase* WeaponToEquip)
{
	if (!PlayerCharacter || !WeaponToEquip) return;

	if (CombatState != ECombatState::ECS_Default) return;

	if (EquippedWeapon)
	{
		EquippedWeapon->Dropped();
	}

	EquippedWeapon = WeaponToEquip;

	EquippedWeapon->SetWeaponState(EWeaponState::EWS_Equipped);

	AttachActorToRightHand(EquippedWeapon);

	EquippedWeapon->SetOwner(PlayerCharacter);

	if (CarriedAmmoMap.Contains(EquippedWeapon->GetWeaponType()))
	{
		CarriedAmmo = CarriedAmmoMap[EquippedWeapon->GetWeaponType()];
	}

	PlayerController = !PlayerController ? Cast<AMP_PlayerController>(PlayerCharacter->GetController()) : PlayerController;
	if (PlayerController)
	{
		PlayerController->SetHUDCarriedAmmo(CarriedAmmo);
	}

	EquippedWeapon->UpdateAmmoHUD();

	EquippedWeapon->ShowPickupWidget(false);

	EquippedWeapon->GetAreaSphere()->SetCollisionEnabled(ECollisionEnabled::NoCollision);

	if (EquippedWeapon->EquipSound)
	{
		UGameplayStatics::PlaySoundAtLocation(
			this,
			EquippedWeapon->EquipSound,
			PlayerCharacter->GetActorLocation()
		);
	}

	if (EquippedWeapon->IsAmmoEmpty())
	{
		Reload();
	}

	PlayerCharacter->GetCharacterMovement()->bOrientRotationToMovement = false;

	PlayerCharacter->bUseControllerRotationYaw = true;
}

void UMP_CombatComponent::OnRep_EquippedWeapon()
{
	if (EquippedWeapon)
	{
		EquippedWeapon->SetWeaponState(EWeaponState::EWS_Equipped);

		AttachActorToRightHand(EquippedWeapon);

		if (EquippedWeapon->EquipSound)
		{
			UGameplayStatics::PlaySoundAtLocation(
				this,
				EquippedWeapon->EquipSound,
				PlayerCharacter->GetActorLocation()
			);
		}

		PlayerCharacter->GetCharacterMovement()->bOrientRotationToMovement = false;
		PlayerCharacter->bUseControllerRotationYaw = true;
	}
}

void UMP_CombatComponent::OnRep_Aiming()
{
	if (PlayerCharacter && PlayerCharacter->IsLocallyControlled())
	{
		bIsAiming = bAimButtonPressed;
	}
}

void UMP_CombatComponent::AttachActorToRightHand(AActor* ActorToAttach)
{
	if (!PlayerCharacter || !PlayerCharacter->GetMesh() || !ActorToAttach) return;

	const FName SocketName = TEXT("RightHandSocket");

	if (const USkeletalMeshSocket* HandSocket = PlayerCharacter->GetMesh()->GetSocketByName(SocketName))
	{
		HandSocket->AttachActor(ActorToAttach, PlayerCharacter->GetMesh());
	}
}

void UMP_CombatComponent::AttachActorToLeftHand(AActor* ActorToAttach)
{
	if (!PlayerCharacter || !PlayerCharacter->GetMesh() || !ActorToAttach) return;

	FName SocketName = TEXT("LeftHandSocket");

	if (EquippedWeapon->GetWeaponType() == EWeaponType::EWT_Pistol)
	{
		SocketName = TEXT("PistolSocket");
	}

	if (const USkeletalMeshSocket* HandSocket = PlayerCharacter->GetMesh()->GetSocketByName(SocketName))
	{
		HandSocket->AttachActor(ActorToAttach, PlayerCharacter->GetMesh());
	}
}

bool UMP_CombatComponent::HasAmmo()
{
	if (!EquippedWeapon) return false;
	return !EquippedWeapon->IsAmmoEmpty();
}

void UMP_CombatComponent::OnRep_CarriedAmmo()
{
	PlayerController = !PlayerController ? Cast<AMP_PlayerController>(PlayerCharacter->GetController()) : PlayerController;

	if (PlayerController)
	{
		PlayerController->SetHUDCarriedAmmo(CarriedAmmo);
	}

	bool bJumpToShotgunEnd = CombatState == ECombatState::ECS_Reloading && 
		EquippedWeapon && 
		EquippedWeapon->GetWeaponType() == EWeaponType::EWT_Shotgun && 
		CarriedAmmo == 0;

	if (bJumpToShotgunEnd)
	{
		JumpToShotgunEnd();
	}
}

void UMP_CombatComponent::InitCarriedAmmo()
{
	CarriedAmmoMap.Emplace(EWeaponType::EWT_Rifle, DefaultRifleAmmo);
	CarriedAmmoMap.Emplace(EWeaponType::EWT_Rocket, DefaultRocketAmmo);
	CarriedAmmoMap.Emplace(EWeaponType::EWT_Pistol, DefaultPistolAmmo);
	CarriedAmmoMap.Emplace(EWeaponType::EWT_Shotgun, DefaultShotgunAmmo);
	CarriedAmmoMap.Emplace(EWeaponType::EWT_Sniper, DefaultSniperAmmo);
}

void UMP_CombatComponent::HandleAmmoToZero()
{
	if (PlayerCharacter && PlayerCharacter->HasAuthority())
	{
		CarriedAmmo = 0;
		OnRep_CarriedAmmo();
	}
}

void UMP_CombatComponent::ShotgunShellReload()
{
	if (PlayerCharacter && PlayerCharacter->HasAuthority())
	{
		UpdateShotgunReloadAmmo();
	}
}