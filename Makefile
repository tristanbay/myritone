CC		= gcc
TOOLS	= ./tools
BLD		= ./build
PACKCC	= $(BLD)/packcc
INCL	= ./include
PARS	= ./parser
SRC		= ./src
CFLAGS	= -I $(INCL) -I $(PARS) -g -Wall -O2
LIBS	= -lm
PROG	= myritone

all: $(BLD)/$(PROG)

$(BLD)/$(PROG): $(wildcard $(SRC)/*.c) $(PARS)/parser.c $(PARS)/parser.h 
	mkdir -p $(BLD)
	$(CC) $(filter %.c,$^) $(CFLAGS) $(LIBS) -o $@

$(PACKCC): $(TOOLS)/packcc.c
	mkdir -p $(BLD)
	$(CC) $< -O2 -o $@

$(PARS)/parser.c $(PARS)/parser.h &: $(SRC)/$(PROG).peg $(PACKCC)
	mkdir -p $(PARS)
	$(PACKCC) -o $(PARS)/parser $(SRC)/$(PROG).peg

clean:
	rm -f $(BLD)/* $(PARS)/*

.PHONY: all clean
