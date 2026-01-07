#pragma once

#include "CoreMinimal.h"
#include "Enemy/Enemy.h"
#include "CharacterType.h"  
#include "AttributeComponent.h"
#include "EnemyLightGBM.generated.h"

/**
 * ML decision states produced by LightGBM-distilled policy.
 * These are NOT animation states.
 */
UENUM(BlueprintType)
enum class ELightGBMDecisionState : uint8
{
	None = 0,
	Idle = 1,
	Patrol = 2,
	Chase = 3,
	Attack = 4
};

UCLASS()
class MYPROJECT_API AEnemyLightGBM : public AEnemy
{
	GENERATED_BODY()

public:
	AEnemyLightGBM();

	virtual void Tick(float DeltaTime) override;

protected:
	virtual void BeginPlay() override;

	void LoadPolicyFromJson();
	void RunPolicy();

	// AnimNotify hook
	UFUNCTION(BlueprintCallable)
	void OnAttackAnimFinished();
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "ML|Stability")
	float SmoothedVelocity = 0.15f;
	// ML ? Gameplay FSM mapping
	void ApplyDecision(ELightGBMDecisionState Decision);

protected:
	// ---------------- Policy parameters ----------------
	float AttackDist = 0.f;
	float AttackVel = 0.f;
	float AttackHP = 0.f;
	float AttackConf = 0.f;
	float AttackDisengageDist = 0.f;
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "ML|Decision")
	float Confidence = 0.f;
	float ChaseDist = 0.f;
	float ChaseConf = 0.f;

	float PatrolConf = 0.f;
	float IdleConf = 0.f;

	// ---------------- Runtime control ----------------
	float Timer = 0.f;
	float Interval = 0.2f;

	float LastAttackTime = 0.f;
	float AttackCooldown = 1.2f;

	// Current ML decision (separate from EEnemyState)
	ELightGBMDecisionState CurrentDecision =
		ELightGBMDecisionState::None;
};
