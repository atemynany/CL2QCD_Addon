#!/bin/bash
#SBATCH --account=mesonqcd
#SBATCH --job-name=su3_cl2qcd_hb
#SBATCH --partition=gpu
#SBATCH --nodes=1
#SBATCH --ntasks=1
#SBATCH --cpus-per-task=4
#SBATCH --gres=gpu:1
#SBATCH --mem=0
#SBATCH --time=5-00:00:00
#SBATCH --output=/work/mesonqcd/barros/SU3_CL2QCD/logs/su3hb_%j.out
#SBATCH --error=/work/mesonqcd/barros/SU3_CL2QCD/logs/su3hb_%j.err

# Phase 1 — SU(3) pure-gauge config generation with CL2QCD's su3heatbath (GPU build).
# Outputs: conf.NNNN ILDG files + gaugeObs.dat in the ensemble directory.

set -euo pipefail
module purge

CL2QCD_BIN=/home/mesonqcd/public/eichberg/cl2qcd/build-gpu/su3heatbath
PROJECT_HOME=/home/mesonqcd/barros/SU3_Calc/CL2QCD_Addon
RESULTS_ROOT=/work/mesonqcd/barros/SU3_CL2QCD

ENSEMBLE="L16T16_b6.0"
INPUT_FILE="$PROJECT_HOME/input/input_${ENSEMBLE}.txt"
ENSEMBLE_DIR="$RESULTS_ROOT/ensembles/$ENSEMBLE"

mkdir -p "$ENSEMBLE_DIR" "$RESULTS_ROOT/logs"
cd "$ENSEMBLE_DIR"

echo "Job:    ${SLURM_JOB_ID}"
echo "Node:   ${SLURM_NODELIST}"
echo "GPU:    $(nvidia-smi --query-gpu=name --format=csv,noheader 2>/dev/null || echo unknown)"
echo "Input:  $INPUT_FILE"
echo "Outdir: $ENSEMBLE_DIR"
echo

"$CL2QCD_BIN" --inputFile="$INPUT_FILE"

echo "[done]  $(date)"
