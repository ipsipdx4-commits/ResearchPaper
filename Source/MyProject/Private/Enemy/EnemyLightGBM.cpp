#include "Enemy/EnemyLightGBM.h"

#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "Serialization/JsonReader.h"
#include "Serialization/JsonSerializer.h"

// ---------------------------------------------------------
// Constructor
// ---------------------------------------------------------
AEnemyLightGBM::AEnemyLightGBM()
{
	PrimaryActorTick.bCanEverTick = true;
}

// ---------------------------------------------------------
// BeginPlay
// ---------------------------------------------------------
void AEnemyLightGBM::BeginPlay()
{
	Super::BeginPlay();
	LoadPolicyFromJson();
}

// ---------------------------------------------------------
// Tick
// ---------------------------------------------------------
void AEnemyLightGBM::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);

	Timer += DeltaTime;
	if (Timer >= Interval)
	{
		Timer = 0.f;
		RunPolicy();
	}
}

// ---------------------------------------------------------
// Load JSON Policy
// ---------------------------------------------------------
void AEnemyLightGBM::LoadPolicyFromJson()
{
	const FString Path =
		FPaths::ProjectContentDir() / TEXT("ML/enemy_policy_lgbm.json");

	FString JsonString;
	if (!FFileHelper::LoadFileToString(JsonString, *Path))
	{
		UE_LOG(LogTemp, Warning,
			TEXT("EnemyLightGBM: Failed to load policy JSON"));
		return;
	}

	TSharedPtr<FJsonObject> Root;
	const TSharedRef<TJsonReader<>> Reader =
		TJsonReaderFactory<>::Create(JsonString);

	if (!FJsonSerializer::Deserialize(Reader, Root) || !Root.IsValid())
		return;

	const TSharedPtr<FJsonObject> Attack = Root->GetObjectField("attack");
	const TSharedPtr<FJsonObject> Chase = Root->GetObjectField("chase");
	const TSharedPtr<FJsonObject> Patrol = Root->GetObjectField("patrol");
	const TSharedPtr<FJsonObject> Idle = Root->GetObjectField("idle");

	AttackDist = Attack->GetNumberField("distance");
	AttackVel = Attack->GetNumberField("velocity");
	AttackHP = Attack->GetNumberField("health");
	AttackConf = Attack->GetNumberField("confidence");
	AttackDisengageDist = Attack->GetNumberField("disengage_distance");

	ChaseDist = Chase->GetNumberField("distance");
	ChaseConf = Chase->GetNumberField("confidence");

	PatrolConf = Patrol->GetNumberField("confidence");
	IdleConf = Idle->GetNumberField("confidence");
}

// ---------------------------------------------------------
// Animation Notify: Attack End
// ---------------------------------------------------------
void AEnemyLightGBM::OnAttackAnimFinished()
{
	if (CurrentDecision == ELightGBMDecisionState::Attack)
	{
		CurrentDecision = ELightGBMDecisionState::Chase;
		ApplyDecision(CurrentDecision);

		if (GetWorld())
		{
			LastAttackTime = GetWorld()->GetTimeSeconds();
		}
	}
}

// ---------------------------------------------------------
// Core ML-Guided Policy
// ---------------------------------------------------------
void AEnemyLightGBM::RunPolicy()
{
	AActor* Target = CombatTarget;
	if (!Target)
	{
		CurrentDecision = ELightGBMDecisionState::Idle;
		ApplyDecision(CurrentDecision);
		return;
	}

	const float Distance =
		FVector::Dist(GetActorLocation(), Target->GetActorLocation());

	float Health = 100.f;
	if (Attributes)
	{
		const float HP = Attributes->GetHealthPercent();
		if (FMath::IsFinite(HP))
		{
			Health = HP * 100.f;
		}
	}

	const float Velocity = SmoothedVelocity;

	// -------- ATTACK EXIT --------
	if (CurrentDecision == ELightGBMDecisionState::Attack)
	{
		if (Distance > AttackDisengageDist || Health < AttackHP)
		{
			CurrentDecision = ELightGBMDecisionState::Chase;
			ApplyDecision(CurrentDecision);
		}
		return;
	}

	// -------- ATTACK ENTER --------
	if (Distance < AttackDist &&
		Velocity > AttackVel &&
		Health > AttackHP &&
		GetWorld()->GetTimeSeconds() - LastAttackTime > AttackCooldown)
	{
		CurrentDecision = ELightGBMDecisionState::Attack;
		ApplyDecision(CurrentDecision);

		LastAttackTime = GetWorld()->GetTimeSeconds();
		return;
	}

	// -------- CHASE --------
	if (Distance < ChaseDist)
	{
		CurrentDecision = ELightGBMDecisionState::Chase;
		ApplyDecision(CurrentDecision);
		return;
	}

	// -------- PATROL --------
	CurrentDecision = ELightGBMDecisionState::Patrol;
	ApplyDecision(CurrentDecision);
}

// ---------------------------------------------------------
// ML ? Gameplay FSM Mapping
// ---------------------------------------------------------
void AEnemyLightGBM::ApplyDecision(ELightGBMDecisionState Decision)
{
	switch (Decision)
	{
	case ELightGBMDecisionState::Idle:
		EnemyState = EEnemyState::EES_NoState;
		Confidence = IdleConf;
		break;

	case ELightGBMDecisionState::Patrol:
		EnemyState = EEnemyState::EES_Patrolling;
		Confidence = PatrolConf;
		break;

	case ELightGBMDecisionState::Chase:
		EnemyState = EEnemyState::EES_Chasing;
		Confidence = ChaseConf;
		break;

	case ELightGBMDecisionState::Attack:
		EnemyState = EEnemyState::EES_Attacking;
		Confidence = AttackConf;
		break;

	default:
		break;
	}
}
