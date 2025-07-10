CFLAGS = -Wall -g -D_DEBUG -DPLATFORM_DESKTOP -Iinclude/
# LIBS_lin = -lfl -lm
LIBS_win = -Llib/ -lfl
COMP = ccache clang

win:
	"win_flex_bison-2.5.25/win_flex" -l src/compiler.l
	"win_flex_bison-2.5.25/win_bison" -dv src/compiler.y
	$(COMP) -c src/lexer.c  $(CFLAGS)
	$(COMP) -c src/sodUtils.c  $(CFLAGS)
	$(COMP) -c src/arena.c  $(CFLAGS)
	$(COMP) -c src/interpreter.c  $(CFLAGS)
	$(COMP) -c src/symbolTable.c  $(CFLAGS)
	$(COMP) -c compiler.tab.c  $(CFLAGS)
	$(COMP) -c lex.yy.c  $(CFLAGS)
	$(COMP) -o compiler.exe lex.yy.o compiler.tab.o lexer.o sodUtils.o arena.o interpreter.o symbolTable.o $(LIBS_win)
	
lin:
	flex -l src/compiler.l
	bison -dv src/compiler.y
	$(COMP) -c src/lexer.c  $(CFLAGS)
	$(COMP) -c src/sodUtils.c  $(CFLAGS)
	$(COMP) -c src/arena.c  $(CFLAGS)
	$(COMP) -c src/interpreter.c  $(CFLAGS)
	$(COMP) -c src/symbolTable.c  $(CFLAGS)
	$(COMP) -c compiler.tab.c  $(CFLAGS)
	$(COMP) -c lex.yy.c  $(CFLAGS)
	$(COMP) -o compiler lex.yy.o compiler.tab.o lexer.o sodUtils.o arena.o interpreter.o symbolTable.o $(LIBS_lin)