# SU3_CL2QCD

Tools for generating **pure-gauge SU(3)** ensembles with
[CL2QCD](https://gitlab.itp.uni-frankfurt.de/lattice-qcd/ag-philipsen/cl2qcd)
and feeding them into an existing topological-charge analysis pipeline
(`meas_topcharge_su3` from
[`Topological-freezing-in-SU2-3-simulations`](../Topological-freezing-in-SU2-3-simulations)).

This repo contains two components:

1. **A SLURM job script** (`cluster/hhlr_cl2qcd_heatbath.sh`) that runs
   CL2QCD's `su3heatbath` on the Goethe-HLR cluster, together with an
   input template (`input/su3heatbath.prm`).
2. **An ILDG → flat-binary converter** (`src/ildg_to_topcharge.cpp`) that
   translates CL2QCD's ILDG/LIME output into the format the topcharge
   measurement code expects.

## Quick start

```bash
# 1. Build the converter (on your Mac or on the cluster)
./build.sh

# 2. Submit a pure-gauge run on HHLR (adjust paths first — see IMPORTANT.md)
sbatch cluster/hhlr_cl2qcd_heatbath.sh

# 3. Once a config file lands in /work/.../ensembles/.../
bin/ildg_to_topcharge INPUT.ildg OUT.conf

# 4. Feed OUT.conf into meas_topcharge_su3 from the sibling project
```

## Repository layout

```
SU3_CL2QCD/
├── src/ildg_to_topcharge.cpp        # converter: CL2QCD ILDG → flat binary
├── build.sh                         # one-liner build (C++17, no deps)
├── cluster/hhlr_cl2qcd_heatbath.sh  # SLURM job (Goethe-HLR / mesonqcd)
├── input/su3heatbath.prm            # CL2QCD parameter file template
├── docs/
│   ├── converter.md                 # format details + mapping rationale
│   └── cluster.md                   # how the job script is wired
├── IMPORTANT.md                     # everything you must check before a real run
└── README.md
```

## Prerequisites

- A C++17 compiler (Apple Clang or GCC ≥ 9.3) to build the converter
- CL2QCD built somewhere reachable by the SLURM job (see `IMPORTANT.md`)
- Access to Goethe-HLR with the `mesonqcd` account (or adapt the job script)

## Documentation

- [`IMPORTANT.md`](IMPORTANT.md) — preflight checklist, **read this first**
- [`docs/converter.md`](docs/converter.md) — ILDG format details and axis mapping
- [`docs/cluster.md`](docs/cluster.md) — job script structure and knobs

## License

Private project — no license specified yet.
