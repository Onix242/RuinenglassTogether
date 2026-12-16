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

platform_api Platform;

#if BUILD_INTERNAL
global debug_table GlobalDebugTable_;
debug_table *GlobalDebugTable = &GlobalDebugTable_;
#endif

// TODO: Remove DirectSound (dsound) lib to enable #LEAN_AND_MEAN
// #define WIN32_LEAN_AND_MEAN
#define VC_EXTRA_LEAN
#define COBJMACROS
#define NOMINMAX

#include <windows.h>
#include <xinput.h>
#include <dsound.h>

global LPDIRECTSOUNDBUFFER GlobalSecondaryBuffer;
global s64 GlobalPerfCountFrequency;
global b32 GlobalVulkanRenderer;
global b32 GlobalRunning;
global s32 GlobalMouseWheelZ;
global b32 GlobalPause; // TODO: Fix! Currently blacks the screen render.
global b32 DEBUGGlobalShowCursor;
global WINDOWPLACEMENT GlobalWindowPosition = {sizeof(GlobalWindowPosition)};

#include "win32_target_ruinenglass.h"
global win32_state GlobalWin32State;

#include "win32_ruinenglass_debug_replay.cpp"
#include "win32_ruinenglass_audio.cpp"
#include "win32_ruinenglass_file.cpp"
#include "win32_ruinenglass_threads.cpp"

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
// External Input Processing
//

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

internal f32
Win32ProcessTriggerValue(BYTE Value, SHORT DeadZoneThreshold)
{
    f32 Result = 0;
    if(Value > DeadZoneThreshold)
    {
        Result = (f32)((Value - DeadZoneThreshold) / (255.0f - DeadZoneThreshold));
    }

    return(Result);
}

internal void
Win32SetControllerVibration(void)
{
    XINPUT_VIBRATION Vibration;
    Vibration.wLeftMotorSpeed = 6000;
    Vibration.wRightMotorSpeed = 6000;
    XInputSetState(0, &Vibration);
}

//
//
//

