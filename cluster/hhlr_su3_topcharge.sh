#!/bin/bash
#SBATCH --account=mesonqcd
#SBATCH --job-name=su3_topcharge
#SBATCH --partition=general2
#SBATCH --nodes=1
#SBATCH --ntasks=1
#SBATCH --cpus-per-task=40
#SBATCH --mem=0
#SBATCH --time=12:00:00
#SBATCH --output=/work/mesonqcd/barros/SU3_CL2QCD/logs/su3_topcharge_%j.out
#SBATCH --error=/work/mesonqcd/barros/SU3_CL2QCD/logs/su3_topcharge_%j.err

# Phase 2 — convert CL2QCD ILDG configs to flat-binary, then run meas_topcharge_su3.

set -euo pipefail
module purge

PROJECT_HOME=/home/mesonqcd/barros/SU3_Calc/CL2QCD_Addon
RESULTS_ROOT=/work/mesonqcd/barros/SU3_CL2QCD

ENSEMBLE="L16T16_b6.0"
T=16
L=16

CONVERTER="$PROJECT_HOME/bin/ildg_to_topcharge"
TOPCHARGE_BIN=/home/mesonqcd/barros/SU2_Calc/Topological-freezing-in-SU2-3-simulations/build/bin/meas_topcharge_su3
TOPCHARGE_PARAMS="$PROJECT_HOME/input/topcharge_su3_${ENSEMBLE}.txt"

ENSEMBLE_DIR="$RESULTS_ROOT/ensembles/$ENSEMBLE"
CONVERTED_DIR="$ENSEMBLE_DIR/topcharge_in"
OUTPUT_DIR="$ENSEMBLE_DIR/topcharge_out"

mkdir -p "$CONVERTED_DIR" "$OUTPUT_DIR" "$RESULTS_ROOT/logs"

export OMP_NUM_THREADS=${SLURM_CPUS_PER_TASK:-1}

# 2a. Convert each ILDG config to the flat-binary format the topcharge code reads.
echo "[$(date)] Converting ILDG configs in $ENSEMBLE_DIR ..."
shopt -s nullglob
n_converted=0
for ildg in "$ENSEMBLE_DIR"/conf.[0-9]*; do
    base=$(basename "$ildg")
    n="${base#conf.}"
    out="$CONVERTED_DIR/conf_su3.$n"
    if [ -f "$out" ]; then
        continue
    fi
    "$CONVERTER" "$ildg" "$out"
    n_converted=$((n_converted + 1))
done
echo "[$(date)] Converted $n_converted new configs (skipped existing)."

# 2b. Materialise topcharge input file (T, L, paths + params).
INPUT_FILE="$OUTPUT_DIR/topcharge_input.txt"
{
    echo "T $T"
    echo "L $L"
    echo "config_dir $CONVERTED_DIR/"
    echo "output_file $OUTPUT_DIR/topcharge_su3.dat"
    cat "$TOPCHARGE_PARAMS"
} > "$INPUT_FILE"

# 2c. Measure topological charge.
echo "[$(date)] Running meas_topcharge_su3 (OMP_NUM_THREADS=$OMP_NUM_THREADS) ..."
"$TOPCHARGE_BIN" -i "$INPUT_FILE"

echo "[$(date)] Done. Results: $OUTPUT_DIR/topcharge_su3.dat"
