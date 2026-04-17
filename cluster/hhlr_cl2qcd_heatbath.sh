#!/bin/bash
#SBATCH --account=mesonqcd
#SBATCH --job-name=cl2qcd_su3hb
#SBATCH --partition=general2
#SBATCH --nodes=1
#SBATCH --ntasks=1
#SBATCH --cpus-per-task=40
#SBATCH --mem=0
#SBATCH --time=7-00:00:00
#SBATCH --output=/work/mesonqcd/barros/SU3_CL2QCD/logs/su3hb_%j.out
#SBATCH --error=/work/mesonqcd/barros/SU3_CL2QCD/logs/su3hb_%j.err

# ----------------------------------------------------------------------
# Pure-gauge SU(3) heatbath with CL2QCD. Same layout as hhlr_heatbath.sh:
# binary lives in $HOME, outputs go to /work.
# ----------------------------------------------------------------------

module purge
# Load whatever modules your CL2QCD build needs — adjust for your cluster:
# module load gcc/11 cmake boost libxml2 opencl

# CL2QCD install (update this path once you know where the binary lives)
CL2QCD_BUILD=/home/mesonqcd/public/eichberg/cl2qcd/build

# Project paths
PROJECT_HOME=/home/mesonqcd/barros/SU3_CL2QCD
RESULTS_ROOT=/work/mesonqcd/barros/SU3_CL2QCD
PARAMS_FILE=$PROJECT_HOME/input/su3heatbath.prm

# One output subdirectory per (T, L, beta, seed) so reruns don't clobber
T=$(awk -F= '/^nt/   {gsub(/ /,""); print $2}' "$PARAMS_FILE")
L=$(awk -F= '/^ns/   {gsub(/ /,""); print $2}' "$PARAMS_FILE")
BETA=$(awk -F= '/^beta/ {gsub(/ /,""); print $2}' "$PARAMS_FILE")
SEED=$(awk -F= '/^host_seed/ {gsub(/ /,""); print $2}' "$PARAMS_FILE")
CONFIG_DIR=$RESULTS_ROOT/ensembles/T${T}_L${L}_b${BETA}_seed${SEED}

mkdir -p "$CONFIG_DIR" "$RESULTS_ROOT/logs"

# OpenMP (harmless if CL2QCD is OpenCL-only; picked up by any OMP dep)
export OMP_NUM_THREADS=$SLURM_CPUS_PER_TASK

cd "$CONFIG_DIR"

# Run. CL2QCD writes configs + observables into the cwd.
"$CL2QCD_BUILD/su3heatbath" --input-file="$PARAMS_FILE"
