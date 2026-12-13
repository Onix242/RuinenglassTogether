/* ========================================================================
   $File: $
   $Date: $
   $Revision: $
   $Creator: Michael Chow $
   $Notice: $
   ======================================================================== */

/*
  TODO: Not a final platform layer

  - Make the right calls so Windows does not think we're *still loading* a bit after we start
  - Saved games locations
  - Getting a handle to own executable file
  - Raw Input (support for multiple keyboard)
  - ClipCursor() (for multimonitor support)
  - QueryCancelAutoplay
  - WM_ACTIVATEAPP (when we are not the active application)
  - GetKeyboardLayout (for French keyboards, international WASD support)
  - ChangeDisplaySettings option if we detect slow fullscreen blit?

  More to come!!!
*/

#include "ruinenglass_types.h"
#include "platform_ruinenglass.h"
#include "core_ruinenglass.h"

// TODO: Remove DirectSound (dsound) lib to enable #LEAN_AND_MEAN
// #define WIN32_LEAN_AND_MEAN
#define VC_EXTRA_LEAN
#define COBJMACROS
#define NOMINMAX

#include <windows.h>
#include <xinput.h>
#include <dsound.h>
#include "win32_ruinenglass.h"

platform_api Platform;

global win32_state GlobalWin32State;
global b32 GlobalVulkanRenderer;
global b32 GlobalRunning;
global s32 MouseWheelZ;
global b32 GlobalPause;
global win32_offscreen_buffer GlobalBackbuffer;
global LPDIRECTSOUNDBUFFER GlobalSecondaryBuffer;
global s64 GlobalPerfCountFrequency;
global b32 DEBUGGlobalShowCursor;
global WINDOWPLACEMENT GlobalWindowPosition = {sizeof(GlobalWindowPosition)};

//
// TODO(chowie): Remove OpenGL
//

#include <gl/gl.h>
#include "ruinenglass_renderer.h"
#include "ruinenglass_opengl.h"
global opengl OpenGL;

#include "ruinenglass_opengl.cpp"
#include "win32_ruinenglass_opengl.cpp"

//
//
//

internal void
Win32GetEXEFileName(win32_state *State)
{
    // NOTE: Never use MAX_PATH in user-facing code, since it can be
    // dangerous, and lead to bad results (a truncated file path if
    // it was larger than what was passed in).
    DWORD SizeOfFileName = GetModuleFileNameA(0, State->EXEFileName, sizeof(State->EXEFileName));
    State->OnePastLastEXEFileNameSlash = State->EXEFileName;
    // NOTE: If there is not slash, it is just the filename and no path.
    // Just need the beginning of the buffer and overwrite the whole thing.
    for(char *Scan = State->EXEFileName;
        *Scan;
        ++Scan)
    {
        if(*Scan == '\\')
        {
            State->OnePastLastEXEFileNameSlash = Scan + 1;
        }
    }
}

internal void
Win32BuildEXEPathFileName(win32_state *State, char *FileName,
                          int DestCount, char *Dest)
{
    CatStrings(State->OnePastLastEXEFileNameSlash - State->EXEFileName, State->EXEFileName,
               LenZ(FileName), FileName, DestCount, Dest);
    // NOTE: OLD: OnePastLastSlash - EXEFileName is the whole path
    // Filename will include the NULL terminator, thus have to -1.
    // Was sizeof(FileName). StringLength function simplifies.
}

#if BUILD_INTERNAL

internal
DEBUG_PLATFORM_FREE_FILE_MEMORY(DEBUGPlatformFreeFileMemory)
{
    if(Memory)
    {
        VirtualFree(Memory, 0, MEM_RELEASE);
    }
}

internal
DEBUG_PLATFORM_READ_ENTIRE_FILE(DEBUGPlatformReadEntireFile)
{
    debug_read_file_result Result = {};

    HANDLE FileHandle = CreateFileA(Filename, GENERIC_READ, FILE_SHARE_READ, 0, OPEN_EXISTING, 0, 0);
    if(FileHandle != INVALID_HANDLE_VALUE)
    {
        LARGE_INTEGER FileSize;
        if(GetFileSizeEx(FileHandle, &FileSize))
        {
            u32 FileSize32 = SafeTruncU64(FileSize.QuadPart);
            Result.Contents = VirtualAlloc(0, FileSize32, MEM_RESERVE|MEM_COMMIT, PAGE_READWRITE);
            if(Result.Contents)
            {
                DWORD BytesRead;
                if(ReadFile(FileHandle, Result.Contents, FileSize32, &BytesRead, 0) &&
                   (FileSize32 == BytesRead))
                {
                    // NOTE: File read successfully
                    Result.ContentsSize = FileSize32;
                }
                else
                {
                    // TODO: Logging
                    // NOTE: Same as an allocation failure, otherwise would return garbage memory
                    DEBUGPlatformFreeFileMemory(Result.Contents);
                    Result.Contents = 0;
                }
            }
            else
            {
                // TODO: Logging
            }
        }
        else
        {
            // TODO: Logging
        }
        
        CloseHandle(FileHandle);
    }
    else
    {
        // TODO: Logging
    }
    
    return(Result);
}

internal
DEBUG_PLATFORM_WRITE_ENTIRE_FILE(DEBUGPlatformWriteEntireFile)
{
    b32 Result = false;
    
    HANDLE FileHandle = CreateFileA(Filename, GENERIC_WRITE, 0, 0, CREATE_ALWAYS, 0, 0);
    if(FileHandle != INVALID_HANDLE_VALUE)
    {
        DWORD BytesWritten;
        if(WriteFile(FileHandle, Memory, MemorySize, &BytesWritten, 0))
        {
            // NOTE: File read successfully
            Result = (BytesWritten == MemorySize);
            // NOTE: Relational operators return 1 if true and 0 for false
        }
        else
        {
            // TODO: Logging
        }
        
        CloseHandle(FileHandle);
    }
    else
    {
        // TODO: Logging
    }
    
    return(Result);
}

internal
DEBUG_PLATFORM_EXECUTE_SYSTEM_COMMAND(DEBUGExecuteSystemCommand)
{
    debug_executing_process Result = {};

    STARTUPINFO StartupInfo = {};
    StartupInfo.cb = sizeof(StartupInfo);
    StartupInfo.dwFlags = STARTF_USESHOWWINDOW;
    StartupInfo.wShowWindow = SW_HIDE;

    PROCESS_INFORMATION ProcessInfo = {};
    if(CreateProcessA(Command,
                      CommandLine,
                      0,
                      0,
                      FALSE,
                      0,
                      0,
                      Path,
                      &StartupInfo,
                      &ProcessInfo))
    {
        Assert(sizeof(Result.OSHandle) >= sizeof(ProcessInfo.hProcess));
        *(HANDLE *)&Result.OSHandle = ProcessInfo.hProcess;
    }
    else
    {
        DWORD ErrorCode = GetLastError();
        *(HANDLE *)&Result.OSHandle = INVALID_HANDLE_VALUE;
    }

    return(Result);
}

internal
DEBUG_PLATFORM_GET_PROCESS_STATE(DEBUGGetProcessState)
{
    debug_process_state Result = {};

    HANDLE hProcess = *(HANDLE *)&Process.OSHandle;
    if(hProcess != INVALID_HANDLE_VALUE)
    {
        Result.StartedSuccessfully = true;

        if(WaitForSingleObject(hProcess, 0) == WAIT_OBJECT_0)
        {
            DWORD ReturnCode = 0;
            GetExitCodeProcess(hProcess, &ReturnCode);
            Result.ReturnCode = ReturnCode;
            CloseHandle(hProcess);
        }
        else
        {
            Result.IsRunning = true;
        }
    }

    return(Result);
}
#endif

internal FILETIME
Win32GetLastWriteTime(char *FileName)
{
    FILETIME LastWriteTime = {};

    WIN32_FILE_ATTRIBUTE_DATA Data;
    if(GetFileAttributesExA(FileName, GetFileExInfoStandard, &Data))
    {
        LastWriteTime = Data.ftLastWriteTime;
    }

    return(LastWriteTime);
}

internal win32_game_code
Win32LoadGameCode(char *SourceDLLName, char *TempDLLName, char *LockFileName)
{
    win32_game_code Result = {};

    WIN32_FILE_ATTRIBUTE_DATA Ignored;
    if(!GetFileAttributesExA(LockFileName, GetFileExInfoStandard, &Ignored))
    {
        Result.DLLLastWriteTime = Win32GetLastWriteTime(SourceDLLName);
    
        CopyFile(SourceDLLName, TempDLLName, FALSE);
    
        Result.GameCodeDLL = LoadLibraryA(TempDLLName);
        if(Result.GameCodeDLL)
        {
            Result.UpdateAndRender = (game_update_and_render *)
                GetProcAddress(Result.GameCodeDLL, "GameUpdateAndRender");

            Result.GetSoundSamples = (game_get_sound_samples *)
                GetProcAddress(Result.GameCodeDLL, "GameGetSoundSamples");

            Result.DEBUGFrameEnd = (debug_game_frame_end *)
                GetProcAddress(Result.GameCodeDLL, "DEBUGGameFrameEnd");

            Result.IsValid = (Result.UpdateAndRender &&
                              Result.GetSoundSamples &&
                              Result.DEBUGFrameEnd);
        }
    }

    if(!Result.IsValid)
    {
        Result.UpdateAndRender = 0;
        Result.GetSoundSamples = 0;
        Result.DEBUGFrameEnd = 0;
    }
    
    return(Result);
}

internal void
Win32UnloadGameCode(win32_game_code *GameCode)
{
    if(GameCode->GameCodeDLL)
    {
        FreeLibrary(GameCode->GameCodeDLL);
        GameCode->GameCodeDLL = 0;
    }

    GameCode->IsValid = false;
    GameCode->UpdateAndRender = 0;
    GameCode->GetSoundSamples = 0;
}

