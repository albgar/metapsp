# System-dependent makefile options for ONCVPSP / METAPSP
# This must be carefully edited before executing "make" in src
#
# Copyright (c) 1989-2024 by D. R. Hamann, Mat-Sim Research LLC and Rutgers
# University
 
##### Edit the following lines to correspond to your compilers ####

F77        = gfortran
F90        = gfortran
CC         = gcc
FCCPP      = cpp

FLINKER     = $(F90)

#FCCPPFLAGS = -ansi -DLIBXC_VERSION=301  #Use this for versions <301
#FCCPPFLAGS = -ansi -DLIBXC_VERSION=400  #Use this for versions >400

##### Edit the following optimization flags for your system ####

#FFLAGS     = -O3 -ffast-math -funroll-loops

#FFLAGS     = -O3 -ffast-math -funroll-loops  -g -Wall -Wextra -Wno-unused -Wsurprising -fbacktrace -ffree-line-length-0 -fcheck=all -ffpe-trap=invalid,zero,overflow,underflow -finit-real=snan

FFLAGS  = -ffpe-trap=invalid,zero,overflow -g -static -fcheck=all 

CFLAGS     = -O3		

##### Edit the following LAPACK and BLAS library paths for your system ####

#LIBS = -L/usr/local/lapack/lib -llapack -lrefblas
LIBS = $(LAPACK_LIBS)

##### Edit the following for to use libxc if available #####

# To build with libxc, uncomment all lines below and edit paths:
# make clean in src before rebuilding after changing this

#LIBS += -L/usr/local/libxc/lib -lxc
#FFLAGS += -I/usr/local/libxc/include
#FCCPPFLAGS += -D__METAPSP_WITH_LIBXC


# External xmlf90: set XMLF90_ROOT to the installed location.
# If XMLF90_ROOT is not set, the in-tree src/xmlf90-wxml/ copy is used automatically.
ifdef XMLF90_ROOT
LIBS   += -L$(XMLF90_ROOT)/lib -lxmlf90
FFLAGS += -I$(XMLF90_ROOT)/include
endif


