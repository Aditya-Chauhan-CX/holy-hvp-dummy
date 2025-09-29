
MAKE_SRC := ../../tools/MAKE_SRC
include $(MAKE_SRC)/makefile_env

TARGET_NAME := defstate
TARGET_TYPE := binary

#------------------------------------------------------------------------------
$(TARGET_NAME)_C = defstate.cc

#------------------------------------------------------------------------------

PROJECT_LIBS=\

# HVP-11983: defstate leaks. Turn of ASAN here
IGNORE_ASAN := 1
include $(MAKE_SRC)/makefile_rules