internal void
Win32LoadXInput(void)
{
    // NOTE: Test this on Windows 8
    HMODULE XInputLibrary = LoadLibraryA("xinput1_4.dll");
    if(!XInputLibrary)
    {
        // TODO: Diagnostic
        XInputLibrary = LoadLibraryA("xinput9_1_0.dll");
    }

    if(!XInputLibrary)
    {
        // TODO: Diagnostic
        XInputLibrary = LoadLibraryA("xinput1_3.dll");
    }
    
    if(XInputLibrary)
    {
        XInputGetState = (x_input_get_state *)GetProcAddress(XInputLibrary, "XInputGetState");
        if(!XInputGetState) {XInputGetState = XInputGetStateStub;}

        XInputSetState = (x_input_set_state *)GetProcAddress(XInputLibrary, "XInputSetState");
        if(!XInputSetState) {XInputSetState = XInputSetStateStub;}

        // TODO: Diagnostic
    }
    else
    {
        // TODO: Diagnostic
    }
}

internal void
Win32InitDSound(HWND Window, s32 SamplesPerSecond, s32 BufferSize)
{
    // NOTE: Load the library
    HMODULE DSoundLibrary = LoadLibraryA("dsound.dll");

    if(DSoundLibrary)
    {
        // NOTE: Get a DirectSound object - co-operative mode
        direct_sound_create *DirectSoundCreate = (direct_sound_create *)
            GetProcAddress(DSoundLibrary, "DirectSoundCreate");

        // TODO: Check DirectSound8 or 7 works on XP
        LPDIRECTSOUND DirectSound;
        if(DirectSoundCreate && SUCCEEDED(DirectSoundCreate(0, &DirectSound, 0)))
        {
            WAVEFORMATEX WaveFormat = {};
            WaveFormat.wFormatTag = WAVE_FORMAT_PCM;
            WaveFormat.nChannels = 2;
            WaveFormat.nSamplesPerSec = SamplesPerSecond;
            WaveFormat.wBitsPerSample = 16;
            WaveFormat.nBlockAlign = (WaveFormat.nChannels*WaveFormat.wBitsPerSample) / 8;
            WaveFormat.nAvgBytesPerSec = WaveFormat.nSamplesPerSec*WaveFormat.nBlockAlign;
            WaveFormat.cbSize = 0;
            
            if(SUCCEEDED(DirectSound->SetCooperativeLevel(Window, DSSCL_PRIORITY)))
            {
                DSBUFFERDESC BufferDescription = {};
                BufferDescription.dwSize = sizeof(BufferDescription);
                BufferDescription.dwFlags = DSBCAPS_PRIMARYBUFFER;
            
                // NOTE: "Create" a primary buffer
                LPDIRECTSOUNDBUFFER PrimaryBuffer;
                if(SUCCEEDED(DirectSound->CreateSoundBuffer(&BufferDescription, &PrimaryBuffer, 0)))
                {
                    HRESULT Error = PrimaryBuffer->SetFormat(&WaveFormat);
                    if(SUCCEEDED(Error))
                    {
                        // NOTE: Setting the format
                        OutputDebugStringA("Primary buffer was set.\n");
                    }
                    else
                    {
                        // TODO: Diagnostic
                    }
                }
                else
                {
                    // TODO: Diagnostic
                }
            }
            else
            {
                // TODO: Diagnostic
            }

            // TODO: DSBCAPS_GLOBALFOCUS?
            // TODO: DSBCAPS_GETCURRENTPOSITION2
            DSBUFFERDESC BufferDescription = {};
            BufferDescription.dwSize = sizeof(BufferDescription);
            BufferDescription.dwFlags = DSBCAPS_GETCURRENTPOSITION2;
#if BUILD_INTERNAL
            BufferDescription.dwFlags |= DSBCAPS_GLOBALFOCUS;
#endif
            BufferDescription.dwBufferBytes = BufferSize;
            BufferDescription.lpwfxFormat = &WaveFormat;
            HRESULT Error = DirectSound->CreateSoundBuffer(&BufferDescription, &GlobalSecondaryBuffer, 0);
            if(SUCCEEDED(Error))
            {
                OutputDebugStringA("Secondary buffer create successfully.\n");
            }
        }
        else
        {
            // TODO: Diagnostic
        }
    }
}

internal void
Win32ClearBuffer(win32_sound_output *SoundOutput)
{
    VOID *Region1;
    DWORD Region1Size;
    VOID *Region2;
    DWORD Region2Size;
    if(SUCCEEDED(GlobalSecondaryBuffer->Lock(0, SoundOutput->SecondaryBufferSize,
                                             &Region1, &Region1Size,
                                             &Region2, &Region2Size,
                                             0)))
    {
        // TODO: Assert that Region1Size/Region2Size is valid
        u8 *DestSample = (u8 *)Region1;
        forN(DWORD, ByteIndex, Region1Size)
        {
            *DestSample++ = 0;
        }
        
        DestSample = (u8 *)Region2;
        forN(DWORD, ByteIndex, Region2Size)
        {
            *DestSample++ = 0;
        }
        
        GlobalSecondaryBuffer->Unlock(Region1, Region1Size, Region2, Region2Size);
    }
}

internal void
Win32FillSoundBuffer(win32_sound_output *SoundOutput, DWORD ByteToLock, DWORD BytesToWrite,
                     game_sound_output_buffer *SourceBuffer)
{
    // TODO: More strenous test!
    VOID *Region1;
    DWORD Region1Size;
    VOID *Region2;
    DWORD Region2Size;
    if(SUCCEEDED(GlobalSecondaryBuffer->Lock(ByteToLock, BytesToWrite,
                                             &Region1, &Region1Size,
                                             &Region2, &Region2Size,
                                             0)))
    {
        // TODO: Assert that Region1Size/Region2Size is valid

        // TODO: Collapse these two loops
        DWORD Region1SampleCount = Region1Size/SoundOutput->BytesPerSample;
        s16 *DestSample = (s16 *)Region1;
        s16 *SourceSample = SourceBuffer->Samples;
        forN(DWORD, SampleIndex, Region1SampleCount)
        {
            *DestSample++ = *SourceSample++;
            *DestSample++ = *SourceSample++;
            ++SoundOutput->RunningSampleIndex;
        }

        DWORD Region2SampleCount = Region2Size/SoundOutput->BytesPerSample;
        DestSample = (s16 *)Region2;
        forN(DWORD, SampleIndex, Region2SampleCount)
        {
            *DestSample++ = *SourceSample++;
            *DestSample++ = *SourceSample++;
            ++SoundOutput->RunningSampleIndex;
        }

        GlobalSecondaryBuffer->Unlock(Region1, Region1Size, Region2, Region2Size);
    }
}

internal void
Win32ProcessKeyboardMessage(game_button_state *NewState, b32 IsDown)
{
    if(NewState->EndedDown != IsDown)
    {
        // NOTE: Because of switching windows / apps, industrial strength will be later
        NewState->EndedDown = IsDown;
        ++NewState->HalfTransitionCount;
    }
}

internal void
Win32ProcessXInputDigitalButton(DWORD XInputButtonState,
                                game_button_state *OldState, DWORD ButtonBit,
                                game_button_state *NewState)
{
    NewState->EndedDown = ((XInputButtonState & ButtonBit) == ButtonBit);
    NewState->HalfTransitionCount = (OldState->EndedDown != NewState->EndedDown) ? 1 : 0;
}

internal f32
Win32ProcessStickValue(SHORT Value, SHORT DeadZoneThreshold)
{
    f32 Result = 0;
    
    if(Value < -DeadZoneThreshold)
    {
        Result = (f32)((Value + DeadZoneThreshold) / (32768.0f - DeadZoneThreshold));
    }
    else if(Value > DeadZoneThreshold)
    {
        Result = (f32)((Value - DeadZoneThreshold) / (32767.0f - DeadZoneThreshold));
    }

    return(Result);
}

internal void
Win32GetInputFileLocation(win32_state *State, b32 InputStream,
                          int SlotIndex, int DestCount, char *Dest)
{
    char Temp[64];
    wsprintf(Temp, "loop_edit_%d_%s.hmi", SlotIndex, InputStream ? "input" : "state");
    Win32BuildEXEPathFileName(State, Temp, DestCount, Dest);
}

#if BUILD_INTERNAL
internal
DEBUG_PLATFORM_GET_MEMORY_STATS(Win32GetMemoryStats)
{
    debug_platform_memory_stats Stats = {};

    BeginTicketMutex(&GlobalWin32State.MemoryMutex);
    win32_memory_block *Sentinel = &GlobalWin32State.MemorySentinel;
    for(win32_memory_block *SourceBlock = Sentinel->Next;
        SourceBlock != Sentinel;
        SourceBlock = SourceBlock->Next)
    {
        Assert(SourceBlock->Block.Size <= U32Max); // NOTE: Could call VirtualQuery instead

        ++Stats.BlockCount;
        Stats.TotalSize += SourceBlock->Block.Size;
        Stats.TotalUsed += SourceBlock->Block.Used;
    }
    EndTicketMutex(&GlobalWin32State.MemoryMutex);

    return(Stats);
}
#endif

internal void
Win32VerifyMemoryListIntegrity(void)
{
    BeginTicketMutex(&GlobalWin32State.MemoryMutex);
    local_persist u32 FailCounter;
    win32_memory_block *Sentinel = &GlobalWin32State.MemorySentinel;
    for(win32_memory_block *SourceBlock = Sentinel->Next;
        SourceBlock != Sentinel;
        SourceBlock = SourceBlock->Next)
    {
        Assert(SourceBlock->Block.Size <= U32Max); // NOTE: Could call VirtualQuery instead
    }
    ++FailCounter;
    if(FailCounter == 35)
    {
        int BreakHere = 3;
    }
    EndTicketMutex(&GlobalWin32State.MemoryMutex);
}

