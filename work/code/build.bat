@echo off

REM
REM  If Build Doesn't Compile. Enable the lines below.
REM

REM  echo TODAY WE ARE IN THE MIDDLE OF REDOING SOME CODE, SO THIS BUILD DOES NOT COMPILE.
REM  echo INTENTIONALLY.
REM  echo THANK YOU,
REM  exit

REM
REM  Build
REM

REM  Can use Ox (newer flag) instead of O2
REM  For release, remove debug -MTd -> MT, -Zo, INTERNAL, SLOW, add -PDBSTRIPPED:teststripped.pdb etc..

set BuildFlags=     -DBUILD_INTERNAL=1 -DBUILD_SLOW=1 -DBUILD_WIN32=1
set WarningFlags=   -WX -W4 -wd4201 -wd4100 -wd4189 -wd4505 -wd4127 -wd4477
set OptimiseFlags=  -Od -Gm- -GR- -EHa- -Oi -fp:except-
set DebugFlags=     -Zo -FC -Z7 -Fm
set CompilerFlags=  -MTd -nologo %BuildFlags% %WarningFlags% %OptimiseFlags% %DebugFlags%

set LibsFlags=       user32.lib gdi32.lib winmm.lib opengl32.lib advapi32.lib
set LinkerShared=   -link -CETCOMPAT -incremental:no -opt:ref
set LinkerFlags=    %LinkerShared% %LibsFlags%

set SeparateEXEBuildFlags=     -DBUILD_INTERNAL=1 -DBUILD_SLOW=1 -DBUILD_WIN32=1
set SeparateEXEWarningFlags=   -WX -W4 -wd4201 -wd4100 -wd4189 -wd4505 -wd4127 -wd4477
set SeparateEXEOptimiseFlags=  -Od -Gm- -GR- -EHa- -Oi -fp:except-
set SeparateEXEDebugFlags=     -Zo -FC -Z7 -Fm
set SeparateEXECompilerFlags=  -MTd -nologo %SeparateEXEBuildFlags% %SeparateEXEWarningFlags% %SeparateEXEOptimiseFlags%
REM %SeparateEXEDebugFlags%
REM NOTE: Remove SeparateEXEDebugFlags or the symbol preprocessor
REM build after working on the file to save compile times

set SeparateEXELinkerFlags= -link -incremental:no -opt:ref

set GameDLLExports= -PDB:hotreload_%random%.pdb -EXPORT:GameGetSoundSamples -EXPORT:GameUpdateAndRender -EXPORT:DEBUGGameFrameEnd
set GameDLLFlags=   -LD %LinkerShared% %GameDLLExports%

set GameExeName=     FairChanceFairDetective

REM  IMPORTANT: Eventually, get rid of this! Because of OpenGL, screen
REM  doesn't render without this.
IF "%BUILD_STREAMING%"=="" goto nostreaming
set CompilerFlags=%CompilerFlags% -DBUILD_STREAMING=0
:nostreaming

IF NOT EXIST ..\..\build mkdir ..\..\build
pushd ..\..\build

del *.pdb > NUL 2> NUL

REM
REM  IMPORTANT: Uncomment For Different Builds As Needed
REM

REM Simple preprocessor
REM cl %CompilerFlags% -D_CRT_SECURE_NO_WARNINGS ..\work\code\simple_preprocessor.cpp %SeparateEXELinkerFlags%
REM pushd ..\work\code
REM ..\..\build\simple_preprocessor.exe > ruinenglass_generated.h
REM popd

REM Preprocessor Symbols
cl %SeparateEXECompilerFlags% -D_CRT_SECURE_NO_WARNINGS ..\work\code\symbol_preprocessor.cpp %SeparateEXELinkerFlags%
pushd ..\work\code
..\..\build\symbol_preprocessor.exe > symbol_generated.h
popd

REM Simple compressor
REM cl %CompilerFlags% -D_CRT_SECURE_NO_WARNINGS ..\work\code\simple_compressor.cpp %SeparateEXELinkerFlags%

REM Asset file builder build
REM cl %CompilerFlags% -D_CRT_SECURE_NO_WARNINGS ..\work\code\test_asset_builder.cpp %SeparateEXELinkerFlags%

REM
REM  x64 Build
REM

echo WAITING FOR PDB > lock.tmp
cl %CompilerFlags% ..\work\code\platform_ruinenglass.cpp %GameDLLFlags%
del lock.tmp
cl /Fe:%GameExeName%.exe %CompilerFlags% ..\work\code\win32_target_ruinenglass.cpp %LinkerFlags%
popd

REM
REM  Build Details
REM

REM  Single-Translation Unit

REM  BUILD_INTERNAL:
REM  0 - Build for public release
REM  1 - Build for developer only

REM  BUILD_SLOW:
REM  0 - No slow code allowed!
REM  1 - Slow code welcome.

REM  CETCOMPAT = Shadow Stack protection for buffer overflow
REM  recommended by JBlow! Similar to GCC/Clang SafeStack and
REM  ShadowStack -mshstk and -fsanitised-safe-stack. Separates buffers
REM  address spacing as to not buffer overflow for very little downside
REM  and security risk

REM  Options /O2 /Oi /fp:fast, avoids calling the C runtime lib

