/* ========================================================================
   $File: $
   $Date: $
   $Revision: $
   $Creator: Michael Chow $
   $Notice: $
   ======================================================================== */

//
// Hot Reloading
//

// NOTE: Never use MAX_PATH in user-facing code, since it can be
// dangerous, and lead to bad results (a truncated file path if it was
// larger than what was passed in).
internal void
Win32GetEXEFileName(win32_state *State)
{
    DWORD SizeOfFileName = GetModuleFileNameA(0, State->EXEFileName, sizeof(State->EXEFileName));
    string EXEString = WrapZ(State->EXEFileName);
    State->OnePastLastEXEFileNameSlash = SkipLastSlash(EXEString);
}

internal void
Win32BuildEXEPathFileName(win32_state *State, string FileName,
                          int DestCount, char *Dest)
{
    string EXEString = WrapZ(State->EXEFileName);
    string Chop = ChopLastSlash(EXEString);
    CatStrings(Chop.Size + 1, (char *)Chop.Data,
               FileName.Size, (char *)FileName.Data, DestCount, Dest);
}

internal void
Win32GetInputFileLocation(win32_state *State, b32 InputStream,
                          int SlotIndex, int DestCount, char *Dest)
{
    char Temp[64];
    wsprintf(Temp, "loop_edit_%d_%s.hmi", SlotIndex, InputStream ? "input" : "state");
    Win32BuildEXEPathFileName(State, WrapZ(Temp), DestCount, Dest);
}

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

internal void
Win32UnloadGameCode(win32_game_code *GameCode)
{
    if(GameCode->DLL)
    {
        FreeLibrary(GameCode->DLL);
        GameCode->DLL = 0;
    }

    GameCode->IsValid = false;
    ZeroArray(Len(Win32GameFunctionTableNames), GameCode->Function.Signatures);
}

internal void
Win32LoadGameCode(win32_game_code *GameCode)
{
    WIN32_FILE_ATTRIBUTE_DATA Ignored;
    if(!GetFileAttributesExA(GameCode->Path.Lock.FileName, GetFileExInfoStandard, &Ignored))
    {
        GameCode->DLLLastWriteTime = Win32GetLastWriteTime(GameCode->Path.Game.FileName);
    
        CopyFile(GameCode->Path.Game.FileName, GameCode->Path.Temp.FileName, FALSE);

        GameCode->DLL = LoadLibraryA(GameCode->Path.Temp.FileName);
        if(GameCode->DLL)
        {
            GameCode->IsValid = true;
            forN(u32, FunctionIndex, Len(Win32GameFunctionTableNames))
            {
                void *Function = GetProcAddress(GameCode->DLL, (char *)GameCode->Function.Names[FunctionIndex].Data);
                if(Function)
                {
                    GameCode->Function.Signatures[FunctionIndex] = Function;
                }
                else
                {
                    // TODO(chowie): Display error message here?
                    GameCode->IsValid = false;
                }
            }
        }
    }

    if(!GameCode->IsValid)
    {
        Win32UnloadGameCode(GameCode);
    }
}

//
// Live Loop
//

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