internal void
Win32BeginRecordingInput(win32_state *State, int InputRecordingIndex)
{
    //DWORD Ignored;
    //DeviceIoControl(State->RecordingHandle, FSCTL_SET_SPARSE, 0, 0, 0, 0, &Ignored, 0);
    // TODO: Actually helps in 2022. However, when copying directly to memory,
    // seems like it makes hardly any difference.
        
    char FileName[WIN32_STATE_FILE_NAME_COUNT];
    Win32GetInputFileLocation(State, true, InputRecordingIndex, sizeof(FileName), FileName);
    State->RecordingHandle = CreateFileA(FileName, GENERIC_WRITE, 0, 0, CREATE_ALWAYS, 0, 0);
    if(State->PlayBackHandle != INVALID_HANDLE_VALUE)
    {
        DWORD BytesWritten;

        State->InputRecordingIndex = InputRecordingIndex;
        win32_memory_block *Sentinel = &GlobalWin32State.MemorySentinel;

        BeginTicketMutex(&GlobalWin32State.MemoryMutex);
        for(win32_memory_block *SourceBlock = Sentinel->Next;
            SourceBlock != Sentinel;
            SourceBlock = SourceBlock->Next)
        {
            if(!(SourceBlock->Block.Flags & PlatformMemory_NotRestored))
            {
                win32_saved_memory_block DestBlock;
                void *BasePointer = SourceBlock->Block.Base;
                DestBlock.Base = (u64)BasePointer;
                DestBlock.Size = SourceBlock->Block.Size; // NOTE: Could call VirtualQuery instead
                WriteFile(State->RecordingHandle, &DestBlock, sizeof(DestBlock), &BytesWritten, 0);
                Assert(DestBlock.Size <= U32Max);
                WriteFile(State->RecordingHandle, BasePointer, (u32)DestBlock.Size, &BytesWritten, 0);
            }
        }
        EndTicketMutex(&GlobalWin32State.MemoryMutex);

        win32_saved_memory_block DestBlock = {};
        WriteFile(State->RecordingHandle, &DestBlock, sizeof(DestBlock), &BytesWritten, 0);
    }
}

internal void
Win32EndRecordingInput(win32_state *State)
{
    CloseHandle(State->RecordingHandle);
    State->InputRecordingIndex = 0;
}

internal void
Win32FreeMemoryBlock(win32_memory_block *Block)
{
    BeginTicketMutex(&GlobalWin32State.MemoryMutex);
    Block->Prev->Next = Block->Next;
    Block->Next->Prev = Block->Prev;
    EndTicketMutex(&GlobalWin32State.MemoryMutex);

    BOOL Result = VirtualFree(Block, 0, MEM_RELEASE);
    Assert(Result);
}

internal void
Win32ClearBlocksByMask(win32_state *State, u64 Mask)
{
    for(win32_memory_block *BlockIter = State->MemorySentinel.Next;
        BlockIter != &State->MemorySentinel;
        )
    {
        win32_memory_block *Block = BlockIter;
        BlockIter = BlockIter->Next;

        if((Block->LoopingFlags & Mask) == Mask) // STUDY: Brackets to check for more than one mask
        {
            Win32FreeMemoryBlock(Block);
        }
        else
        {
            Block->LoopingFlags = 0;
        }
    }
}

internal void
Win32BeginInputPlayBack(win32_state *State, int InputPlayingIndex)
{
    Win32ClearBlocksByMask(State, Win32Mem_AllocatedDuringLooping);

    char FileName[WIN32_STATE_FILE_NAME_COUNT];
    Win32GetInputFileLocation(State, true, InputPlayingIndex, sizeof(FileName), FileName);
    State->PlayBackHandle = CreateFileA(FileName, GENERIC_READ, 0, 0, OPEN_EXISTING, 0, 0);
    if(State->PlayBackHandle != INVALID_HANDLE_VALUE)
    {
        State->InputPlayingIndex = InputPlayingIndex;

        // TODO: For 4GB need for i loop
        for(;;)
        {
            win32_saved_memory_block Block = {};
            DWORD BytesRead;
            ReadFile(State->PlayBackHandle, &Block, sizeof(Block), &BytesRead, 0);
            if(Block.Base != 0)
            {
                void *BasePointer = (void *)Block.Base;
                Assert(Block.Size <= U32Max);
                ReadFile(State->PlayBackHandle, BasePointer, (u32)Block.Size, &BytesRead, 0);
            }
            else
            {
                break;
            }
        }
    }
}

internal void
Win32EndInputPlayBack(win32_state *State)
{
    Win32ClearBlocksByMask(State, Win32Mem_FreedDuringLooping);
    CloseHandle(State->PlayBackHandle);
    State->InputPlayingIndex = 0;
}

internal void
Win32RecordInput(win32_state *State, game_input *NewInput)
{
    DWORD BytesWritten;
    WriteFile(State->RecordingHandle, NewInput, sizeof(*NewInput), &BytesWritten, 0);
}

internal void
Win32PlayBackInput(win32_state *State, game_input *NewInput)
{
    DWORD BytesRead = 0;
    if(ReadFile(State->PlayBackHandle, NewInput, sizeof(*NewInput), &BytesRead, 0))
    {
        if(BytesRead == 0)
        {
            // NOTE: Hit the end of the stream, go back to the beginning
            int PlayingIndex = State->InputPlayingIndex;
            Win32EndInputPlayBack(State);
            // NOTE: Pretend we are stopping even though, we are not really
            Win32BeginInputPlayBack(State, PlayingIndex);
            ReadFile(State->PlayBackHandle, NewInput, sizeof(*NewInput), &BytesRead, 0);
            // NOTE: NewInput will still get passed to the game, fails at first if
            // statement. To read the input again. Otherwise, would miss a frame.
        }
    }
}

internal void
ToggleFullscreen(HWND Window)
{
    // NOTE: This follows Raymond Chen's prescription for fullscreen toggling
    // https://devblogs.microsoft.com/oldnewthing/20100412-00/?p=14353

    DWORD Style = GetWindowLong(Window, GWL_STYLE);
    if(Style & WS_OVERLAPPEDWINDOW)
    {
        MONITORINFO MonitorInfo = {sizeof(MonitorInfo)};
        if (GetWindowPlacement(Window, &GlobalWindowPosition) &&
            GetMonitorInfo(MonitorFromWindow(Window, MONITOR_DEFAULTTOPRIMARY), &MonitorInfo))
        {
            SetWindowLong(Window, GWL_STYLE, Style & ~WS_OVERLAPPEDWINDOW);
            SetWindowPos(Window, HWND_TOP,
                         MonitorInfo.rcMonitor.left, MonitorInfo.rcMonitor.top,
                         MonitorInfo.rcMonitor.right - MonitorInfo.rcMonitor.left,
                         MonitorInfo.rcMonitor.bottom - MonitorInfo.rcMonitor.top,
                         SWP_NOOWNERZORDER | SWP_FRAMECHANGED);
        }
    }
    else
    {
        SetWindowLong(Window, GWL_STYLE, Style | WS_OVERLAPPEDWINDOW);
        SetWindowPlacement(Window, &GlobalWindowPosition);
        SetWindowPos(Window, 0, 0, 0, 0, 0,
                     SWP_NOMOVE | SWP_NOSIZE | SWP_NOZORDER |
                     SWP_NOOWNERZORDER | SWP_FRAMECHANGED);
    }
}

internal void
Win32ProcessPendingMessages(win32_state *State, game_controller_input *KeyboardController)
{
    MSG Message;
    for(;;)
    {
        BOOL GotMessage = FALSE;

        {
            // STUDY: Skipping WM_PAINT is useless (will always generate), and WM_MOUSEMOVE slows the queue
            TIMED_BLOCK("PeekMessage");
            GotMessage = PeekMessage(&Message, 0, 0, WM_USER - 1, PM_REMOVE);
            if(!GotMessage)
            {
                GotMessage = PeekMessage(&Message, 0, WM_USER + 1, 0xFFFFFFFF, PM_REMOVE);
            }
        }

        if(!GotMessage)
        {
            break;
        }

        switch(Message.message)
        {
            case WM_QUIT:
            {
                GlobalRunning = false;
            } break;

            case WM_SYSKEYDOWN:
            case WM_SYSKEYUP:
            case WM_KEYDOWN:
            case WM_KEYUP:
            {
                u32 VKCode = (u32)Message.wParam;
                // NOTE: Since we are comparing WasDown to IsDown,
                // must == and != to convert bit tests to 0 or 1.
                b32 WasDown = ((Message.lParam & BitSet(30)) != 0);
                b32 IsDown = ((Message.lParam & BitSet(31)) == 0);
                b32 AltKeyWasDown = (Message.lParam & BitSet(29));
                if(WasDown != IsDown)
                {
                    if(VKCode == 'W')
                    {
                        Win32ProcessKeyboardMessage(&KeyboardController->MoveUp, IsDown);
                    }
                    else if(VKCode == 'A')
                    {
                        Win32ProcessKeyboardMessage(&KeyboardController->MoveLeft, IsDown);
                    }
                    else if(VKCode == 'S')
                    {
                        Win32ProcessKeyboardMessage(&KeyboardController->MoveDown, IsDown);
                    }
                    else if(VKCode == 'D')
                    {
                        Win32ProcessKeyboardMessage(&KeyboardController->MoveRight, IsDown);
                    }
                    else if(VKCode == 'Q')
                    {
                        Win32ProcessKeyboardMessage(&KeyboardController->LeftShoulder, IsDown);
                    }
                    else if(VKCode == 'E')
                    {
                        Win32ProcessKeyboardMessage(&KeyboardController->RightShoulder, IsDown);
                    }
                    else if(VKCode == VK_UP)
                    {
                        Win32ProcessKeyboardMessage(&KeyboardController->ActionUp, IsDown);
                    }
                    else if(VKCode == VK_LEFT)
                    {
                        Win32ProcessKeyboardMessage(&KeyboardController->ActionLeft, IsDown);
                    }
                    else if(VKCode == VK_DOWN)
                    {                                        
                        Win32ProcessKeyboardMessage(&KeyboardController->ActionDown, IsDown);
                    }
                    else if(VKCode == VK_RIGHT)
                    {
                        Win32ProcessKeyboardMessage(&KeyboardController->ActionRight, IsDown);
                    }
                    else if(VKCode == VK_ESCAPE)
                    {
                        Win32ProcessKeyboardMessage(&KeyboardController->Back, IsDown);
                    }
                    else if(VKCode == VK_SPACE)
                    {
                        Win32ProcessKeyboardMessage(&KeyboardController->Start, IsDown);
                    }
#if BUILD_INTERNAL
                    // NOTE: Don't pause while pressing keys, will keyboard assert
                    else if(VKCode == 'P')
                    {
                        if(IsDown)
                        {
                            GlobalPause = !GlobalPause;
                        }
                    }
                    else if(VKCode == 'L') // TODO: Add Debug system with buttons?
                    {
                        if(IsDown)
                        {
                            if(AltKeyWasDown)
                            {
                                // NOTE: Replay previous recordings
                                Win32BeginInputPlayBack(State, 1);
                            }
                            else
                            {
                                if(State->InputPlayingIndex == 0)
                                {
                                    if(State->InputRecordingIndex == 0)
                                    {
                                        Win32BeginRecordingInput(State, 1);
                                    }
                                    else
                                    {
                                        Win32EndRecordingInput(State);
                                        Win32BeginInputPlayBack(State, 1);
                                    }
                                }
                                else
                                {
                                    Win32EndInputPlayBack(State);
                                }
                            }
                        }
                    }
#endif
                    if(IsDown)
                    {
                        if((VKCode == VK_F4) && AltKeyWasDown)
                        {
                            GlobalRunning = false;
                        }
                        if((VKCode == VK_RETURN) && AltKeyWasDown)
                        {
                            if(Message.hwnd)
                            {
                                ToggleFullscreen(Message.hwnd);
                            }
                        }
                    }
                }
            } break;

            default:
            {
                TranslateMessage(&Message);
                DispatchMessageA(&Message);
            } break;
        }
    }
}

