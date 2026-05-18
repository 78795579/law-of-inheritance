@echo off
cd /d D:\law_of_inheritance
echo ========== Setting up VS environment... ==========
call "C:\Program Files\Microsoft Visual Studio\2022\Community\VC\Auxiliary\Build\vcvars64.bat"
if %ERRORLEVEL% NEQ 0 (echo vcvars failed! & exit /b 1)

echo ========== Configuring CMake... ==========
rmdir /s /q build 2>nul
mkdir build
cd build
cmake -G "NMake Makefiles" -DCMAKE_PREFIX_PATH=D:/Qt/6.8.2/msvc2022_64 -DCMAKE_BUILD_TYPE=Release ..
if %ERRORLEVEL% NEQ 0 (echo CMake configure failed! & exit /b 1)

echo ========== Building... ==========
nmake
if %ERRORLEVEL% NEQ 0 (echo Build failed! & exit /b 1)

echo ========== Build successful! Running windeployqt... ==========
D:\Qt\6.8.2\msvc2022_64\bin\windeployqt.exe law_of_inheritance.exe --no-translations --no-compiler-runtime

echo ========== Launching application... ==========
start "" law_of_inheritance.exe
