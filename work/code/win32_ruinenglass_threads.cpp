/* ========================================================================
   $File: $
   $Date: $
   $Revision: $
   $Creator: Michael Chow $
   $Notice: $
   ======================================================================== */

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

//
// Memory
//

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

