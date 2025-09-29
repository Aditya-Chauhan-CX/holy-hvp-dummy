# (c) Holly Australia Pty Ltd 2007

MAKE_SRC := ../../../tools/MAKE_SRC
include $(MAKE_SRC)/makefile_env

MODULES := gtest

# ------------------------------------------------------------------------
TARGET_TYPE := unittest
TARGET_NAME := ut_structCompiler

# ------------------------------------------------------------------------
# src
$(TARGET_NAME)_C := \
	annoying_mainline_def.cc \
	t_arr.cc \
	t_atom.cc \
	t_star.cc \
	t_listof.cc \
	t_agg.cc \
	t_raw.cc \
	t_compare_atom.cc \
	t_bush.cc \
	dumpit.cc \
	t_print.cc \

$(TARGET_NAME)_H :=
$(TARGET_NAME)_S := \
	arr.s \
	atom.s \
	star.s \
	listof.s \
	agg.s \
	binary.s \
	bush.s \
	kitchen_sink.s \

# ------------------------------------------------------------------------

# If TARGET_TYPE = binary, give the libraries it depends on here.
PROJECT_LIBS= \
	-lgtest_main \
	-lgtest \
	-lmutils \
	-lmunix \

# ------------------------------------------------------------------------
include $(MAKE_SRC)/makefile_rules

# ------------------------------------------------------------------------
# Legend
#     C   .c    C source
#     H   .h    C headers to be exported
#     S   .s    StructureCompiler
#     D   .d    defstate
#    PC   .pc   ProC

# TEST_LINE  for TARGET_TYPE binary: command line for unit test
# TARGET_TYPE can be lib, binary
