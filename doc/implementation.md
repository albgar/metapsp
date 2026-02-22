# METAPSP Implementation Notes

## Build system overview

The build is controlled by two files:

- `make.inc` (top level) — compiler paths, flags, and optional library roots
- `src/Makefile` — object lists, suffix rules, and conditional logic

Running `make all` in `src/` builds two executables:

| Executable     | Description                                     |
|----------------|-------------------------------------------------|
| `oncvpspm.x`   | Full build with PSML output support             |
| `oncvpspmx.x`  | Same code, but PSML output disabled at compile time |

Both link against LAPACK/BLAS, the bundled wxml library, and (optionally) libxc.


## Exchange-correlation functionals

### Built-in functionals (no external library needed)

The `iexc` input parameter selects the XC functional.  Positive values use
built-in implementations; negative values require libxc.

| `iexc` | Functional         | Type     | Routine            |
|--------|--------------------|----------|--------------------|
| 1      | Wigner             | LDA      | `excwig`           |
| 2      | Hedin-Lundqvist    | LDA      | `exchdl`           |
| 3      | Perdew-Zunger (CA) | LDA      | `excpzca`          |
| 4      | PBE                | GGA      | `excggc`           |
| 5      | R2SCAN01           | meta-GGA | `excr2scan01_m`    |

For `iexc = 5` the code applies Gaussian smoothing near the origin and a
crossover function to blend the raw and smoothed potentials.

### libxc functionals (`iexc < 0`)

Any functional available in libxc can be used by encoding its ID(s) as a
negative integer:

```
iexc = -(id1 * 1000 + id2)
```

where `id1` and `id2` are libxc functional IDs (exchange and correlation,
in any order).  Set one of them to 0 (e.g. `id2 = 0`) when using a single combined XC functional.

**Example:** R2SCAN01 via libxc:
```
iexc = -642645
```
This decodes as `id1 = 642` (`XC_MGGA_C_R2SCAN01`) and `id2 = 645`
(`XC_MGGA_X_R2SCAN01`).

Functional IDs can be looked up at https://libxc.gitlab.io/functionals/ or
in the libxc header `xc_funcs.h`.

Supported libxc families: LDA (family 1), GGA (family 2), meta-GGA (family 4).

### libxc interface implementation (`src/exc_libxc.f90`)

The interface uses direct C bindings via `iso_c_binding` rather than the
libxc Fortran wrapper module `xc_f03_lib_m` to avoid dependencies on the Fortran
module format.

Note that on macOS ARM64 (Apple Silicon), gfortran's `-ffpe-trap` flags cause meta-GGA
evaluations inside the Fortran wrapper to deliver `SIGILL` instead of the
expected floating-point exceptions.

Key implementation details:

- The opaque `xc_func_type` struct is handled via `xc_func_alloc()` /
  `xc_func_free()` returning `type(c_ptr)`, avoiding the need to mirror
  the C struct layout in Fortran.
- The `np` argument to libxc evaluation routines is `size_t` in libxc 6.x,
  mapped to `integer(c_size_t)` on the Fortran side.
- IEEE floating-point exception halting modes are saved, disabled before
  libxc calls, and restored afterwards.  This prevents `SIGILL` crashes on
  macOS ARM64 when meta-GGA functionals produce legitimate underflow/overflow
  near zero density (e.g. in the iso-orbital indicator
  alpha = (tau - tau_W) / (tau_0 + tau_W)).

#### Density conventions

The code internally stores `rho = 4*pi * rho_physical` and
`tau = 4*pi * tau_physical`.  The interface divides by 4*pi before passing
to libxc, which expects physical densities.

#### Output conventions

| Output | Meaning |
|--------|---------|
| `exc`  | Energy per particle epsilon\_xc (libxc `zk`, no rescaling) |
| `vxc`  | Full XC potential including GGA gradient and mGGA Laplacian corrections |
| `vtau` | d(epsilon\_xc * rho\_phys) / d(tau\_phys), used in the meta-GGA KS equation as the kinetic-energy renormalization factor 1/(1+vtau) |


## Enabling / disabling libxc

libxc is optional. The single toggle is the `LIBXC_ROOT` variable in
`make.inc`.

### With libxc

Uncomment and set `LIBXC_ROOT` to point to your libxc 6.x installation:

```makefile
LIBXC_ROOT = /path/to/libxc
```

The `src/Makefile` will automatically add the include and library paths and
compile `exc_libxc.f90` (the real implementation).  Only `-lxc` (the C
library) is linked; the Fortran wrapper `-lxcf03` is not needed since the
interface uses direct C bindings.

### Without libxc

Comment out `LIBXC_ROOT`:

```makefile
#LIBXC_ROOT = /path/to/libxc
```

The Makefile will compile `exc_libxc_stub.f90` instead, which provides
stub subroutines with matching signatures.  If a user requests `iexc < 0`
at runtime, the stub prints an error message and stops:

