# ILDG → topcharge converter

`src/ildg_to_topcharge.cpp` converts a CL2QCD ILDG/LIME gauge
configuration into the flat binary format consumed by
`meas_topcharge_su3` from the sibling project
`Topological-freezing-in-SU2-3-simulations`.

## What CL2QCD writes

CL2QCD serializes gauge configurations in **ILDG format**, a standard
lattice-QCD community format:

- **Container:** LIME — a sequence of records, each with a 144-byte
  header (magic `0x456789ab`, version/flag bits, 8-byte big-endian
  length, 128-byte ASCII type tag), followed by data padded to the
  next 8-byte boundary.
- **Relevant records:**
  - `ildg-format` — small XML blob with `<precision>`, `<lx>`, `<ly>`,
    `<lz>`, `<lt>`
  - `ildg-binary-data` — the raw link matrices
  - Optional metadata (`xlf-info`, `scidac-file-xml`) containing the
    reference plaquette value
- **Binary layout (inside `ildg-binary-data`):**
  - Big-endian IEEE 754, single or double precision (declared in the
    XML)
  - Loop order: `for t : for z : for y : for x : for μ_ildg ∈ {0,1,2,3}`
    — i.e. **t slowest, x fastest**
  - μ_ildg = 0, 1, 2, 3 correspond to directions **x, y, z, t**
  - Each link is a 3×3 SU(3) matrix stored row-major with Re/Im
    interleaved: `M[row][col].re, M[row][col].im`

## What the topcharge code expects

From `_Utility/src/io.cc` (SU(2) side) and `src/meas_topcharge_su3.cc`
(SU(3) side, `read_su3_config`):

- A **single ASCII header line** terminated by `\n`
- Then **`volume × 4 × 18` native-endian doubles**
- Loop order: `for t : for x : for y : for z : for μ ∈ {0,1,2,3}` —
  **t slowest, z fastest**, site index
  `((t·L + x)·L + y)·L + z`
- μ = 0, 1, 2, 3 correspond to directions **t, x, y, z**
- Same 3×3 row-major Re/Im matrix layout as ILDG (no reshuffling)

## What the converter does

For each link in the ILDG file:

1. Seek to its offset in the `ildg-binary-data` payload
2. Read 18 reals (floats if single precision, doubles otherwise)
3. Byte-swap from big-endian to host endianness
4. Compute the destination index in the flat target layout:
   - target site: `((t·L + x)·L + y)·L + z` (ILDG `(t,z,y,x)` → target
     `(t,x,y,z)` — x and z get swapped relative to ILDG)
   - target μ: `(μ_ildg + 1) % 4`
5. Store the 18 doubles there

Finally: write out a one-line ASCII header, then the full field as
native-endian doubles.

## Self-check via plaquette

Before writing the output file, the converter computes the average
plaquette

```
P = (1 / (6·V·3)) · Σ_x Σ_{μ<ν} Re Tr [ U_μ(x) U_ν(x+μ̂) U_μ(x+ν̂)† U_ν(x)† ]
```

and compares it to the `<plaquette>` value read from the ILDG XML
metadata (if present). A matching plaquette (|Δ| < 1e-8) is a strong
indicator the axis and μ mapping are correct. If they diverge, the
tool prints a warning — see `IMPORTANT.md` §4.

## Why the plaquette check is trustworthy

The plaquette is invariant under link renumberings that are **gauge
rotations**, but it is **not** invariant under reshuffling which link
sits at which site or μ index — any coordinate permutation error
desynchronizes the four links making up each plaquette and randomizes
the trace. So the plaquette is a cheap, globally sensitive test of
whether the I/O layout is right, without needing to reproduce any
specific physics.

## Limitations

- Assumes a **single gauge field** per file (CL2QCD writes one config
  per ILDG file — standard).
- Assumes **cubic spatial volume** (`lx = ly = lz`). The `read_su3_config`
  code in the target project is hardcoded to a single `L` too.
- No support for MPI-split I/O.
- No support for reduced-precision link storage (12-real trick) — CL2QCD
  does not use it on output, but if a future branch does, this converter
  will need an extended reader.
