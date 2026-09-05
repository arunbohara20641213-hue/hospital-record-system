@echo off
REM Hospital Record System build script for Windows (MinGW gcc)
REM Mirrors the Makefile targets: all, test, clean.

setlocal
cd /d "%~dp0"

if not exist bin mkdir bin
if not exist obj mkdir obj
if not exist data mkdir data

set CFLAGS=-std=c99 -Wall -Wextra -Wpedantic -g -Iinclude
set CORE=src/common.c src/util.c src/datetime.c src/ui.c src/idgen.c src/vectors.c src/patient.c src/doctor.c src/appointment.c src/visit.c src/medical_record.c src/prescription.c src/lab_test.c src/hospital.c src/storage.c src/storage_file.c

echo Building bin\hospital_system.exe ...
gcc %CFLAGS% src/main.c %CORE% -o bin/hospital_system.exe
if errorlevel 1 goto :error

echo Building bin\hospital_tests.exe ...
gcc %CFLAGS% tests/*.c %CORE% -o bin/hospital_tests.exe
if errorlevel 1 goto :error

echo Running tests ...
bin\hospital_tests.exe
if errorlevel 1 goto :error

echo.
echo Build and tests OK. Executable: bin\hospital_system.exe
goto :eof

:error
echo.
echo BUILD OR TESTS FAILED.
exit /b 1
