# Cluster job script

`cluster/hhlr_cl2qcd_heatbath.sh` submits a pure-gauge SU(3) heatbath
run on the Goethe-HLR cluster (HHLR), using CL2QCD's `su3heatbath`
binary. It follows the same home/work split used by the existing
`hhlr_heatbath.sh` in the sibling project.

## SLURM header

```
#SBATCH --account=mesonqcd
#SBATCH --partition=general2
#SBATCH --cpus-per-task=40
#SBATCH --time=7-00:00:00
#SBATCH --mem=0
```

- `mesonqcd` is the account you already use.
- `general2` is the partition used by your existing working runs.
- `--mem=0` means "all memory on the node" — standard on this cluster.
- 7 days of wall time is a starting point; bump it for larger lattices
  if needed (check queue limits first).
- Stdout/stderr go to `${RESULTS_ROOT}/logs/su3hb_<jobid>.{out,err}`.

## What the script does

1. `module purge`, then load the CL2QCD build dependencies (**you need
   to fill in the `module load` line** — see `IMPORTANT.md` §2).
2. Resolve `PROJECT_HOME` (this repo, on the cluster) and
   `RESULTS_ROOT` (large `/work` space for outputs).
3. Read `nt`, `ns`, `beta`, `host_seed` from the parameter file with
   `awk`, and compute a unique output directory name
   `T{T}_L{L}_b{beta}_seed{seed}` — the same pattern the topcharge
   project uses, so downstream scripts that glob `data/results/T*_L*_b*`
   will pick these up unchanged.
4. `mkdir -p` the output and log directories.
5. Export `OMP_NUM_THREADS = $SLURM_CPUS_PER_TASK` — harmless if
   CL2QCD runs OpenCL-only, used if any OpenMP dependency is present.
6. `cd` into the output directory. CL2QCD writes configurations into
   the current working directory, so this is how we steer outputs
   into the per-ensemble folder.
7. Run `$CL2QCD_BUILD/su3heatbath --input-file=$PARAMS_FILE`.

## Parameter file

`input/su3heatbath.prm` is passed through verbatim — CL2QCD handles
parsing. The template has:

- Lattice: `nt = 8`, `ns = 16` (small enough for a first test)
- Gauge coupling: `beta = 5.96`
- `startcondition = hot`, no `sourcefile`
- 2000 thermalization sweeps, then production with 1 heatbath +
  4 overrelaxation sweeps per "step"
- Write observables every 10 steps, save a gauge config every 100 steps

Tune these for your physics. If you want a β-scan, duplicate the `.prm`
(one per β) and adjust the SLURM script to take the file as an argument
— or use BaHaMAS at that point.

## Output

Under `$RESULTS_ROOT/ensembles/T{T}_L{L}_b{beta}_seed{seed}/` you'll
find:

- CL2QCD's per-trajectory output log (whatever it writes — varies by
  branch, typically plaquette history, Polyakov loop, acceptance)
- Gauge configurations in ILDG format (binary `.ildg` files, one per
  `savefrequency` steps)

Feed those `.ildg` files through `bin/ildg_to_topcharge` to get the
flat binary the topcharge measurement code reads.

## Adapting for Fuchs

If you want to run on the Fuchs cluster instead of HHLR, copy the
script to `cluster/fuchs_cl2qcd_heatbath.sh` and swap the SLURM header
for the one in your existing `fuchs_heatbath.sh` (account `agmisc`,
partition/qos `fuchs`, 20 cpus, no `/work` split). The body below the
header stays the same.
