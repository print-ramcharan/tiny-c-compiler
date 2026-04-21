all:
	bison -d src/parser.y
	flex src/lexer.l
	gcc -Isrc -o tiny_compiler src/main.c src/compiler.c lex.yy.c parser.tab.c

test: all
	./tiny_compiler tests/sample.c
	@echo "\nAssembly output created! Assemble with 'nasm -f elf32 output.asm' and link with 'ld -m elf_i386 output.o -o binary'"

clean:
	rm -f tiny_compiler lex.yy.c parser.tab.c parser.tab.h output.asm output.o binary
