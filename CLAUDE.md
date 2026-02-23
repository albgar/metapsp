# CLAUDE.md

This file provides guidance to Claude Code (claude.ai/code) when working with code in this repository.

## Project Overview

**metapsp** is a MetaGGA version of the ONCVPSP package for generating optimized norm-conserving Vanderbilt pseudopotentials. It supports output in ABINIT psp8 format and Quantum ESPRESSO UPF format. The hardcoded meta-GGA functional is R2SCAN01; libxc can be optionally enabled for additional functionals.

## Build System

**Prerequisites**: gfortran, gcc, LAPACK/BLAS, gnuplot (for visualization). xmlf90 is optional — an in-tree copy in `src/xmlf90-wxml/` is used automatically when `XMLF90_ROOT` is not set.

Before building, `make.inc` must be edited for your system. Key variables:
- `F90`, `F77`, `CC`, `FCCPP` — compilers
- `LIBS` — LAPACK/BLAS paths
- `XMLF90_ROOT` — (optional) path to an externally installed xmlf90 library; if unset, `src/xmlf90-wxml/` is compiled in-tree (see `doc/psml_build.txt` for building an external copy)
- `FCCPPFLAGS` — C preprocessor flags (needed when building with libxc: `-DLIBXC_VERSION=<version>`)

For macOS (Homebrew), see `doc/make.inc_examples/make.inc_MacOSX_external_XMLF90` as a reference. On macOS ARM, IEEE floating-point exceptions must be suspended (they cause SIGILL otherwise).

```bash
# Build both executables (run from repo root or src/)
cd src && make all >& make.log

# Clean build artifacts
cd src && make clean
```

Executables produced in `src/`:
- `oncvpspm.x` — main MetaGGA executable (with PSML output)
- `oncvpspmx.x` — alternate version (PSML output disabled)

### Enabling libxc

In `make.inc`, uncomment the three libxc lines and edit the paths:

```makefile
LIBS += -L/usr/local/libxc/lib -lxc
FFLAGS += -I/usr/local/libxc/include
FCCPPFLAGS += -D__METAPSP_WITH_LIBXC
```

The `-D__METAPSP_WITH_LIBXC` flag gates the libxc code at compile time; without it the build succeeds but any run requesting `iexc < 0` will abort at input validation with a clear error message. The libxc interface uses ISO C bindings (no Fortran wrapper required). Run `make clean` in `src/` before rebuilding after changing libxc settings.

## Running the Code

```bash
# Basic usage: feed a .dat input file, capture output
src/oncvpspm.x < input.dat > output.out

# Using the test run script (edits PREFIX path first):
tests/runm.sh <prefix>          # runs oncvpspm.x and launches gnuplot
tests/runm.sh <prefix> -np      # runs without gnuplot
```

Input files use the `.dat` extension; output is a single `.out` file containing pseudopotential data, diagnostic info, and embedded gnuplot scripts.

## Tests

```bash
# Run the test suite from the tests/data directory
cd tests/data
bash ../runm.sh <prefix>        # run a single test case (e.g., 14_Si)

# Scalar-relativistic test variant
tests/runmsr.sh <prefix>
```

Reference outputs are in `tests/refs/` (and `tests/refs_sr/` for SR). Comparison uses the `fldiff` utility from Abinit to diff floating-point output. The `tests/replot.sh` script regenerates gnuplot figures.

Test input files follow the naming convention `<Z>_<Symbol>[_variant].dat` (e.g., `14_Si.dat`, `14_Si_libxc.dat`).

## Code Architecture

The codebase is Fortran 95/2003. Files fall into three categories:

**Main programs** (`oncvpsp_m.f90`, `oncvpsp_mx.f90`): Entry points. They call the `run_*` drivers in sequence to perform the pseudopotential optimization workflow.

**Run drivers** (`run_optimize_m.f90`, `run_phsft_m.f90`, `run_vkb_m.f90`, `run_ghosts_m.f90`, `run_diag_m.f90`, `run_plot_m.f90`): Orchestrate the major calculation stages: optimization, phase shift calculation, Vanderbilt KB projector construction, ghost-state diagnostics, and output.

**Core physics modules** (all `*_m.f90` or `*.f90`):
- `pspot_m.f90` — pseudopotential generation and manipulation
- `sratom_m.f90` / `sratom.f90` — scalar-relativistic all-electron atom solver
- `lsch*.f90` (8 files) — Schrödinger equation solvers for different boundary conditions/schemes (fb, fs, kb, ps, vkb variants)
- `vout_m.f90` / `upfout_m.f90` — output formatting (psp8 / UPF2)

**Exchange-correlation**:
- `r2scanmod.F90` / `excr2scan01_m.f90` — internal R2SCAN01 meta-GGA (`.F90` = Fortran with C preprocessing)
- `exc_libxc.F90` — libxc interface (full implementation under `#ifdef __METAPSP_WITH_LIBXC`, stub otherwise)
- `exchdl.f90`, `excpzca.f90`, `excwig.f90`, `exc_off_pbe.f` — LDA/GGA functionals

**Numerical utilities**: `globalmath_loc.F90` (special functions, Bessel, linear solvers), `sbf*.f90` (spline basis functions), `polysmooth.f90`, `gauss_smooth.f90`, `optimize.f90`, `dpnint.f90`, `vpinteg.f90`.

**PSML XML output** (`m_psmlout_m.f90`, `m_getopts.f90`, `m_uuid.f90`): Writes the Pseudopotential Markup Language format using the xmlf90 library (in `src/xmlf90-wxml/` as a git submodule).

### Source file conventions

- `.f90` — free-form Fortran, compiled directly
- `.F90` — free-form Fortran with C preprocessing (run through `cpp` first, produces `*_cpp.f90` intermediates)
- `.f` — fixed-form legacy Fortran
- Modules are typically in `*_m.f90` files; non-modular procedures in `*.f90` or `*.f`

### Build object groups (from `src/Makefile`)

- `OBJS_ALLM` — MetaGGA-specific modules (lsch variants, run drivers, functionals)
- `OBJS_ALL` — shared low-level routines
- `OBJS_PSML` — PSML XML output support
- `OBJS_M` / `OBJS_MX` — main program object for each executable
