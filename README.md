# Behaviour Tree-based Enemy Design for Stable Combat Learning

This repository contains the implementation of a hybrid enemy AI framework
for hack-and-slash games developed in Unreal Engine 5.

## Overview
The project proposes a supervised learning–guided FSM architecture that:
- Preserves FSMs as the authoritative execution layer
- Uses a 1-D Kalman filter to stabilize noisy perception signals
- Learns decision policies offline using decision trees (XGBoost, LightGBM)
- Deploys learned policies as engine-native logic (no runtime ML inference)

## Repository Structure
- `Source/` – Unreal Engine C++ enemy AI implementation
- `Scripts/` – Python scripts for data processing and model training
- `Docs/` – Paper, figures, and design documentation

## Key Features
- Confidence-aware FSM transitions
- Kalman-filter-based velocity stabilization
- Interpretable decision-tree policies
- Real-time safe and deterministic execution

## Requirements
- Unreal Engine 5.x
- Python 3.9+
- XGBoost / LightGBM (offline training only)

## Usage
1. Run the Unreal Engine project and record gameplay data
2. Train models using scripts in `Scripts/`
3. Export learned policies to JSON
4. Load policies into Unreal Engine FSM logic

## Citation
If you use this work, please cite:

