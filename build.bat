@echo off
echo Compiling MyTinySTL test...
set SRC=Test/test.cpp Test/test_poly_policy_range.cpp
set INC=-I.
set LIB=
set FLAGS=-std=c++11 -Wall -Wextra -O2
g++ %FLAGS% %INC% %SRC% -o bin/test.exe %LIB%
if %ERRORLEVEL% equ 0 (
    echo Compilation succeeded!
    echo Running test...
    bin\test.exe
) else (
    echo Compilation failed!
)
pause