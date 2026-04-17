# IMPORTANT — preflight checklist

Read this before your first real run. These are the things I could not
verify myself and that will bite you if they're wrong.

## 1. CL2QCD install path on the cluster

**Where:** `cluster/hhlr_cl2qcd_heatbath.sh`, variable `CL2QCD_BUILD`

Currently set to a guess:

```bash
CL2QCD_BUILD=/home/mesonqcd/public/eichberg/cl2qcd/build
```

**Verify** by logging into Goethe-HLR and running:

```bash
ls /home/mesonqcd/public/eichberg/cl2qcd/build/su3heatbath
```

If the binary isn't there, locate it (`find /home/mesonqcd -name su3heatbath 2>/dev/null`)
and update `CL2QCD_BUILD` to the directory that contains `su3heatbath`.
If CL2QCD isn't installed at all, you'll need to build it first.

## 2. Modules loaded by the SLURM job

**Where:** `cluster/hhlr_cl2qcd_heatbath.sh`, the `module load` line
(currently commented out)

CL2QCD depends on: OpenCL, LIME, libxml2, Boost, GMP, MPFR, Nettle, and
a C++17 compiler. Whoever maintains the shared CL2QCD install on
Goethe-HLR knows the correct module set. Typical examples:

```bash
module load gcc/11 cmake boost libxml2 opencl
```

Ask the maintainer (or look at a working colleague's script) for the
exact module combination used on HHLR, and put it in `module load ...`
in the job script.

## 3. CL2QCD parameter key names

**Where:** `input/su3heatbath.prm`

I used the parameter keys as documented upstream:

```
nt, ns, beta, startcondition, thermalizationsteps,
heatbathsteps, overrelaxsteps, writefrequency, savefrequency,
savepointfrequency, host_seed
```

**Verify** against the sample file in your CL2QCD clone:

```bash
cat <cl2qcd-source>/sample_input/heatbath
```

If a key differs on your branch, rename it in `su3heatbath.prm`.
CL2QCD silently falls back to defaults for unknown keys, which will
look like a successful run but produce a config at the wrong β or the
wrong lattice size — so this check matters.

## 4. Converter mapping (μ and spatial axis)

**Where:** `src/ildg_to_topcharge.cpp`

The converter assumes:

- ILDG spatial loop `(t, z, y, x)` with x fastest
- ILDG μ order `(x, y, z, t)`, target μ order `(t, x, y, z)`
- Remap `μ_user = (μ_ildg + 1) % 4`

After conversion the tool **computes the average plaquette and compares
it to the `<plaquette>` value in the ILDG XML record**. If the mismatch
is >1e-8 the tool prints a warning — that almost always means one of
these assumptions is wrong for the specific CL2QCD branch that wrote
your config. In that case try:

- swapping `(t, z, y, x)` → `(t, x, y, z)` in the ILDG read loop, or
- setting `mu_u = mu_i` (no rotation) in the read loop

Recompile after each change and re-run — the plaquette check is the
ground truth.

## 5. Output paths

**Where:** `cluster/hhlr_cl2qcd_heatbath.sh`, variables `PROJECT_HOME`
and `RESULTS_ROOT`

Placeholders:

```bash
PROJECT_HOME=/home/mesonqcd/barros/SU3_CL2QCD
RESULTS_ROOT=/work/mesonqcd/barros/SU3_CL2QCD
```

These are modeled on your existing `hhlr_heatbath.sh` (same user layout).
Confirm they match where you actually clone this repo on the cluster
and where you want outputs to land. Update both if different.

## 6. Wall time and resources

**Where:** `cluster/hhlr_cl2qcd_heatbath.sh`, SLURM `#SBATCH` directives

Defaults: 40 cpus, 7 days. For small lattices (e.g. 8×16³) this is
generous; for larger ones (32×32³ or bigger) you may want more time.
Check Goethe-HLR queue limits for `general2` before submitting.

## 7. First real submission

Recommended sequence the very first time:

1. Start with a **small lattice** (`nt = 4`, `ns = 8`) and a short run
   (`thermalizationsteps = 200`, `savefrequency = 50`) just to confirm
   the binary runs, writes ILDG files, and the converter succeeds with
   a matching plaquette.
2. Only then scale up to production parameters.

## 8. Reproducibility

`host_seed` in `input/su3heatbath.prm` is fixed. If you want an
ensemble of independent replicas, run the job multiple times with
different seeds (and different `CONFIG_DIR` paths) — or look into
BaHaMAS once you outgrow the single-job setup.
