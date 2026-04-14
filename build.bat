@echo off
REM Hospital Record System Build Script for Windows

echo Building Hospital Record System...
echo.

REM Create directories
if not exist "obj" mkdir obj
if not exist "bin" mkdir bin
if not exist "data" mkdir data

REM Compile source files
echo Compiling patient.c...
gcc -Wall -Wextra -g -I./include -c src/patient.c -o obj/patient.o

echo Compiling doctor.c...
gcc -Wall -Wextra -g -I./include -c src/doctor.c -o obj/doctor.o

echo Compiling appointment.c...
gcc -Wall -Wextra -g -I./include -c src/appointment.c -o obj/appointment.o

echo Compiling hospital.c...
gcc -Wall -Wextra -g -I./include -c src/hospital.c -o obj/hospital.o

echo Compiling main.c...
gcc -Wall -Wextra -g -I./include -c src/main.c -o obj/main.o

REM Link object files
echo Linking...
gcc obj/*.o -o bin/hospital_system.exe

echo.
echo Build completed successfully!
echo Executable: bin/hospital_system.exe
echo.
echo To run the program, execute: bin/hospital_system.exe
pause