```
exc_libxc_stub: ERROR iexc = -642645 requires libxc
The present oncvpsp executable was built without libxc.
Program will stop.
```

Always run `make clean` in `src/` after changing this setting.

### Building libxc from source

Download libxc 6.x or greater from https://libxc.gitlab.io/ and build:

```bash
tar xzf libxc-6.x.y.tar.gz
cd libxc-6.x.y
mkdir build && cd build
../configure --prefix=/path/to/install
make
make check    # optional
make install
```

Set `LIBXC_ROOT` to the install prefix, or to the source tree root if
linking against the build directory (the Makefile also checks
`$(LIBXC_ROOT)/src/.libs` for the library path).


## PSML output and the xmlf90-wxml library

### Overview

PSML (PseudopotentialS Markup Language) output is generated by the module
`m_psmlout` in `src/m_psmlout_m.f90`.  It writes XML files using the
`xmlf90_wxml` module, which provides a lightweight API for XML generation.

### Bundled wxml library (default)

A minimal subset of the xmlf90 library is bundled in `src/xmlf90-wxml/`.
It contains only the WXML (XML writing) component — the DOM, SAX, and XPath
modules from the full xmlf90 are not needed.

The bundled library is built automatically:

```
make all    # builds libwxml.a in src/xmlf90-wxml/, then links it
```

No configuration in `make.inc` is needed for the bundled version.

### External xmlf90 library (alternative)

If you need to link against an external full xmlf90 installation instead
(e.g. for consistency with other tools in your build environment), you can:

1. **Build xmlf90 from source:**

   Download from https://gitlab.com/siesta-project/libraries/xmlf90/-/releases/1.6.3
   (use the "user-level tarball with 'configure'" asset).

   ```bash
   tar xzf xmlf90-1.6.3.tar.gz
   cd xmlf90-1.6.3
   mkdir build && cd build
   FC=/path/to/gfortran ../configure --prefix=/path/to/xmlf90/install
   make
   make check    # optional
   make install
   ```

2. **Configure make.inc:**

   Uncomment and set the xmlf90 paths:

   ```Makefile
   XMLF90_ROOT = /path/to/xmlf90/install
   LIBS += -L$(XMLF90_ROOT)/lib -lxmlf90
   FFLAGS += -I$(XMLF90_ROOT)/include
   ```

3. **Disable the bundled library:**

   In `src/Makefile`, comment out or remove the `WXML_*` variables and the
   `$(WXML_LIB)` build target, and remove `$(WXML_LIBS)` and `$(WXML_INC)`
   from the compile and link lines.  The external library's module files will
   be found via the `-I` flag added to `FFLAGS`.

The bundled version is recommended for simplicity; the external version is
only needed for special build environments.

### PSML module API

The `m_psmlout` module exports three public routines:

| Routine                      | Purpose                                      |
|------------------------------|----------------------------------------------|
| `psmlout`                    | Main PSML file generator                     |
| `copy_input_file_for_psml`   | Embeds input file as CDATA in PSML output    |
| `get_ec_hints`               | Computes energy cutoff hints (pseudo-dojo style) |

The xmlf90\_wxml functions used are: `xml_OpenFile`, `xml_NewElement`,
`xml_EndElement`, `xml_Close`, `xml_AddAttribute`, `xml_AddArray`,
`xml_AddPcdata`, `xml_AddCdataSection`, `xml_AddComment`,
`xml_AddXMLDeclaration`, and the `str()` type-conversion function.


## Source file overview

### Key files

| File | Purpose |
|------|---------|
| `oncvpsp_m.f90`    | Main driver (with PSML support) |
| `oncvpsp_mx.f90`   | Main driver (PSML disabled) |
| `exc_libxc.f90`    | libxc interface via C bindings |
| `exc_libxc_stub.f90` | Stub for builds without libxc |
| `excr2scan01_m.f90` | Built-in R2SCAN01 meta-GGA implementation |
| `vout_m.f90`       | XC potential evaluation (meta-GGA path) |
| `vout.f90`         | XC potential evaluation (LDA/GGA, core density) |
| `m_psmlout_m.f90`  | PSML output module |
| `sratom_m.f90`     | Self-consistent atomic solver (meta-GGA) |
| `lschvkbbe_m.f90`  | VKB projector solver for prescribed log derivatives |
| `lschvkbb_m.f90`   | VKB projector solver for bound states |
| `derivs.f90`       | Radial derivatives on logarithmic grid |

### Preprocessed files (.F90)

Files with `.F90` extension are preprocessed by `cpp` before compilation.
The preprocessor flags are set in `make.inc` (`FCCPPFLAGS`, `CPPFLAGS`).

| File | CPP usage |
|------|-----------|
| `globalmath_loc.F90` | `#if defined HAVE_CONFIG_H` for optional config header |
| `r2scanmod.F90`      | Has `.F90` extension but currently contains no directives |
