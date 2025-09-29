# (c) Holly Australia Pty Ltd 2007

MAKE_SRC := ../../tools/MAKE_SRC
include $(MAKE_SRC)/makefile_env

MODULES := bison flex ssl

TESTDIR := unit

#------------------------------------------------------------------------------
TARGET_TYPE=binary
TARGET_NAME=structCompiler

#------------------------------------------------------------------------------
# src

$(TARGET_NAME)_C=\
	structCompiler.cc\
	print.cc\
	header.cc\
	encode.cc\
	copy.cc\
	decode.cc\
	decodeFile.cc\
	free.cc\
	compare.cc\
	stubs.cc\
	encodeCSV.cc\
	decodeCSV.cc

$(TARGET_NAME)_H=\
	structCompiler.h

$(TARGET_NAME)_LEX=\
	lexstuff.lex\

$(TARGET_NAME)_BISON=\
	yaccstuff.bison




#------------------------------------------------------------------------------

PROJECT_LIBS=\

#------------------------------------------------------------------------------
# HVP-11983: structCompiler leaks. Turn off ASAN here
IGNORE_ASAN := 1
include $(MAKE_SRC)/makefile_rules

CC_FLAGS_USER := -Wno-format-overflow

# Make the lex depend on yacc (to learn token names)
$(GENPATH)/lexstuff.cc: $(GENPATH)/yaccstuff.h

