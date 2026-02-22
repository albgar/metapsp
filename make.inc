# System-dependent makefile options for ONCVPSP / METAPSP
# This must be carefully edited before executing "make" in src
#
# Copyright (c) 1989-2024 by D. R. Hamann, Mat-Sim Research LLC and Rutgers
# University
 
##### Edit the following lines to correspond to your compilers ####

F77        = /opt/homebrew/bin/gfortran
F90        = /opt/homebrew/bin/gfortran
FLINKER    = $(F90)
CC         = /opt/homebrew/bin/gcc-15
CPP        = /opt/homebrew/bin/cpp-15 -E -C
FCCPP      = /opt/homebrew/bin/cpp-15 -E -C

#FCCPPFLAGS = -ansi -DLIBXC_VERSION=301  #Use this for versions <301
#FCCPPFLAGS = -ansi -DLIBXC_VERSION=400  #Use this for versions >400

CPPFLAGS   = -P -std=c99 -DHAVE_FC_ISO_C_BINDING=1 #-ansi 
FCCPPFLAGS = -P -std=c99 -DHAVE_FC_ISO_C_BINDING=1 #-ansi 


##### Edit the following optimization flags for your system ####

#FFLAGS  = -ffpe-trap=invalid,zero,overflow -g -static
#FFLAGS     = -O1 -funroll-loops  -g -Wall -Wextra -Wno-unused -Wsurprising -fbacktrace -ffree-line-length-0 -fcheck=all -ffpe-trap=invalid,zero,overflow,underflow -finit-real=snan
FFLAGS     = -O3 -ffast-math -funroll-loops  -g -Wall -Wextra -Wno-unused -Wsurprising -fbacktrace -ffree-line-length-0 -fcheck=all -ffpe-trap=invalid,zero,overflow,underflow -finit-real=snan

CFLAGS     = -O3		

##### Edit the following LAPACK and BLAS library paths for your system ####

LIBS = -L/Users/mverstra/CODES/LAPACK/ -llapack -lblas

##### libxc library paths #####
# Using libxc from: /Users/mverstra/CODES/LIBXC/libxc  (version 6.x)
# make clean in src before rebuilding after changing this

LIBXC_ROOT = /Users/mverstra/CODES/LIBXC/libxc

LIBS   += -L$(LIBXC_ROOT)/src/.libs -lxcf03 -lxc
FFLAGS += -I$(LIBXC_ROOT)/src
FCCPPFLAGS += -I$(LIBXC_ROOT)/include
CPPFLAGS += -I$(LIBXC_ROOT)/include
#OBJS_LIBXC =   io_tools.o globalmath.o tools_mod.o exc_libxc.o # libxc_mod.o

##### xmlf90 wxml library (bundled in src/xmlf90-wxml/) #####
#XMLF90_ROOT = /Users/mverstra/CODES/XMLF90/1.6.3/
#LIBS += -L$(XMLF90_ROOT)/lib -lxmlf90
#FFLAGS += -I$(XMLF90_ROOT)/include