internal LRESULT CALLBACK
Win32MainWindowCallback(HWND   Window,
                        UINT   Message,
                        WPARAM WParam,
                        LPARAM LParam)
{
    LRESULT Result = 0;

    switch(Message)
    {
        case WM_CLOSE:
        {
            // TODO: Handle this with a message to the user?
            GlobalRunning = false;
        } break;

        case WM_SETCURSOR:
        {
            if(DEBUGGlobalShowCursor)
            {
                Result = DefWindowProcA(Window, Message, WParam, LParam);
            }
            else
            {
                SetCursor(0);
            }
        } break;

        case WM_ACTIVATEAPP:
        {
#if 0
            if(WParam == TRUE)
            {
                SetLayeredWindowAttributes(Window, RGB(0, 0, 0), 255 , LWA_ALPHA);
            }
            else
            {
                SetLayeredWindowAttributes(Window, RGB(0, 0, 0), 64 , LWA_ALPHA);
            }
#endif
        } break;
      
        case WM_DESTROY:
        {
            // TODO: Handle this as an error - recreate window?
            GlobalRunning = false;
        } break;

        case WM_SYSKEYDOWN:
        case WM_SYSKEYUP:
        case WM_KEYDOWN:
        case WM_KEYUP:
        {
            Assert(!"Keyboard came in a non-dispatched message!");
        } break;

        case WM_PAINT:
        {
            PAINTSTRUCT Paint;
            HDC DeviceContext = BeginPaint(Window, &Paint);
            EndPaint(Window, &Paint);
        } break;

        case WM_MOUSEWHEEL:
        {
            // NOTE(chowie): OpenGL-style Normalised coord,
            // -1 (rotated backward = toward user) or
            // 1 (rotated forward = away from user)
            s32 Delta = GET_WHEEL_DELTA_WPARAM(WParam);
            MouseWheelZ += Delta / WHEEL_DELTA;
        } break;

        default:
        {
            Result = DefWindowProcA(Window, Message, WParam, LParam);
        } break;
    }

    return(Result);
}

internal void
Win32DisplayBufferInWindow(game_render_commands *Commands,
                           HDC DeviceContext, rect2i DrawRegion, v2s WinDim,
                           memory_arena *TempArena)
{
    temporary_memory TempMem = BeginTemporaryMemory(TempArena);

//    if(GlobalVulanRendering)
//    {
//        VulkanRenderCommands(Commands, DrawRegion, WinDim);
//        SwapBuffers(DeviceContext);
//    }
//    else
    {
        BEGIN_BLOCK("OpenGL Render Commands");
        // NOTE: No multi-threading for OpenGL atm
        OpenGLRenderCommands(Commands, DrawRegion, WinDim); // NOTE: Incase window width differs from renderer! Change aspect ratio, or crop!
        END_BLOCK();

        SwapBuffers(DeviceContext);
    }

    EndTemporaryMemory(TempMem);
}

internal v2s
Win32GetWinDim(HWND Window)
{
    RECT ClientRect;
    GetClientRect(Window, &ClientRect);

    v2s Result =
    {
        ClientRect.right - ClientRect.left,
        ClientRect.bottom - ClientRect.top,
    };

    return(Result);
}

internal LARGE_INTEGER
Win32GetWallClock(void)
{
    LARGE_INTEGER Result;
    QueryPerformanceCounter(&Result);
    return(Result);
}

internal f32
Win32GetSecondsElapsed(LARGE_INTEGER Start, LARGE_INTEGER End)
{
    f32 Result = ((f32)(End.QuadPart - Start.QuadPart) /
                  (f32)GlobalPerfCountFrequency);
    return(Result);
}

//
// Multi-Threading
//

internal void
Win32AddEntry(platform_work_queue *Queue, platform_work_queue_callback *Callback, void *Data)
{
    // TODO: Switch to InterlockCompareExchange eventually so that any
    // thread can add?
    u32 NewNextEntryToWrite = (Queue->NextEntryToWrite + 1) % Len(Queue->Entries);
    Assert(NewNextEntryToWrite != Queue->NextEntryToRead);
    platform_work_queue_entry *Entry = Queue->Entries + Queue->NextEntryToWrite;
    Entry->Callback = Callback;
    Entry->Data = Data;
    ++Queue->CompletionGoal;
    // NOTE: Ensures correct thing for platform that supports out of
    // order writes / does not support strong order to writes. Can put
    // in instructions because there are memory fences to explicitly
    // serialise code.
    // NOTE: MSVC treats sfence as WriteBarrier!
    _WriteBarrier();
    Queue->NextEntryToWrite = NewNextEntryToWrite;
    ReleaseSemaphore(Queue->SemaphoreHandle, 1, 0);
}

internal b32
Win32DoNextWorkQueueEntry(platform_work_queue *Queue)
{
    b32 WeShouldSleep = false;

    u32 OriginalNextEntryToRead = Queue->NextEntryToRead;
    u32 NewNextEntryToRead = (OriginalNextEntryToRead + 1) % Len(Queue->Entries);
    if(OriginalNextEntryToRead != Queue->NextEntryToWrite)
    {
        u32 Index = InterlockedCompareExchange((LONG volatile *)&Queue->NextEntryToRead,
                                                  NewNextEntryToRead,
                                                  OriginalNextEntryToRead);
        if(Index == OriginalNextEntryToRead)
        {
            platform_work_queue_entry Entry = Queue->Entries[Index];
            Entry.Callback(Queue, Entry.Data);
            // NOTE: A processor fence, make sure the compiler had
            // happen.
            InterlockedIncrement((LONG volatile *)&Queue->CompletionCount);
        }
    }
    else
    {
        WeShouldSleep = true;
    }

    return(WeShouldSleep);
}

internal void
Win32CompleteAllWork(platform_work_queue *Queue)
{
    while(Queue->CompletionGoal != Queue->CompletionCount)
    {
        Win32DoNextWorkQueueEntry(Queue);
    }

    Queue->CompletionGoal = 0;
    Queue->CompletionCount = 0;
}

// RESOURCE(): https://andreleite.com/posts/2025/deque/work-stealing-deque-part-1-locks-and-contention/
// TODO(chowie): Implement better threading system
DWORD WINAPI
ThreadProc(LPVOID lpParameter)
{
    win32_thread_startup *Thread = (win32_thread_startup *)lpParameter;
    platform_work_queue *Queue = Thread->Queue;

    /*
    u32 TestThreadID = GetThreadID();
    Assert(TestThreadID == GetCurrentThreadId());
    if(Thread->OpenGLRC) // NOTE: Is thread really needed?
    {
        wglMakeCurrent(Thread->OpenGLDC, Thread->OpenGLRC);
    }
    */

    for(;;)
    {
        if(Win32DoNextWorkQueueEntry(Queue))
        {
            // NOTE: Want to announce the suspension of the thread to the OS
            WaitForSingleObjectEx(Queue->SemaphoreHandle, INFINITE, FALSE);
        }
    }
}

internal
PLATFORM_WORK_QUEUE_CALLBACK(DoWorkerWork)
{
    char Buffer[256];
    wsprintf(Buffer, "Thread %u: %s\n", GetCurrentThreadId(), (char *)Data);
    OutputDebugStringA(Buffer);
}

internal void
Win32MakeQueue(platform_work_queue *Queue, u32 ThreadCount, win32_thread_startup *Startups)
{
    Queue->CompletionGoal = 0;
    Queue->CompletionCount = 0;

    Queue->NextEntryToWrite = 0;
    Queue->NextEntryToRead = 0;

    u32 InitialCount = 0;
    Queue->SemaphoreHandle = CreateSemaphoreExA(0,
                                                InitialCount,
                                                ThreadCount,
                                                0, 0, SEMAPHORE_ALL_ACCESS);
    forN(u32, ThreadIndex, ThreadCount)
    {
        win32_thread_startup *Startup = Startups + ThreadIndex;
        Startup->Queue = Queue;

        DWORD ThreadID;
        HANDLE ThreadHandle = CreateThread(0, 0, ThreadProc, Startup, 0, &ThreadID);
        CloseHandle(ThreadHandle);
    }
}

//
// File Access
//

struct win32_platform_file_handle
{
    HANDLE Win32Handle;
};

struct win32_platform_file_group
{
    HANDLE FindHandle;
    WIN32_FIND_DATAW FindData;
};

