// Enemy.h
#pragma once

#include "CoreMinimal.h"
#include "BaseCharacter.h"
#include "Interface/HitInterface.h"
#include "CharacterType.h"
#include "HeathBar.h"
#include "Enemy.generated.h"

class UAnimMontage;

class UHeathBar;
class UPawnSensingComponent;
class UHeathBar;
class UAttributeComponent;
class AWeapon;
class UPawnSensingComponent;

UCLASS()
class MYPROJECT_API AEnemy : public ACharacter
{
	GENERATED_BODY()

public:
	AEnemy();
	float SmoothedLatencyVelocity = 0.f;
	virtual bool CanAttack();
	/** AActor overrides */
	virtual void Tick(float DeltaTime) override;
	virtual float TakeDamage(float DamageAmount, struct FDamageEvent const& DamageEvent, class AController* EventInstigator, AActor* DamageCauser) override;
	virtual void Destroyed() override;
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, meta = (AllowPrivateAccess = "true"))
	APawn* CombatTarget;
	/** Hit interface */
	virtual void GetHit_Implementation(const FVector& ImpactPoint, AActor* Hitter);
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	UAttributeComponent* Attributes;
protected:
	virtual void BeginPlay() override;

	/** Enemy-specific */
	void Die();
	virtual void Die_Implementation(); // called when dying
	virtual void Attack();
	

	virtual void HandleDamage(float DamageAmount);

	/* State */
	UPROPERTY(BlueprintReadOnly, VisibleAnywhere, Category = "State")
	EEnemyState EnemyState = EEnemyState::EES_Patrolling;

private:
	/** AI / Behavior helpers */
	void InitializeEnemy();
	void CheckPatrolTarget();
	void CheckCombatTarget();
	void PatrolTimerFinished();
	void HideHealthBar();
	void ShowHealthBar();
	void LoseInterest();
	void StartPatrolling();
	void ChaseTarget();
	bool IsOutsideCombatRadius();
	bool IsOutsideAttackRadius();
	bool IsInsideAttackRadius();
	bool IsChasing();
	bool IsAttacking();
	bool IsDead();
	bool IsEngaged();
	void ClearPatrolTimer();
	void StartAttackTimer();
	void ClearAttackTimer();
	bool InTargetRange(AActor* Target, double Radius);
	void MoveToTarget(AActor* Target);
	AActor* ChoosePatrolTarget();
	void SpawnDefaultWeapon();

	UFUNCTION()
	void PawnSeen(APawn* SeenPawn);

	/* Components */
	UPROPERTY(VisibleAnywhere)
	UHeathBar* HealthBarWidget;

	UPROPERTY(VisibleAnywhere)
	UPawnSensingComponent* PawnSensing;

	
	// --- Per-enemy 1D Kalman filter (for latency velocity smoothing) ---
	UPROPERTY(EditAnywhere, Category = "Logging|Kalman")
	float Kalman_ProcessNoise = 1.0f;                 // Q

	UPROPERTY(EditAnywhere, Category = "Logging|Kalman")
	float Kalman_MeasurementNoise = 10.0f;            // R

	UPROPERTY(EditAnywhere, Category = "Logging|Kalman")
	float Kalman_InitialErrorCovariance = 1.0f;       // initial P

	// internal Kalman state
	float Kalman_Estimate = 0.0f;                     // x
	float Kalman_P = 1.0f;                            // P
	float LastKalmanGain = 0.0f;                      // last K (for debug / logging)
	bool bKalmanInitialized = false;

	// Kalman methods (separate function)
	void InitializeKalman(float InitialEstimate);
	void ResetKalman();
	void UpdateKalman1D(float Measurement);

	// --- Separate Kalman CSV logging ---
	/** per-enemy kalman log file path (created in InitKalmanLogger) */
	FString GEnemyKalmanLogFilePath;

	/** create file and header if needed */
	void InitKalmanLogger();

	/** append a kalman CSV row (Timestamp,EnemyName,RawVel,SmoothedVel,K,P) */
	void LogKalmanEvent(const FString& EventType, float Damage, float RawVelocity, float SmoothedVelocity, float KalmanK, float KalmanP);
	// ---------- Kalman confidence thresholds (tunable) ----------
