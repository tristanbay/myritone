CC=gcc
TOOLS=./tools
BLD=./build
PACKCC=$(BLD)/packcc
INCL=./include
PARS=./parser
SRC=./src
CFLAGS=-I $(INCL) $(PARS) -g -Wall -O2
LIBS=-lm
PROG=myritone

$(PACKCC): $(TOOLS)/packcc.c
	mkdir -p $(BLD)
	$(CC) -O2 -o $@

$(PARS)/parser.c $(PARS)/parser.h: $(SRC)/$(PROG).peg $(PACKCC)
	mkdir -p $(PARS)
	$(PACKCC) -o $(PARS)/parser $(SRC)/$(PROG).peg

all:
	$(CC) $(SRC)/*.c $(PARS)/*.c $(CFLAGS) $(LIBS) -o $(BLD)/$(PROG)

clean:
	rm -f $(BLD)/* $(PARS)/*

.PHONY: clean
