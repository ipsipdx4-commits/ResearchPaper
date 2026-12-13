# Kalman-Stabilised Supervised Learning for FSM-Driven NPC Behaviour in Hack-and-Slash Games

Code, logging tools and data for the paper **accepted** at **ComSIA 2027**
(to appear in Springer *Lecture Notes in Networks and Systems*; not yet published).

**Authors:** Ipsip Priyadarshi Bhoi, Saurav Kumar
Dept. of Computer Science & Engineering, ITER, Shiksha 'O' Anusandhan (Deemed to be) University, Bhubaneswar, India.

## Overview

A supervised-learning layer for enemy AI in Unreal Engine 5 that **keeps the
finite state machine (FSM) as the authoritative execution layer**.

- A 1-D Kalman filter smooths the noisy closing-velocity signal.
- A Decision Tree is trained **offline** on gameplay telemetry (Python).
- The tree is distilled into a small JSON threshold file and evaluated
  natively inside the FSM tick loop. There is no runtime ML inference and no
  external ML dependency in the engine.
- The FSM accepts or overrides the policy's recommendation, which preserves
  animation safety and deterministic timing.

For comparison the repository also contains a hand-crafted FSM baseline and a
tabular Q-learning (RL) reference enemy. XGBoost is trained only as an offline
accuracy benchmark and is not deployed.

## Repository structure

```
Source/            Unreal Engine 5 C++ (enemy classes, logging)
  Enemy/EnemySupervised.*   learned-policy enemy (loads enemy_policy.json)
  EnemyQLearning.*          tabular Q-learning reference enemy
Content/ML/        enemy_policy.json  (exported thresholds)
Scripts/           Python: preprocessing, training, evaluation, figures
Data/              telemetry and benchmark CSVs (see "Data" below)
Docs/              figures and design notes (add the paper PDF only after publication)
```

## Requirements

- Unreal Engine 5.3, Windows 11 (the paper's setup, 60 Hz tick)
- Python 3.10, scikit-learn 1.3, XGBoost 2.0, pandas, matplotlib
  (offline training and evaluation only)

## Pipeline

1. **Record telemetry** in Unreal. Each row has the label `State` and seven
   features: `HealthPercent`, `Distance`, `RawVel`, `SmoothedVel`,
   `KalmanGain`, `KalmanP`, `Damage`. Engaged-state rows are excluded.
2. **Kalman filter** (per session): `Q = 0.01`, `R = 0.1`, chosen by grid search
   over `Q ∈ {0.001, 0.01, 0.1}` and `R ∈ {0.05, 0.1, 0.5}`.
3. **Train** a Decision Tree (Gini, max depth 8, min 5 samples per leaf) in
   `Scripts/`. XGBoost (200 estimators, depth 6, learning rate 0.1,
   subsample 0.8) is trained on the same split as an offline benchmark.
4. **Export** the tree to `Content/ML/enemy_policy.json`.
5. **Load** the JSON in `AEnemySupervised::LoadPolicyFromJson()`;
   `RunPolicy()` evaluates it every `Interval` seconds inside the FSM.

### Policy JSON schema

```json
{
  "attack": { "distance": 0, "velocity": 0, "health": 0, "confidence": 0 },
  "chase":  { "distance": 0, "confidence": 0 },
  "patrol": { "confidence": 0 }
}
```

Replace the zeros with your exported values.

### FSM state codes in `AEnemySupervised`

`2` = Patrol, `3` = Chase, `4` = Attack. Check these against the Blueprint
enum before labelling data, because older event logs use a different numbering.

## Data

| File | Written by | Contents |
|---|---|---|
| Kalman telemetry CSV (add file name) | telemetry recorder | training data: `State` + 7 features |
| `EnemyTrainingLog.csv` | Blueprint event logger | `Timestamp, EnemyName, Event, State, HealthPercent, Distance, Latency, DeltaLatency, Damage` |
| `MLBenchmark_<ActorName>.csv` | `AEnemySupervised` | `Time, PredictedState, TrueState, Confidence, Accuracy, ExecutionMS, TransitionRate, Distance, AvgDistance, Health, SurvivalTime` |
| `QTableTrainingLogs.csv` | `AEnemyQLearning` | `Episode, State, Action, Reward, ExecutionMS, Health, Distance, SurvivalTime` |

Notes on using these files:

- `ExecutionMS` is in **milliseconds**.
- Benchmark logs are written about once per second, not once per tick.
- Use **one benchmark file per actor** (`MLBenchmark_<ActorName>.csv`). A shared
  file interleaves enemies and corrupts transition counts.
- In `MLBenchmark_*.csv`, `Accuracy` is agreement with the rule-based reference
  state from `GetTrueState()`. It is **not** the held-out test accuracy.
- `HealthPercent` can be `NaN` in some older logs, so check it before training.

## Metrics

- **Offline transition accuracy:** held-out test split in Python.
- **Transition rate T:** state changes per second in live play (lower is more stable).
- **Behaviour quality Q:** `10 × (1 − log(1+T) / log(1+Tmax))`.
- **Latency:** time to evaluate the policy, in ms.
- **Adaptability:** share of player behaviour shifts the NPC answers within a
  five-tick window.

## Reported results

Headline numbers from the paper. Fill in the source file and script for each
before publishing.

| Metric | FSM | Learned policy | RL | Source script / file |
|---|---|---|---|---|
| Offline transition accuracy (%) | 84 | 92 | – | TODO |
| Transition rate T (t/s) | 27.3 | 0.18 | – | TODO |
| Median latency (ms) | ≈0 | ≈0 | 0.033 | TODO |
| Adaptability | 0.64 | 0.82 | 0.74 | TODO |


## Known limitations

- Current runtime decisions use distance, health and cooldown. Kalman
  velocity and confidence are exported and loaded but not yet used in
  `RunPolicy()`.
- `Confidence` in the benchmark logs is a fixed value per state, not derived
  from the Kalman gain or covariance.
- The evaluation is one enemy type, one player and two sessions. The
  attack-exit hysteresis and cooldown in `RunPolicy()` also reduce
  transitions, so ablations (FSM with Kalman only, tree without Kalman
  features) are needed to attribute the gain.
- The RL reference is an untuned tabular Q-learner, so the comparison shows a
  structural trade-off, not a ranking of RL methods.

## Citation

```bibtex
@inproceedings{bhoi2027kalman,
  author    = {Bhoi, Ipsip Priyadarshi and Kumar, Saurav},
  title     = {Kalman-Stabilised Supervised Learning for FSM-Driven {NPC}
               Behaviour in Hack-and-Slash Games},
  booktitle = {International Conference on Computing Systems and
               Intelligent Applications (ComSIA 2027)},
  series    = {Lecture Notes in Networks and Systems},
  publisher = {Springer},
  year      = {2027},
  note      = {Accepted; to appear. Volume, pages and DOI to be added}
}
