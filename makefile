OBJS = vector.o rgb.o controls.o triangle.o donut.o main.o cleanup.o
EXES = main.exe debug.exe clear.exe

build: main.exe
debug: debug.exe
clear: clear.exe
all: main.exe debug.exe clear.exe

%.o: %.cpp
	g++ -c $< -o $@

main.exe: main.o donut.o controls.o triangle.o rgb.o vector.o
	g++ main.o donut.o triangle.o rgb.o controls.o vector.o -o main.exe

clear.exe: cleanup.o controls.o
	g++ cleanup.o controls.o -o clear.exe

debug.exe:	main.o donut.o controls.o triangle.o rgb.o vector.o
	g++ -g main.o donut.o triangle.o rgb.o controls.o vector.o -o debug.exe

run: main.exe
	./main.exe

runDebug: debug.exe
	gdb ./debug.exe

runClear: clear.exe
	./clear.exe
	clear

clean:
	rm *.exe
	rm *.o

time: main.exe
	./TimeDonut.sh