/** Trust the Kalman estimate only if P <= this (tune as needed). */
	UPROPERTY(EditAnywhere, Category = "Logging|Kalman")
	float KalmanP_TrustThreshold = 2.0f;

	/** If Kalman gain > this, measurements are dominating — treat as high-responsiveness. */
	UPROPERTY(EditAnywhere, Category = "Logging|Kalman")
	float KalmanGain_ResponsivenessThreshold = 0.30f;

	/** Returns true when the Kalman estimate indicates the target is approaching and the estimate is trustworthy. */
	UFUNCTION(BlueprintCallable, Category = "Logging|Kalman")
	bool IsApproachingWithConfidence() const;



	UPROPERTY(EditAnywhere, Category = Combat)
	TSubclassOf<class AWeapon> WeaponClass;

	UPROPERTY()
	class AAIController* EnemyController;

	// Patrol / Navigation
	UPROPERTY(EditInstanceOnly, Category = "AI Navigation")
	AActor* PatrolTarget;

	UPROPERTY(EditInstanceOnly, Category = "AI Navigation")
	TArray<AActor*> PatrolTargets;

	UPROPERTY(EditAnywhere)
	double PatrolRadius = 200.f;

	FTimerHandle PatrolTimer;

	UPROPERTY(EditAnywhere, Category = "AI Navigation")
	float PatrolWaitMin = 5.f;

	UPROPERTY(EditAnywhere, Category = "AI Navigation")
	float PatrolWaitMax = 10.f;

	UPROPERTY(EditAnywhere, Category = Combat)
	float PatrollingSpeed = 125.f;

	FTimerHandle AttackTimer;

	UPROPERTY(EditAnywhere, Category = Combat)
	float AttackMin = 0.5f;

	UPROPERTY(EditAnywhere, Category = Combat)
	float AttackMax = 1.f;

	UPROPERTY(EditAnywhere, Category = Combat)
	float ChasingSpeed = 300.f;

	UPROPERTY(EditAnywhere, Category = Combat)
	float DeathLifeSpan = 8.f;

	UPROPERTY(EditAnywhere, Category = "Combat")
	float CombatRadius = 500.f;

	UPROPERTY(EditAnywhere, Category = "Combat")
	float AttackRadius = 150.f;

	UPROPERTY(EditAnywhere, Category = "AI|Movement")
	float AcceptanceRadius = 50.f;

	UPROPERTY(VisibleAnywhere)
	AWeapon* EquippedWeapon;

	UFUNCTION(BlueprintCallable, Category = "Combat")
	void AttackEnd();

	// Animations
	UPROPERTY(EditDefaultsOnly, Category = "Animation")
	UAnimMontage* AttackMontage;

	UPROPERTY(EditDefaultsOnly, Category = "Animation")
	UAnimMontage* HitReactMontage;

	UPROPERTY(EditDefaultsOnly, Category = "Animation")
	UAnimMontage* DeathMontage;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Animation", meta = (AllowPrivateAccess = "true"))
	TArray<FName> AttackMontageSections;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Animation", meta = (AllowPrivateAccess = "true"))
	TArray<FName> DeathMontageSections;

	// Effects
	UPROPERTY(EditDefaultsOnly, Category = "Effects")
	UParticleSystem* HitParticles;

	UPROPERTY(EditDefaultsOnly, Category = "Effects")
	USoundBase* HitSound;

	// Combat target (player)
	

	// --- ?? ADDED FOR LATENCY SUPERVISION ---
private:
	/** CSV logging for supervised training */
	void InitLogger();
	/** EventType, Damage optional, DeltaTime optional (pass Tick DeltaTime when calling from Tick) */
	void LogEnemyEvent(const FString& EventType, float Damage = 0.f, float DeltaTime = 0.f);

	/** shared CSV file for all enemies */
	static FString GEnemyLogFilePath;

	/** Previous frame's Latency (distance) value */
	float PrevLatency = -1.f;

	/** Time accumulator for throttled perception logging */
	float PerceptionLogAccumulator = 0.f;

	/** How often to log perception/latency data (seconds) */
	UPROPERTY(EditAnywhere, Category = "Logging")
	float PerceptionLogInterval = 0.1f;

	/** Clamp threshold for latency velocity to avoid spikes (cm/s) */
	UPROPERTY(EditAnywhere, Category = "Logging")
	float MaxLatencyVelocity = 2000.f;

	/** EMA alpha for latency velocity smoothing */
	UPROPERTY(EditAnywhere, Category = "Logging")
	float LatencyVelocityAlpha = 0.25f;

	/** Smoothed latency velocity (cm/s) */
	

	/** Raw latency velocity (cm/s) */
	float RawLatencyVelocity = 0.f;

	/** Movement threshold (cm/s) — if target approaches faster, mark as Approaching */
	UPROPERTY(EditAnywhere, Category = "Logging")
	float ApproachSpeedThreshold = 150.f;
	// --- ?? END LATENCY ADDITIONS ---

private:
	/** Helpers from BaseCharacter */
	void PlayHitReactMontage(const FName& SectionName);
	void DirectionalHitReact(const FVector& ImpactPoint);
	void PlayHitSound(const FVector& ImpactPoint);
	void SpawnHitParticles(const FVector& ImpactPoint);
	void HandleDamage_BaseCharacter(float DamageAmount);
	int32 PlayRandomMontageSection(UAnimMontage* Montage, const TArray<FName>& SectionNames);
	int32 PlayAttackMontage();
	int32 PlayDeathMontage();
	void StopAttackMontage();
	UFUNCTION(BlueprintCallable, Category = "Weapon|Collision")
	void SetWeaponCollisionEnabled(ECollisionEnabled::Type CollisionEnabled);

public:
	// Debug helpers
	bool IsAlive() const;
	void DisableCapsule();
	void DisableMeshCollision();
};