// RESOURCE(Raymond Chen): https://devblogs.microsoft.com/oldnewthing/20100412-00/?p=14353
internal void
ToggleFullscreen(HWND Window)
{
    DWORD Style = GetWindowLong(Window, GWL_STYLE);
    if(Style & WS_OVERLAPPEDWINDOW)
    {
        MONITORINFO MonitorInfo = {sizeof(MonitorInfo)};
        if(GetWindowPlacement(Window, &GlobalWindowPosition) &&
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
                    if(VKCode == Global_MoveUp)
                    {
                        Win32ProcessKeyboardMessage(&KeyboardController->MoveUp, IsDown);
                    }
                    else if(VKCode == Global_MoveLeft)
                    {
                        Win32ProcessKeyboardMessage(&KeyboardController->MoveLeft, IsDown);
                    }
                    else if(VKCode == Global_MoveDown)
                    {
                        Win32ProcessKeyboardMessage(&KeyboardController->MoveDown, IsDown);
                    }
                    else if(VKCode == Global_MoveRight)
                    {
                        Win32ProcessKeyboardMessage(&KeyboardController->MoveRight, IsDown);
                    }
                    else if(VKCode == Global_LeftShoulder)
                    {
                        Win32ProcessKeyboardMessage(&KeyboardController->LeftShoulder, IsDown);
                    }
                    else if(VKCode == Global_RightShoulder)
                    {
                        Win32ProcessKeyboardMessage(&KeyboardController->RightShoulder, IsDown);
                    }
                    else if(VKCode == Global_LeftTrigger)
                    {
                        Win32ProcessKeyboardMessage(&KeyboardController->LeftTrigger, IsDown);
                    }
                    else if(VKCode == Global_RightTrigger)
                    {
                        Win32ProcessKeyboardMessage(&KeyboardController->RightTrigger, IsDown);
                    }
                    else if(VKCode == Global_ActionUp)
                    {
                        Win32ProcessKeyboardMessage(&KeyboardController->ActionUp, IsDown);
                    }
                    else if(VKCode == VK_LEFT) // TODO: Change mapping to platform independent?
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

                    if(IsDown && AltKeyWasDown)
                    {
                        if(VKCode == 'P')
                        {
                            GlobalPause = !GlobalPause;
                        }

                        if(VKCode == VK_F4)
                        {
                            GlobalRunning = false;
                        }

                        if(VKCode == VK_RETURN)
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

        // COULDDO: Strict ratio sizing of window?
//        case WM_SIZING: {
//            RECT* rc = (RECT*)LParam;
//            const double targetAspect = 16.0 / 9.0;
//
//            RECT client = { 0, 0, 100, 100 };
//            DWORD style = (DWORD)GetWindowLongPtr(Window, GWL_STYLE);
//            DWORD exStyle = (DWORD)GetWindowLongPtr(Window, GWL_EXSTYLE);
//            AdjustWindowRectEx(&client, style, FALSE, exStyle);
//            int chromeW = (client.right - client.left) - 100;
//            int chromeH = (client.bottom - client.top) - 100;
//
//            int totalW = rc->right - rc->left;
//            int totalH = rc->bottom - rc->top;
//            int cw = Max(1, totalW - chromeW);
//            int ch = Max(1, totalH - chromeH);
//
//            switch (WParam) {
//                case WMSZ_LEFT:
//                case WMSZ_RIGHT:
//                    ch = (int)(cw / targetAspect + 0.5);
//                    rc->bottom = rc->top + ch + chromeH;
//                    break;
//
//                case WMSZ_TOP:
//                case WMSZ_BOTTOM:
//                    cw = (int)(ch * targetAspect + 0.5);
//                    rc->right = rc->left + cw + chromeW;
//                    break;
//
//                default: { // Corners: adjust height from width
//                    ch = (int)(cw / targetAspect + 0.5);
//                    if (WParam == WMSZ_TOPLEFT || WParam == WMSZ_TOPRIGHT) {
//                        rc->top = rc->bottom - (ch + chromeH);
//                    } else {
//                        rc->bottom = rc->top + ch + chromeH;
//                    }
//                    break;
//                }
//            }
//            return TRUE;
//        }

        case WM_DESTROY:
        {
            // COULDDO: Handle this as an error - recreate window?
            GlobalRunning = false;
        } break;

        case WM_SYSKEYDOWN:
        case WM_SYSKEYUP:
        case WM_KEYDOWN:
        case WM_KEYUP:
        {
            Assert(!"Keyboard came in a non-dispatched message!");
        } break;

        case WM_MOUSEWHEEL:
        {
            // NOTE(chowie): OpenGL-style Normalised coord,
            // -1 (rotated backward = toward user) or
            // 1 (rotated forward = away from user)
            s32 Delta = GET_WHEEL_DELTA_WPARAM(WParam);
            GlobalMouseWheelZ = Delta / WHEEL_DELTA; // COULDDO: += for stepped view?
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

//    if(GlobalVulkanRenderer)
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

int WINAPI
wWinMain(HINSTANCE Instance,
         HINSTANCE PrevInstance,
         PWSTR CommandLine,
         int ShowCode)
{
    // NOTE(chowie): DpiAwareness must be at the beginning of entry point
    SetProcessDpiAwarenessContext(DPI_AWARENESS_CONTEXT_PER_MONITOR_AWARE_V2);
//    SetProcessDPIAware();

    DEBUGSetEventRecording(true);

    LARGE_INTEGER PerfCountFrequencyResult;
    QueryPerformanceFrequency(&PerfCountFrequencyResult);
    GlobalPerfCountFrequency = PerfCountFrequencyResult.QuadPart;

    win32_state *State = &GlobalWin32State;
    State->MemorySentinel.Prev = &State->MemorySentinel;
    State->MemorySentinel.Next = &State->MemorySentinel;

    Win32GetEXEFileName(State);

    char SourceGameCodeDLLPath[WIN32_STATE_FILE_NAME_COUNT];
    Win32BuildEXEPathFileName(State, CONST_STRING("platform_ruinenglass.dll"),
                              sizeof(SourceGameCodeDLLPath), SourceGameCodeDLLPath);

    char TempGameCodeDLLPath[WIN32_STATE_FILE_NAME_COUNT];
    Win32BuildEXEPathFileName(State, CONST_STRING("platform_ruinenglass_temp.dll"),
                              sizeof(TempGameCodeDLLPath), TempGameCodeDLLPath);

    char GameCodeLockDLLPath[WIN32_STATE_FILE_NAME_COUNT];
    Win32BuildEXEPathFileName(State, CONST_STRING("lock.tmp"),
                              sizeof(GameCodeLockDLLPath), GameCodeLockDLLPath);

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
        HWND Window = CreateWindowExA(0, // WS_EX_TOPMOST|WS_EX_LAYERED (Passing this flag -> framerate lags),
                                      WindowClass.lpszClassName, "Fair Chance, Fair Detective", WS_OVERLAPPEDWINDOW,
                                      CW_USEDEFAULT, CW_USEDEFAULT, CW_USEDEFAULT, CW_USEDEFAULT,
                                      0, 0, Instance, 0);
        if(Window)
        {
            ToggleFullscreen(Window);
            HDC OpenGLDC = GetDC(Window);
            HGLRC OpenGLRC = Win32InitOpenGL(OpenGLDC);
            // NOTE(chowie): ReleaseDC(Window, GlobalDC); would be
            // after the creation of the low priority queue. However,
            // there's a chance that the DC gets released before
            // creating the context. Thus, passing CS_OWNDC is better!

            s32 MonitorRefreshHz = GetWindowRefreshHz(Window);
            HDC RefreshDC = GetDC(Window);
            s32 Win32RefreshRate = GetDeviceCaps(RefreshDC, VREFRESH);
            ReleaseDC(Window, RefreshDC);
            if(Win32RefreshRate > 1)
            {
                MonitorRefreshHz = Win32RefreshRate;
            }
            f32 GameUpdateHz = (f32)(MonitorRefreshHz);

            //
            // Memory Defines
            //

            win32_thread_startup HighPriStartups[6] = {};
            platform_work_queue HighPriorityQueue = {};
            Win32MakeQueue(&HighPriorityQueue, Len(HighPriStartups), HighPriStartups);

            win32_thread_startup LowPriStartups[2] = {};
            platform_work_queue LowPriorityQueue = {};
            Win32MakeQueue(&LowPriorityQueue, Len(LowPriStartups), LowPriStartups);

            win32_sound_output SoundOutput = {};
            SoundOutput.SamplesPerSecond = 48000; // TODO: Make this sixty seconds?
            SoundOutput.BytesPerSample = sizeof(s16)*2;
            SoundOutput.SecondaryBufferSize = SoundOutput.SamplesPerSecond*SoundOutput.BytesPerSample;
            // TODO: Compute the variance and see what the lowest
            // reasonable value is.
            SoundOutput.SafetyBytes = (s32)(((f32)SoundOutput.SamplesPerSecond*(f32)SoundOutput.BytesPerSample / GameUpdateHz)/3.0f);
            Win32InitDSound(Window, SoundOutput.SamplesPerSecond, SoundOutput.SecondaryBufferSize);
            Win32ClearBuffer(&SoundOutput);
            GlobalSecondaryBuffer->Play(0, 0, DSBPLAY_LOOPING);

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

            //
            // Platform API Defines
            //

            game_memory GameMemory = {};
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
            GameMemory.DebugTable = GlobalDebugTable;
            GameMemory.PlatformAPI.DEBUGGetMemoryStats = Win32GetMemoryStats;
#endif

            Platform = GameMemory.PlatformAPI; // NOTE: Moves code back-and-forth between the renderer, can still be called via platform!

            //
            //
            //

            u32 TextureOpCount = 1024;
            platform_texture_op_queue *TextureOpQueue = &GameMemory.TextureOpQueue;
            TextureOpQueue->FirstFree = (texture_op *)VirtualAlloc(0, sizeof(texture_op)*TextureOpCount,
                                                                   MEM_RESERVE|MEM_COMMIT, PAGE_READWRITE);
            forN(u32, TextureOpIndex, TextureOpCount - 1)
            {
                texture_op *Op = TextureOpQueue->FirstFree + TextureOpIndex;
                Op->Next = TextureOpQueue->FirstFree + TextureOpIndex + 1;
            }

            memory_arena FrameArena = {};
            if(Samples)
            {
                LARGE_INTEGER LastCounter = Win32GetWallClock();
                LARGE_INTEGER FlipWallClock = Win32GetWallClock();

                // TODO: This transforms the game into one where you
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

                int DebugTimeMarkerIndex = 0;
                win32_debug_time_marker DebugTimeMarkers[30] = {0};

                DWORD AudioLatencyBytes = 0;
                f32 AudioLatencySeconds = 0;
                b32 SoundIsValid = false;

                win32_game_code Game = Win32LoadGameCode(WrapZ(SourceGameCodeDLLPath),
                                                         WrapZ(TempGameCodeDLLPath),
                                                         WrapZ(GameCodeLockDLLPath));
                DEBUGSetEventRecording(Game.IsValid);

                ShowWindow(Window, SW_SHOW);
                u32 ExpectedFramesPerUpdate = 1;
                f32 TargetSecondsPerFrame = (f32)ExpectedFramesPerUpdate/(f32)GameUpdateHz;
                GlobalRunning = true;
                while(GlobalRunning)
                {
                    NewInput->dtForFrame = TargetSecondsPerFrame;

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

                    BEGIN_BLOCK("Input Processing");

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

                    game_render_commands RenderCommands = {};
                    RenderCommands.Dim = V2S(GetSystemMetrics(SM_CXSCREEN), GetSystemMetrics(SM_CYSCREEN)); // NOTE(chowie): Default non-fullscreen WinDim
                    RenderCommands.MaxPushBufferSize = PushBufferSize;
                    RenderCommands.PushBufferBase = PushBuffer;
                    RenderCommands.PushBufferDataAt = PushBuffer;
                    RenderCommands.MaxVertexCount = MaxVertexCount;
                    RenderCommands.VertexArray = VertexArray;
                    RenderCommands.QuadBitmaps = BitmapArray;
                    RenderCommands.WhiteBitmap = &OpenGL.WhiteBitmap;

                    v2s WinDim = Win32GetWinDim(Window);
                    rect2i DrawRegion = AspectRatioFit(RenderCommands.Dim, WinDim);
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
                                (f32)Global_Simulation_InvertedZoom*GlobalMouseWheelZ,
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

                            // IMPORTANT: Currently you have to plug
                            // the controller first before starting
                            // the game. Change this to at any time?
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

                                    // COULDDO: See if ControllerState.dwPacketNumber increments too rapidly
                                    XINPUT_GAMEPAD *Pad = &ControllerState.Gamepad;

                                    // COULDDO: This is a square deadzone, check XInput to verify
                                    // that the deadzone is "round".
                                    NewController->LStickAverage.x = Win32ProcessStickValue(
                                        Pad->sThumbLX, XINPUT_GAMEPAD_LEFT_THUMB_DEADZONE);
                                    NewController->LStickAverage.y = Win32ProcessStickValue(
                                        Pad->sThumbLY, XINPUT_GAMEPAD_LEFT_THUMB_DEADZONE);
                                    NewController->RStickAverage.x = Win32ProcessStickValue(
                                        Pad->sThumbRX, XINPUT_GAMEPAD_RIGHT_THUMB_DEADZONE);
                                    NewController->RStickAverage.y = Win32ProcessStickValue(
                                        Pad->sThumbRY, XINPUT_GAMEPAD_RIGHT_THUMB_DEADZONE);

                                    NewController->LTriggerAverage = Win32ProcessTriggerValue(
                                        Pad->bLeftTrigger, XINPUT_GAMEPAD_TRIGGER_THRESHOLD);
                                    NewController->RTriggerAverage = Win32ProcessTriggerValue(
                                        Pad->bRightTrigger, XINPUT_GAMEPAD_TRIGGER_THRESHOLD);

                                    if(Global_Simulation_Vibration)
                                    {
                                        if(NewController->IsVibration)
                                        {
                                            Win32SetControllerVibration();
                                        }
                                    }

                                    if((NewController->LStickAverage.x != 0.0f) ||
                                       (NewController->LStickAverage.y != 0.0f) ||
                                       (NewController->RStickAverage.x != 0.0f) ||
                                       (NewController->RStickAverage.y != 0.0f))
                                    {
                                        NewController->IsAnalog = true;
                                    }

                                    if(Pad->wButtons & XINPUT_GAMEPAD_DPAD_UP)
                                    {
                                        NewController->LStickAverage.y = 1.0f;
                                        NewController->IsAnalog = false;
                                    }

                                    if(Pad->wButtons & XINPUT_GAMEPAD_DPAD_DOWN)
                                    {
                                        NewController->LStickAverage.y = -1.0f;
                                        NewController->IsAnalog = false;
                                    }

                                    if(Pad->wButtons & XINPUT_GAMEPAD_DPAD_LEFT)
                                    {
                                        NewController->LStickAverage.x = -1.0f;
                                        NewController->IsAnalog = false;
                                    }

                                    if(Pad->wButtons & XINPUT_GAMEPAD_DPAD_RIGHT)
                                    {
                                        NewController->LStickAverage.x = 1.0f;
                                        NewController->IsAnalog = false;
                                    }

                                    f32 Threshold = 0.5f;
                                    Win32ProcessXInputDigitalButton(
                                        (NewController->LStickAverage.x < -Threshold) ? 1 : 0,
                                        &OldController->MoveLeft, 1,
                                        &NewController->MoveLeft);
                                    Win32ProcessXInputDigitalButton(
                                        (NewController->LStickAverage.x > Threshold) ? 1 : 0,
                                        &OldController->MoveRight, 1,
                                        &NewController->MoveRight);
                                    Win32ProcessXInputDigitalButton(
                                        (NewController->LStickAverage.y < -Threshold) ? 1 : 0,
                                        &OldController->MoveDown, 1,
                                        &NewController->MoveDown);
                                    Win32ProcessXInputDigitalButton(
                                        (NewController->LStickAverage.y > Threshold) ? 1 : 0,
                                        &OldController->MoveUp, 1,
                                        &NewController->MoveUp);

                                    Win32ProcessXInputDigitalButton(
                                        (NewController->RStickAverage.x < -Threshold) ? 1 : 0,
                                        &OldController->LookLeft, 1,
                                        &NewController->LookLeft);
                                    Win32ProcessXInputDigitalButton(
                                        (NewController->RStickAverage.x > Threshold) ? 1 : 0,
                                        &OldController->LookRight, 1,
                                        &NewController->LookRight);
                                    Win32ProcessXInputDigitalButton(
                                        (NewController->RStickAverage.y < -Threshold) ? 1 : 0,
                                        &OldController->LookDown, 1,
                                        &NewController->LookDown);
                                    Win32ProcessXInputDigitalButton(
                                        (NewController->RStickAverage.y > Threshold) ? 1 : 0,
                                        &OldController->LookUp, 1,
                                        &NewController->LookUp);

                                    Win32ProcessXInputDigitalButton(
                                        (NewController->LTriggerAverage < -Threshold) ? 1 : 0,
                                        &OldController->LeftTrigger, 1,
                                        &NewController->LeftTrigger);
                                    Win32ProcessXInputDigitalButton(
                                        (NewController->RTriggerAverage > Threshold) ? 1 : 0,
                                        &OldController->RightTrigger, 1,
                                        &NewController->RightTrigger);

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

                    FILETIME NewDLLWriteTime = Win32GetLastWriteTime(SourceGameCodeDLLPath);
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
                            Game = Win32LoadGameCode(WrapZ(SourceGameCodeDLLPath),
                                                     WrapZ(TempGameCodeDLLPath),
                                                     WrapZ(GameCodeLockDLLPath));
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

                    //
                    // Timestep fix (TODO: Not Quite!)
                    //

                    LARGE_INTEGER EndCounter = Win32GetWallClock();

                    f32 MeasuredSecondsPerFrame = Win32GetSecondsElapsed(LastCounter, EndCounter);
                    f32 ExactTargetFramesPerUpdate = MeasuredSecondsPerFrame*(f32)MonitorRefreshHz;
                    u32 NewExpectedFramesPerUpdate = RoundF32ToU32(ExactTargetFramesPerUpdate); // NOTE(chowie): Rounding trick to make f64 timestep work.
                    ExpectedFramesPerUpdate = NewExpectedFramesPerUpdate;

                    TargetSecondsPerFrame = MeasuredSecondsPerFrame;

                    //
                    //
                    //

                    // NOTE: Frame marker happens after debug is drawn, the mostrecentframe is not done yet.
                    FRAME_MARKER(MeasuredSecondsPerFrame);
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

