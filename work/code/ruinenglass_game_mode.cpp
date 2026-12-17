/* ========================================================================
   $File: $
   $Date: $
   $Revision: $
   $Creator: Michael Chow $
   $Notice: $
   ======================================================================== */

#include "ruinenglass_game_mode.h"

internal void
SetGameMode(game_state *GameState, tran_state *TranState, enum32(game_mode) GameMode)
{
    b32 NeedToWait = false;
    foreach(u32, TaskIndex, TranState->Tasks)
    {
        NeedToWait = (NeedToWait || TranState->Tasks[TaskIndex].DependsOnGameMode);
    }
    if(NeedToWait)
    {
        Platform.CompleteAllWork(TranState->LowPriorityQueue);
    }
    Clear(&GameState->ModeArena);
    GameState->GameMode = GameMode;
}

// COULDDO: Move this somewhere else?
// NOTE: Begin farming off tasks
internal task_with_memory *
BeginTaskWithMemory(tran_state *TranState, b32 DependsOnGameMode)
{
    task_with_memory *FoundTask = 0;
    foreach(u32, TaskIndex, TranState->Tasks)
    {
        task_with_memory *Task = TranState->Tasks + TaskIndex;
        if(!Task->BeingUsed)
        {
            FoundTask = Task;
            Task->BeingUsed = true;
            Task->DependsOnGameMode = DependsOnGameMode;
            Task->MemoryFlush = BeginTemporaryMemory(&Task->Arena);
            break;
        }
    }

    return(FoundTask);
}

// NOTE: Assured that you have tasks
internal void
EndTaskWithMemory(task_with_memory *Task)
{
    EndTemporaryMemory(Task->MemoryFlush);

    CompletePreviousWritesBeforeFutureWrites;
    Task->BeingUsed = false;
}