internal
PLATFORM_GET_ALL_FILES_OF_TYPE_BEGIN(Win32GetAllFilesOfTypeBegin)
{
    platform_file_group Result = {};

    win32_platform_file_group *Win32FileGroup =
        (win32_platform_file_group *)VirtualAlloc(0, sizeof(win32_platform_file_handle),
                                                  MEM_RESERVE|MEM_COMMIT, PAGE_READWRITE);
    Result.Platform = Win32FileGroup;

    wchar_t *WildCard = L"*.*";
    switch(Type)
    {
        case PlatformFileType_AssetFile:
        {
            WildCard = L"*.hha";
        } break;

        case PlatformFileType_SavedGameFile:
        {
            WildCard = L"*.hhs";
        } break;

        InvalidDefaultCase;
    }

    Result.FileCount = 0;

    // STUDY: Loop is written this way to process the file in one
    // place, rather than in two different places with a for loop
    // because of how this Windows API works.
    WIN32_FIND_DATAW FindData;
    HANDLE FindHandle = FindFirstFileW(WildCard, &FindData);
    while(FindHandle != INVALID_HANDLE_VALUE)
    {
        // NOTE: Process the file (Does not need to be random access)!
        ++Result.FileCount;

        if(!FindNextFileW(FindHandle, &FindData))
        {
            break;
        }
    }
    FindClose(FindHandle);

    Win32FileGroup->FindHandle = FindFirstFileW(WildCard, &Win32FileGroup->FindData);

    return(Result);
}

internal
PLATFORM_GET_ALL_FILES_OF_TYPE_END(Win32GetAllFilesOfTypeEnd)
{
    win32_platform_file_group *Win32FileGroup = (win32_platform_file_group *)FileGroup->Platform;
    if(Win32FileGroup)
    {
        FindClose(Win32FileGroup->FindHandle);

        VirtualFree(Win32FileGroup, 0, MEM_RELEASE);
    }
}

internal
PLATFORM_OPEN_FILE(Win32OpenNextFile)
{
    win32_platform_file_group *Win32FileGroup = (win32_platform_file_group *)FileGroup->Platform;
    platform_file_handle Result = {};

    if(Win32FileGroup->FindHandle != INVALID_HANDLE_VALUE)
    {
        // TODO: Maybe make an actual arena used by Win32 someday.
        // NOTE: Typically you would not use virtual alloc for something
        // so tiny (prefer heap alloc), but the file handle takes up a ton of memory.
        win32_platform_file_handle *Win32Handle = (win32_platform_file_handle *)VirtualAlloc(
            0, sizeof(win32_platform_file_handle),
            MEM_RESERVE|MEM_COMMIT, PAGE_READWRITE);
        Result.Platform = Win32Handle;

        if(Win32Handle)
        {
            wchar_t *FileName = Win32FileGroup->FindData.cFileName;
            // NOTE: Assume there are errors, then set to no errors if read is successful!
            Win32Handle->Win32Handle = CreateFileW(FileName, GENERIC_READ, FILE_SHARE_READ, 0, OPEN_EXISTING, 0, 0);
            Result.NoErrors = (Win32Handle->Win32Handle != INVALID_HANDLE_VALUE);
        }

        if(!FindNextFileW(Win32FileGroup->FindHandle, &Win32FileGroup->FindData))
        {
            FindClose(Win32FileGroup->FindHandle);
            Win32FileGroup->FindHandle = INVALID_HANDLE_VALUE;
        }
    }
    
    return(Result);
}

internal
PLATFORM_FILE_ERROR(Win32FileError)
{
#if BUILD_INTERNAL
    OutputDebugString("Win32 File Error:");
    OutputDebugString(Message);
    OutputDebugString("\n");
#endif

    Handle->NoErrors = false;
}

internal
PLATFORM_READ_DATA_FROM_FILE(Win32ReadDataFromFile)
{
    // NOTE: Ignore on bad handles!
    if(PlatformNoFileErrors(Source))
    {
        win32_platform_file_handle *Handle = (win32_platform_file_handle *)Source->Platform;

        OVERLAPPED Overlapped = {};
        Overlapped.Offset = (u32)((Offset >> 0) & 0xFFFFFFFF);
        Overlapped.OffsetHigh = (u32)((Offset >> 32) & 0xFFFFFFFF);

        u32 FileSize32 = SafeTruncU64(Size);

        DWORD BytesRead;
        if(ReadFile(Handle->Win32Handle, Dest, FileSize32, &BytesRead, &Overlapped) &&
           (FileSize32 == BytesRead))
        {
            // NOTE: File read succeeded!
        }
        else
        {
            Win32FileError(Source, "Read file failed.");
        }
    }
}

// NOTE: We never close the file atm!
// 
// internal
// PLATFORM_FILE_ERROR(Win32CloseFile)
// {
//     CloseHandle(FileHandle);
// }

internal b32
Win32IsInLoop(win32_state *State)
{
    b32 Result ((State->InputRecordingIndex != 0) ||
                (State->InputPlayingIndex));
    return(Result);
}

#define CACHE_ALIGNED_SIZE 64
PLATFORM_ALLOCATE_MEMORY(Win32AllocateMemory)
{
    // NOTE: We require memory block headers to not change the cache
    // line alignment of an allocation.
    Assert(sizeof(win32_memory_block) == CACHE_ALIGNED_SIZE);

    umm PageSize = 4096; // TODO: Get this from the OS?
    umm TotalSize = Size + sizeof(win32_memory_block);
    umm BaseOffset = sizeof(win32_memory_block);
    umm ProtectOffset = 0;
    if(Flags & PlatformMemory_UnderflowCheck)
    {
        TotalSize = Size + 2*PageSize;
        BaseOffset = 2*PageSize;
        ProtectOffset = PageSize;
    }
    else if(Flags & PlatformMemory_OverflowCheck)
    {
        umm SizeRoundedUp = AlignPow2(Size, PageSize);
        TotalSize = SizeRoundedUp + 2*PageSize;
        BaseOffset = PageSize + SizeRoundedUp - Size;
        ProtectOffset = PageSize + SizeRoundedUp;
    }

    win32_memory_block *Block = (win32_memory_block *)VirtualAlloc(0, TotalSize,
                                                                  MEM_RESERVE|MEM_COMMIT, PAGE_READWRITE);
    Assert(Block);
    Block->Block.Base = (u8 *)Block + BaseOffset;
    Assert(Block->Block.Used == 0);
    Assert(Block->Block.ArenaPrev == 0);

    // NOTE: Technically you could say ProtectOffset, but this is the more correct way for now
    if(Flags & (PlatformMemory_UnderflowCheck|PlatformMemory_OverflowCheck))
    {
        DWORD OldProtect;
        BOOL Protected = VirtualProtect((u8 *)Block + ProtectOffset, PageSize, PAGE_NOACCESS, &OldProtect);
        Assert(Protected);
    }

    win32_memory_block *Sentinel = &GlobalWin32State.MemorySentinel;
    // NOTE: We don't care where we link these, so it's at the end
    Block->Next = Sentinel;
    Block->Block.Size = Size; // NOTE: Only usable size, not the whole portion
    Block->Block.Flags = Flags;
    Block->LoopingFlags = Win32IsInLoop(&GlobalWin32State) ? Win32Mem_AllocatedDuringLooping : 0;

    // STUDY: Allocation isn't called that often, only when we run out
    // of memory, thus ticket locking is fine
    BeginTicketMutex(&GlobalWin32State.MemoryMutex);
    Block->Prev = Sentinel->Prev; // STUDY: As soon as we're accessing a pointer off the sentinel someone might be touching - updates the state of link
    Block->Prev->Next = Block;
    Block->Next->Prev = Block;
    EndTicketMutex(&GlobalWin32State.MemoryMutex);

    platform_memory_block *PlatBlock = &Block->Block;
    return(PlatBlock);
}

internal
PLATFORM_DEALLOCATE_MEMORY(Win32DeallocateMemory)
{
    if(Block)
    {
        // NOTE: Because the header base in the allocation call is
        // added, we know we need to remove it after cast
        win32_memory_block *Win32Block = ((win32_memory_block *)Block);
        if(Win32IsInLoop(&GlobalWin32State))
        {
            Win32Block->LoopingFlags = Win32Mem_FreedDuringLooping;
        }
        else
        {
            Win32FreeMemoryBlock(Win32Block);
        }
    }
}

#if BUILD_INTERNAL
global debug_table GlobalDebugTable_;
debug_table *GlobalDebugTable = &GlobalDebugTable_;
#endif

