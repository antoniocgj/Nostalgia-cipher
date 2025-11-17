MOSFHET_DIR = ./src/mosfhet
include $(MOSFHET_DIR)/Makefile.def
INCLUDE_DIRS += ./include/

SRC = lfsr.c
SRC_SELF = $(addprefix ./src/, $(SRC))

MEASURE_NOISE=0
CHECK_RESULT=0

ifeq ($(MEASURE_NOISE),1) 
 OPT_FLAGS += -DMEASURE_NOISE
endif

ifeq ($(CHECK_RESULT),1)  
 OPT_FLAGS += -DCHECK_RESULT
endif

all: main

main: $(SRC_MOSFHET) $(SRC_SELF) main.c
	$(CC) -g -o main $^ $(OPT_FLAGS) $(LIBS)