int WINAPI
wWinMain(HINSTANCE Instance,
         HINSTANCE PrevInstance,
         PWSTR CommandLine,
         int ShowCode)
{
    // NOTE(chowie): DpiAwareness must be at the beginning of entry point
    SetProcessDpiAwarenessContext(DPI_AWARENESS_CONTEXT_PER_MONITOR_AWARE_V2);

    DEBUGSetEventRecording(true);

    win32_state *State = &GlobalWin32State;
    State->MemorySentinel.Prev = &State->MemorySentinel;
    State->MemorySentinel.Next = &State->MemorySentinel;

    LARGE_INTEGER PerfCountFrequencyResult;
    QueryPerformanceFrequency(&PerfCountFrequencyResult);
    GlobalPerfCountFrequency = PerfCountFrequencyResult.QuadPart;

    Win32GetEXEFileName(State);
    
    char SourceGameCodeDLLFullPath[WIN32_STATE_FILE_NAME_COUNT];
    Win32BuildEXEPathFileName(State, "platform_ruinenglass.dll",
                              sizeof(SourceGameCodeDLLFullPath), SourceGameCodeDLLFullPath);

    char TempGameCodeDLLFullPath[WIN32_STATE_FILE_NAME_COUNT];
    Win32BuildEXEPathFileName(State, "platform_ruinenglass_temp.dll",
                              sizeof(TempGameCodeDLLFullPath), TempGameCodeDLLFullPath);

    char GameCodeLockFullPath[WIN32_STATE_FILE_NAME_COUNT];
    Win32BuildEXEPathFileName(State, "lock.tmp",
                              sizeof(GameCodeLockFullPath), GameCodeLockFullPath);

    // NOTE: Set the Windows scheduler granularity to 1ms
    // so that Sleep() can be more granular.
    UINT DesiredSchedulerMS = 1;
    b32 SleepIsGranular = (timeBeginPeriod(DesiredSchedulerMS) == TIMERR_NOERROR);

    Win32LoadXInput();

#if BUILD_INTERNAL
    DEBUGGlobalShowCursor = true;
#endif
    WNDCLASSA WindowClass = {};

    WindowClass.style = CS_HREDRAW|CS_VREDRAW|CS_OWNDC;
    WindowClass.lpfnWndProc = Win32MainWindowCallback;
    WindowClass.hInstance = Instance;
    WindowClass.hCursor = LoadCursor(0, IDC_ARROW);
    WindowClass.hbrBackground = (HBRUSH)GetStockObject(BLACK_BRUSH);
    // WindowClass.hIcon;
    WindowClass.lpszClassName = "WindowClass";

    if(RegisterClassA(&WindowClass))
    {
        HWND Window =
            CreateWindowExA(
                0, // WS_EX_TOPMOST|WS_EX_LAYERED (Passing this flag -> framerate lags),
                WindowClass.lpszClassName,
                "Fair Chance, Fair Detective",
                WS_OVERLAPPEDWINDOW,
                CW_USEDEFAULT,
                CW_USEDEFAULT,
                CW_USEDEFAULT,
                CW_USEDEFAULT,
                0,
                0,
                Instance,
                0);
        if(Window)
        {
            ToggleFullscreen(Window);
            HDC OpenGLDC = GetDC(Window);
            HGLRC OpenGLRC = Win32InitOpenGL(OpenGLDC);
            // NOTE(chowie): ReleaseDC(Window, GlobalDC); would be
            // after the creation of the low priority queue. However,
            // there's a chance that the DC gets released before
            // creating the context. Thus, passing CS_OWNDC is better!

            win32_thread_startup HighPriStartups[6] = {};
            platform_work_queue HighPriorityQueue = {};
            Win32MakeQueue(&HighPriorityQueue, Len(HighPriStartups), HighPriStartups);

            win32_thread_startup LowPriStartups[2] = {};
            platform_work_queue LowPriorityQueue = {};
            Win32MakeQueue(&LowPriorityQueue, Len(LowPriStartups), LowPriStartups);

            win32_sound_output SoundOutput = {};

            // TODO: How do we reliably query on Windows?
            s32 MonitorRefreshHz = 60;
            HDC RefreshDC = GetDC(Window);
            s32 Win32RefreshRate = GetDeviceCaps(RefreshDC, VREFRESH);
            ReleaseDC(Window, RefreshDC);
            if(Win32RefreshRate > 1)
            {
                MonitorRefreshHz = Win32RefreshRate;
            }
            f32 GameUpdateHz = (f32)(MonitorRefreshHz); // (f32)MonitorRefreshHz / 2

            // TODO: Make this sixty seconds?
            SoundOutput.SamplesPerSecond = 48000;
            SoundOutput.BytesPerSample = sizeof(s16)*2;
            SoundOutput.SecondaryBufferSize = SoundOutput.SamplesPerSecond*SoundOutput.BytesPerSample;
            // TODO: Compute the variance and see what the lowest
            // reasonable value is.
            SoundOutput.SafetyBytes = (s32)(((f32)SoundOutput.SamplesPerSecond*(f32)SoundOutput.BytesPerSample / GameUpdateHz)/3.0f);
            Win32InitDSound(Window, SoundOutput.SamplesPerSecond, SoundOutput.SecondaryBufferSize);
            Win32ClearBuffer(&SoundOutput);
            GlobalSecondaryBuffer->Play(0, 0, DSBPLAY_LOOPING);

            GlobalRunning = true;

            memory_arena FrameArena = {};

            // TODO: Decide on what push buffer size is!
            u32 PushBufferSize = Megabytes(64);
            platform_memory_block *PushBufferBlock = Win32AllocateMemory(PushBufferSize, PlatformMemory_NotRestored);
            u8 *PushBuffer = PushBufferBlock->Base;

            u32 MaxVertexCount = U16Max;
            platform_memory_block *VertexArrayBlock = Win32AllocateMemory(MaxVertexCount*sizeof(textured_vertex), PlatformMemory_NotRestored);
            textured_vertex *VertexArray = (textured_vertex *)VertexArrayBlock->Base;

            platform_memory_block *BitmapArrayBlock = Win32AllocateMemory(MaxVertexCount*sizeof(loaded_bitmap *), PlatformMemory_NotRestored);
            loaded_bitmap **BitmapArray = (loaded_bitmap **)BitmapArrayBlock->Base;

            // TODO: Pool with bitmap VirtualAlloc
            // TODO: Remove MaxPossibleOverrun?
            u32 MaxPossibleOverrun = 2*8*sizeof(u16);
            s16 *Samples = (s16 *)VirtualAlloc(0, SoundOutput.SecondaryBufferSize + MaxPossibleOverrun,
                                               MEM_RESERVE|MEM_COMMIT, PAGE_READWRITE);

#if BUILD_INTERNAL
            LPVOID BaseAddress = (LPVOID)Terabytes(2);
#else
            LPVOID BaseAddress = 0;
#endif

            game_memory GameMemory = {};
#if BUILD_INTERNAL
            GameMemory.DebugTable = GlobalDebugTable;
#endif
            GameMemory.HighPriorityQueue = &HighPriorityQueue;
            GameMemory.LowPriorityQueue = &LowPriorityQueue;
            GameMemory.PlatformAPI.AddEntry = Win32AddEntry;
            GameMemory.PlatformAPI.CompleteAllWork = Win32CompleteAllWork;

            GameMemory.PlatformAPI.GetAllFilesOfTypeBegin = Win32GetAllFilesOfTypeBegin;
            GameMemory.PlatformAPI.GetAllFilesOfTypeEnd = Win32GetAllFilesOfTypeEnd;
            GameMemory.PlatformAPI.OpenNextFile = Win32OpenNextFile;
            GameMemory.PlatformAPI.ReadDataFromFile = Win32ReadDataFromFile;
            GameMemory.PlatformAPI.FileError = Win32FileError;

            GameMemory.PlatformAPI.AllocateMemory = Win32AllocateMemory;
            GameMemory.PlatformAPI.DeallocateMemory = Win32DeallocateMemory;

#if BUILD_INTERNAL
            GameMemory.PlatformAPI.DEBUGFreeFileMemory = DEBUGPlatformFreeFileMemory;
            GameMemory.PlatformAPI.DEBUGReadEntireFile = DEBUGPlatformReadEntireFile;
            GameMemory.PlatformAPI.DEBUGWriteEntireFile = DEBUGPlatformWriteEntireFile;
            GameMemory.PlatformAPI.DEBUGExecuteSystemCommand = DEBUGExecuteSystemCommand;
            GameMemory.PlatformAPI.DEBUGGetProcessState = DEBUGGetProcessState;
            GameMemory.PlatformAPI.DEBUGGetMemoryStats = Win32GetMemoryStats;
#endif
            u32 TextureOpCount = 1024;
            platform_texture_op_queue *TextureOpQueue = &GameMemory.TextureOpQueue;
            TextureOpQueue->FirstFree = (texture_op *)VirtualAlloc(0, sizeof(texture_op)*TextureOpCount,
                                                                   MEM_RESERVE|MEM_COMMIT, PAGE_READWRITE);
            forN(u32, TextureOpIndex, TextureOpCount - 1)
            {
                texture_op *Op = TextureOpQueue->FirstFree + TextureOpIndex;
                Op->Next = TextureOpQueue->FirstFree + TextureOpIndex + 1;
            }

            Platform = GameMemory.PlatformAPI; // NOTE: Moving code back and forth between the renderer, can still be called via platform!

            if(Samples)
            {
                // TODO: This transform the game into one where you
                // have to plug the controller at startup. Not ideal!
                // Monitor XBoxControllers for being plugged in after
                // the fact! Repoll and change, but for now assume
                // they all present from the beginning!
                b32 XBoxControllerPresent[XUSER_MAX_COUNT] = {};
                forN(u32, ControllerIndex, XUSER_MAX_COUNT)
                {
                    XBoxControllerPresent[ControllerIndex] = true;
                }

                game_input Input[2] = {};
                game_input *NewInput = &Input[0];
                game_input *OldInput = &Input[1];

                LARGE_INTEGER LastCounter = Win32GetWallClock();
                LARGE_INTEGER FlipWallClock = Win32GetWallClock();

                int DebugTimeMarkerIndex = 0;
                win32_debug_time_marker DebugTimeMarkers[30] = {0};

                DWORD AudioLatencyBytes = 0;
                f32 AudioLatencySeconds = 0;
                b32 SoundIsValid = false;

                win32_game_code Game = Win32LoadGameCode(SourceGameCodeDLLFullPath,
                                                         TempGameCodeDLLFullPath,
                                                         GameCodeLockFullPath);
                DEBUGSetEventRecording(Game.IsValid);

                ShowWindow(Window, SW_SHOW);
                u32 ExpectedFramesPerUpdate = 1;
                f32 TargetSecondsPerFrame = (f32)ExpectedFramesPerUpdate /(f32)GameUpdateHz;
                while(GlobalRunning)
                {
                    {
                        DEBUG_DATA_BLOCK("Platform/Controls");
                        DEBUG_B32(GlobalPause);
                        DEBUG_B32(GlobalVulkanRenderer);
                        // STUDY: We are not storing the pointers, but
                        // pushing the values -> trivial to print but not
                        // modify. We are not doing this otherwise, we
                        // could not output transient debug values. Our
                        // debug system is set up to record frames
                        // forever, snapping a pointer would mean we'd
                        // have to leave the pointer around.
                    }

                    //
                    //
                    //

                    NewInput->dtForFrame = TargetSecondsPerFrame;

                    //
                    //
                    //

                    BEGIN_BLOCK("Input Processing");

                    game_render_commands RenderCommands = {};
                    RenderCommands.Dim = V2S(1920, 1080); // NOTE(chowie): Default non-fullscreen WinDim
                    RenderCommands.MaxPushBufferSize = PushBufferSize;
                    RenderCommands.PushBufferBase = PushBuffer;
                    RenderCommands.PushBufferDataAt = PushBuffer;
                    RenderCommands.MaxVertexCount = MaxVertexCount;
                    RenderCommands.VertexArray = VertexArray;
                    RenderCommands.QuadBitmaps = BitmapArray;
                    RenderCommands.WhiteBitmap = &OpenGL.WhiteBitmap;

                    v2s WinDim = Win32GetWinDim(Window);
                    rect2i DrawRegion = AspectRatioFit(RenderCommands.Dim, WinDim);

                    // NOTE: We can't zero everying because of the up/down state will be wrong
                    game_controller_input *OldKeyboardController = GetController(OldInput, 0);
                    game_controller_input *NewKeyboardController = GetController(NewInput, 0);
                    *NewKeyboardController = {};
                    NewKeyboardController->IsConnected = true;

                    foreach(u32, ButtonIndex, NewKeyboardController->E)
                    {
                        NewKeyboardController->E[ButtonIndex].EndedDown =
                            OldKeyboardController->E[ButtonIndex].EndedDown;
                    }

                    {
                        TIMED_BLOCK("Win32 Message Processing");
                        Win32ProcessPendingMessages(State, NewKeyboardController);
                    }

                    if(!GlobalPause)
                    {
                        {
                            TIMED_BLOCK("Mouse Position");

                            POINT MouseP;
                            GetCursorPos(&MouseP);
                            ScreenToClient(Window, &MouseP);
                            // NOTE: Mouse is on bounds, not half-coordinates, in pixels
                            v2 MouseXY = V2((f32)MouseP.x, (f32)((WinDim.Height - 1) - MouseP.y));
                            v2 MouseUV = V2(Clamp01MapToRange((f32)DrawRegion.Min.x, MouseXY.x, (f32)DrawRegion.Max.x),
                                            Clamp01MapToRange((f32)DrawRegion.Min.y, MouseXY.y, (f32)DrawRegion.Max.y));

                            NewInput->Mouse =
                            {
                                (f32)RenderCommands.Dim.Width*MouseUV.x,
                                (f32)RenderCommands.Dim.Height*MouseUV.y,
                                (f32)MouseWheelZ,
                            };

                            NewInput->ShiftDown = (GetKeyState(VK_SHIFT) & BitSet(15));
                            NewInput->AltDown = (GetKeyState(VK_MENU) & BitSet(15));
                            NewInput->ControlDown = (GetKeyState(VK_CONTROL) & BitSet(15));
                        }

                        {
                            TIMED_BLOCK("Keyboard Processing");

                            DWORD WinButtonID[PlatformMouseButton_Count]
                                {
                                    VK_LBUTTON,
                                    VK_MBUTTON,
                                    VK_RBUTTON,
                                    VK_XBUTTON1,
                                    VK_XBUTTON2,
                                };

                            forN(u32, ButtonIndex, PlatformMouseButton_Count)
                            {
                                NewInput->MouseButtons[ButtonIndex] = OldInput->MouseButtons[ButtonIndex];
                                NewInput->MouseButtons[ButtonIndex].HalfTransitionCount = 0;
                                Win32ProcessKeyboardMessage(&NewInput->MouseButtons[ButtonIndex],
                                                            GetKeyState(WinButtonID[ButtonIndex]) & BitSet(15));
                            }
                        }

                        {
                            TIMED_BLOCK("XBox Controllers");

                            // TODO: Need to not poll disconnected controllers to avoid
                            // xinput framerate hit on older libraries
                            // TODO: Should we poll this more frequently?
                            DWORD MaxControllerCount = XUSER_MAX_COUNT;
                            if(MaxControllerCount > (Len(NewInput->Controllers) -1))
                            {
                                MaxControllerCount = (Len(NewInput->Controllers) -1);
                            }

                            forN(DWORD, ControllerIndex, MaxControllerCount)
                            {
                                DWORD OurControllerIndex = ControllerIndex + 1;
                                game_controller_input *OldController = GetController(OldInput, OurControllerIndex);
                                game_controller_input *NewController = GetController(NewInput, OurControllerIndex);

                                XINPUT_STATE ControllerState;
                                if(XBoxControllerPresent[ControllerIndex] &&
                                   XInputGetState(ControllerIndex, &ControllerState) == ERROR_SUCCESS)
                                {
                                    NewController->IsConnected = true;
                                    NewController->IsAnalog = OldController->IsAnalog;

                                    // NOTE: This controller is plugged in
                                    // NOTE: See if ControllerState.dwPacketNumber increments too rapidly
                                    XINPUT_GAMEPAD *Pad = &ControllerState.Gamepad;

                                    // TODO: This is a square deadzone, check XInput to verify
                                    // that the deadzone is "round". Do right_thumb too!
                                    // XINPUT_GAMEPAD_RIGHT_THUMB_DEADZONE
                                    NewController->StickAverage.x = Win32ProcessStickValue(
                                        Pad->sThumbLX, XINPUT_GAMEPAD_LEFT_THUMB_DEADZONE);
                                    NewController->StickAverage.y = Win32ProcessStickValue(
                                        Pad->sThumbLY, XINPUT_GAMEPAD_LEFT_THUMB_DEADZONE);

                                    if((NewController->StickAverage.x != 0.0f) ||
                                       (NewController->StickAverage.y != 0.0f))
                                    {
                                        NewController->IsAnalog = true;
                                    }

                                    if(Pad->wButtons & XINPUT_GAMEPAD_DPAD_UP)
                                    {
                                        NewController->StickAverage.y = 1.0f;
                                        NewController->IsAnalog = false;
                                    }

                                    if(Pad->wButtons & XINPUT_GAMEPAD_DPAD_DOWN)
                                    {
                                        NewController->StickAverage.y = -1.0f;
                                        NewController->IsAnalog = false;
                                    }

                                    if(Pad->wButtons & XINPUT_GAMEPAD_DPAD_LEFT)
                                    {
                                        NewController->StickAverage.x = -1.0f;
                                        NewController->IsAnalog = false;
                                    }

                                    if(Pad->wButtons & XINPUT_GAMEPAD_DPAD_RIGHT)
                                    {
                                        NewController->StickAverage.x = 1.0f;
                                        NewController->IsAnalog = false;
                                    }

                                    f32 Threshold = 0.5f;
                                    Win32ProcessXInputDigitalButton(
                                        (NewController->StickAverage.x < -Threshold) ? 1 : 0,
                                        &OldController->MoveLeft, 1,
                                        &NewController->MoveLeft);
                                    Win32ProcessXInputDigitalButton(
                                        (NewController->StickAverage.x > Threshold) ? 1 : 0,
                                        &OldController->MoveRight, 1,
                                        &NewController->MoveRight);
                                    Win32ProcessXInputDigitalButton(
                                        (NewController->StickAverage.y < -Threshold) ? 1 : 0,
                                        &OldController->MoveDown, 1,
                                        &NewController->MoveDown);
                                    Win32ProcessXInputDigitalButton(
                                        (NewController->StickAverage.y > Threshold) ? 1 : 0,
                                        &OldController->MoveUp, 1,
                                        &NewController->MoveUp);

                                    Win32ProcessXInputDigitalButton(Pad->wButtons,
                                                                    &OldController->ActionDown, XINPUT_GAMEPAD_A,
                                                                    &NewController->ActionDown);
                                    Win32ProcessXInputDigitalButton(Pad->wButtons,
                                                                    &OldController->ActionRight, XINPUT_GAMEPAD_B,
                                                                    &NewController->ActionRight);
                                    Win32ProcessXInputDigitalButton(Pad->wButtons,
                                                                    &OldController->ActionLeft, XINPUT_GAMEPAD_X,
                                                                    &NewController->ActionLeft);
                                    Win32ProcessXInputDigitalButton(Pad->wButtons,
                                                                    &OldController->ActionUp, XINPUT_GAMEPAD_Y,
                                                                    &NewController->ActionUp);
                                    Win32ProcessXInputDigitalButton(Pad->wButtons,
                                                                    &OldController->LeftShoulder, XINPUT_GAMEPAD_LEFT_SHOULDER,
                                                                    &NewController->LeftShoulder);
                                    Win32ProcessXInputDigitalButton(Pad->wButtons,
                                                                    &OldController->RightShoulder, XINPUT_GAMEPAD_RIGHT_SHOULDER,
                                                                    &NewController->RightShoulder);

                                    Win32ProcessXInputDigitalButton(Pad->wButtons,
                                                                    &OldController->Start, XINPUT_GAMEPAD_START,
                                                                    &NewController->Start);
                                    Win32ProcessXInputDigitalButton(Pad->wButtons,
                                                                    &OldController->Back, XINPUT_GAMEPAD_BACK,
                                                                    &NewController->Back);
                                }
                                else
                                {
                                    // NOTE: The controller is not available
                                    NewController->IsConnected = false;
                                    XBoxControllerPresent[ControllerIndex] = false;
                                }
                            }
                        }
                    }
                    END_BLOCK();

                    //
                    //
                    //

                    BEGIN_BLOCK("Game Update");

                    if(!GlobalPause)
                    {
                        if(State->InputRecordingIndex)
                        {
                            Win32RecordInput(State, NewInput);
                        }

                        if(State->InputPlayingIndex)
                        {
                            game_input Temp = *NewInput;
                            Win32PlayBackInput(State, NewInput);
                            forN(u32, MouseButtonIndex, PlatformMouseButton_Count)
                            {
                                NewInput->MouseButtons[MouseButtonIndex] = Temp.MouseButtons[MouseButtonIndex];
                            }

                            NewInput->Mouse = Temp.Mouse;
                        }
                        if(Game.UpdateAndRender)
                        {
                            Game.UpdateAndRender(&GameMemory, NewInput, &RenderCommands);
                            if(NewInput->QuitRequested)
                            {
                                GlobalRunning = false;
                            }
//                            HandleDebugCycleCounters(&GameMemory);
                            // NOTE: Another way is to 0 out the memory with ZeroSize or the Windows call
                        }
                    }
                    END_BLOCK();

                    //
                    //
                    //

                    BEGIN_BLOCK("Audio Update");

                    if(!GlobalPause)
                    {
                        LARGE_INTEGER AudioWallClock = Win32GetWallClock();
                        f32 FromBeginToAudioSeconds = Win32GetSecondsElapsed(FlipWallClock, AudioWallClock);

                        DWORD PlayCursor;
                        DWORD WriteCursor;
                        if(GlobalSecondaryBuffer->GetCurrentPosition(&PlayCursor, &WriteCursor) == DS_OK)
                        {
                            // NOTE:
                            //
                            // RESOURCE: https://gist.github.com/namandixit/fb4df2862a5b4be817b68d7d841a2fe3 
                            // Sound output computation.
                            //
                            // We define a safety value that is the number of
                            // samples we think our game update loop may vary
                            // by (let's say up to 2ms).
                            //
                            // When we wake up to write audio, we will look
                            // and see what the PlayCursor position is, and we
                            // will forecast ahead where we think the
                            // PlayCursor will be on the next frame boundary.
                            //
                            // We will then look to see if the WriteCursor is
                            // before that by at least our safety value. If it
                            // is, the target fill position is that frame
                            // boundary plus one frame. This gives us perfect
                            // audio sync in case of a card that has a low
                            // enough latency.
                            //
                            // If the WriteCursor is _after_ that safety
                            // margin, then we assume we can never sync the
                            // audio perfectly, so we will write one frame's
                            // worth of audio plus the safety margin's worth
                            // of guard samples.

                            if(!SoundIsValid)
                            {
                                SoundOutput.RunningSampleIndex = WriteCursor / SoundOutput.BytesPerSample;
                                SoundIsValid = true;
                            }
                        
                            DWORD ByteToLock = ((SoundOutput.RunningSampleIndex *SoundOutput.BytesPerSample) %
                                                SoundOutput.SecondaryBufferSize);

                            DWORD ExpectedSoundBytesPerFrame =
                                (int)((f32)(SoundOutput.SamplesPerSecond*SoundOutput.BytesPerSample) /
                                      GameUpdateHz);
                            f32 ExpectedSecondsUntilFlip = (TargetSecondsPerFrame - FromBeginToAudioSeconds);
                            DWORD ExpectedBytesUntilFlip = (DWORD)((ExpectedSecondsUntilFlip/TargetSecondsPerFrame)*(f32)ExpectedSoundBytesPerFrame);

                            DWORD ExpectedFrameBoundaryByte = PlayCursor + ExpectedBytesUntilFlip;

                            DWORD SafeWriteCursor = WriteCursor;
                            if(SafeWriteCursor < PlayCursor)
                            {
                                SafeWriteCursor += SoundOutput.SecondaryBufferSize;
                            }
                            Assert(SafeWriteCursor >= PlayCursor);
                            SafeWriteCursor += SoundOutput.SafetyBytes;
                        
                            b32 AudioCardIsLowLatency = (SafeWriteCursor < ExpectedFrameBoundaryByte);

                            DWORD TargetCursor = 0;
                            if(AudioCardIsLowLatency)
                            {
                                TargetCursor = (ExpectedFrameBoundaryByte + ExpectedSoundBytesPerFrame);
                            }
                            else
                            {
                                TargetCursor = (WriteCursor + ExpectedSoundBytesPerFrame +
                                                SoundOutput.SafetyBytes);
                            }
                            TargetCursor = (TargetCursor % SoundOutput.SecondaryBufferSize);

                            DWORD BytesToWrite = 0;
                            if(ByteToLock > TargetCursor)
                            {
                                // NOTE: Two writes for wrapping
                                BytesToWrite = (SoundOutput.SecondaryBufferSize - ByteToLock);
                                BytesToWrite += TargetCursor;
                            }
                            else
                            {
                                BytesToWrite = TargetCursor - ByteToLock;
                            }

                            game_sound_output_buffer SoundBuffer = {};
                            SoundBuffer.SamplesPerSecond = SoundOutput.SamplesPerSecond;
                            // NOTE: Divides by stereo paired 16
                            SoundBuffer.SampleCount = Align8(BytesToWrite / SoundOutput.BytesPerSample);
                            // NOTE: Change to what it would have been if it had come out correctly in the first place
                            BytesToWrite = SoundBuffer.SampleCount*SoundOutput.BytesPerSample;
                            SoundBuffer.Samples = Samples;
                            if(Game.GetSoundSamples)
                            {
                                Game.GetSoundSamples(&GameMemory, &SoundBuffer);
                            }
                        
#if BUILD_INTERNAL
                            win32_debug_time_marker *Marker = &DebugTimeMarkers[DebugTimeMarkerIndex];
                            Marker->OutputPlayCursor = PlayCursor;
                            Marker->OutputWriteCursor = WriteCursor;
                            Marker->OutputLocation = ByteToLock;
                            Marker->OutputByteCount = BytesToWrite;
                            Marker->ExpectedFlipPlayCursor = ExpectedFrameBoundaryByte;

                            DWORD UnwrappedWriteCursor = WriteCursor;
                            if(UnwrappedWriteCursor < PlayCursor)
                            {
                                UnwrappedWriteCursor += SoundOutput.SecondaryBufferSize;
                            }
                            AudioLatencyBytes = UnwrappedWriteCursor - PlayCursor;
                            AudioLatencySeconds =
                                (((f32)AudioLatencyBytes / (f32)SoundOutput.BytesPerSample) /
                                 (f32)SoundOutput.SamplesPerSecond);
#endif
                            Win32FillSoundBuffer(&SoundOutput, ByteToLock, BytesToWrite, &SoundBuffer);
                        }
                        else
                        {
                            SoundIsValid = false;
                        }
                    }
                    END_BLOCK();

                    //
                    //
                    //

#if BUILD_INTERNAL
                    BEGIN_BLOCK("Debug Collation");

                    FILETIME NewDLLWriteTime = Win32GetLastWriteTime(SourceGameCodeDLLFullPath);
                    b32 ExecutableNeedsToBeReloaded =
                        (CompareFileTime(&NewDLLWriteTime, &Game.DLLLastWriteTime) != 0);

                    GameMemory.ExecutableReloaded = false;
                    if(ExecutableNeedsToBeReloaded)
                    {
                        // NOTE: Flush queues
                        Win32CompleteAllWork(&HighPriorityQueue);
                        Win32CompleteAllWork(&LowPriorityQueue);
                        DEBUGSetEventRecording(false);
                    }

                    if(Game.DEBUGFrameEnd)
                    {
                        // NOTE: Give debug system to do the final collation round
                        Game.DEBUGFrameEnd(&GameMemory, NewInput, &RenderCommands);
                    }

                    if(ExecutableNeedsToBeReloaded)
                    {
                        Win32UnloadGameCode(&Game);
                        for(u32 LoadTryIndex = 0;
                            !Game.IsValid && (LoadTryIndex < 100);
                            ++LoadTryIndex)
                        {
                            Game = Win32LoadGameCode(SourceGameCodeDLLFullPath,
                                                     TempGameCodeDLLFullPath,
                                                     GameCodeLockFullPath);
                            Sleep(100);
                        }

                        // NOTE: Leaves it unlocked in between two lines.
                        // Because DLL is not being reloaded again, is locked
                        // while it is being used.
                        GameMemory.ExecutableReloaded = true;
                        DEBUGSetEventRecording(Game.IsValid);
                    }

                    END_BLOCK();
#endif

                    //
                    //
                    //

                    BEGIN_BLOCK("Frame Display");

                    BeginTicketMutex(&TextureOpQueue->Mutex);
                    texture_op *FirstTextureOp = TextureOpQueue->First;
                    texture_op *LastTextureOp  = TextureOpQueue->Last;
                    TextureOpQueue->Last = TextureOpQueue->First = 0; // STUDY: Same as separating them both "... = 0"
                    EndTicketMutex(&TextureOpQueue->Mutex);

                    if(FirstTextureOp)
                    {
                        Assert(LastTextureOp);
                        OpenGLManageTextures(FirstTextureOp);
                        BeginTicketMutex(&TextureOpQueue->Mutex);
                        LastTextureOp->Next = TextureOpQueue->FirstFree;
                        TextureOpQueue->FirstFree = FirstTextureOp;
                        EndTicketMutex(&TextureOpQueue->Mutex);
                    }

                    HDC DeviceContext = GetDC(Window);
                    Win32DisplayBufferInWindow(&RenderCommands, DeviceContext,
                                               DrawRegion, WinDim, &FrameArena);
                    ReleaseDC(Window, DeviceContext);

                    FlipWallClock = Win32GetWallClock();

                    Swap(game_input *, NewInput, OldInput);

                    END_BLOCK();

                    LARGE_INTEGER EndCounter = Win32GetWallClock();

                    //
                    // Timestep fix
                    //

                    f32 MeasuredSecondsPerFrame = Win32GetSecondsElapsed(LastCounter, EndCounter);
                    f32 ExactTargetFramesPerUpdate = MeasuredSecondsPerFrame*(f32)MonitorRefreshHz;
                    u32 NewExpectedFramesPerUpdate = RoundF32ToU32(ExactTargetFramesPerUpdate); // NOTE(chowie): Rounding trick to make f64 timestep work.
                    ExpectedFramesPerUpdate = NewExpectedFramesPerUpdate;

                    TargetSecondsPerFrame = MeasuredSecondsPerFrame;

                    //
                    //
                    //

                    // NOTE: Frame marker happens after debug is drawn, the mostrecentframe is not done yet.
                    FRAME_MARKER(Win32GetSecondsElapsed(LastCounter, EndCounter));
                    LastCounter = EndCounter;
                }
            }
            else
            {
                // TODO: Logging
            }
        }
        else
        {
            // TODO: Logging.
        }
    }
    else
    {
        // TODO: Logging.
    }

    return(0);
}

