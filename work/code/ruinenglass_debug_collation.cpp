/* ========================================================================
   $File: $
   $Date: $
   $Revision: $
   $Creator: Michael Chow $
   $Notice: $
   ======================================================================== */

#include "ruinenglass_debug_collation.h"
#include "ruinenglass_ui.cpp"

struct debug_parsed_name
{
    u32 HashValue;
    u32 FileNameCount;
    u32 LineNumber;

    umm NameLength;
    char *Name;
};
internal debug_parsed_name
DebugParseName(char *GUID, char *ProperName)
{
    debug_parsed_name Result = {};

    u32 PipeCount = 0;
    u32 NameStartsAt = 0;
    for(char *Scan = GUID;
        *Scan;
        ++Scan)
    {
        if(*Scan == '|') // STUDY: Optimising the UniqueFileCounter to be easier with 3 bars, rather than '(', ')', ':'
        {
            if(PipeCount == 0)
            {
                Result.FileNameCount = (u32)(Scan - GUID); // STUDY: This is really "foundpos - beginning"
                Result.LineNumber = S32FromZ(Scan + 1);
            }
            else if(PipeCount == 1)
            {
                // TODO: Why was this left blank?
            }
            else
            {
                NameStartsAt = (u32)(Scan - GUID + 1);
            }

            ++PipeCount;
        }

        Result.HashValue = DJB2Hash(*Scan);
    }

    Result.NameLength = LenZ(ProperName);
    Result.Name = ProperName;

    return(Result);
}

internal debug_element *
GetElementFromGUID(debug_state *DebugState, u32 Index, char *GUID)
{
    debug_element *Result = 0;
    for(debug_element *Chain = DebugState->ElementHash[Index];
        Chain;
        Chain = Chain->NextInHashInternal)
    {
        // NOTE: Don't need to check for unique strings since pointers
        // are unique.
        if(StringsAreEqual(Chain->GUID, GUID))
        {
            Result = Chain;
            break;
        }
    }

    return(Result);
}

internal debug_element *
GetElementFromGUID(debug_state *DebugState, char *GUID)
{
    debug_element *Result = 0;

    if(GUID)
    {
        debug_parsed_name ParsedName = DebugParseName(GUID, 0);
        u32 HashIndex = (ParsedName.HashValue % Len(DebugState->ElementHash));

        Result = GetElementFromGUID(DebugState, HashIndex, GUID);
    }

    return(Result);
}

internal debug_id
DebugIDFromLink(debug_tree *Tree, debug_variable_link *Link)
{
    debug_id Result = {};

    Result.Value[0] = Link;
    Result.Value[1] = Tree;

    return(Result);
}

internal debug_id
DebugIDFromGUID(debug_tree *Tree, char *GUID)
{
    debug_id Result = {};

    Result.Value[0] = Tree;
    Result.Value[1] = GUID;

    return(Result);
}

// NOTE: One global memory on platform-entry to access debug_state
internal debug_state *
DEBUGGetState(game_memory *Memory)
{
    debug_state *DebugState = 0;
    if(Memory)
    {
        DebugState = Memory->DebugState;
    }

    return(DebugState);
}

// NOTE: Alternative path to 
internal debug_state *
DEBUGGetState(void)
{
    debug_state *Result = DEBUGGetState(DebugGlobalMemory);

    return(Result);
}

internal debug_tree *
AddTree(debug_state *DebugState, debug_variable_link *Group, v2 AtP)
{
    debug_tree *Tree = PushStruct(&DebugState->DebugArena, debug_tree);

    Tree->UIP = AtP;
    Tree->Group = Group;

    DLIST_INSERT(&DebugState->TreeSentinel, Tree);

    return(Tree);
}

internal void
BeginDebugStat(debug_stat *Stat)
{
    Stat->Min = F32Max;
    Stat->Max = -F32Max;
    Stat->Sum = 0.0f;
    Stat->Count = 0;
}

internal void
AccDebugStat(debug_stat *Stat, f64 Value)
{
    ++Stat->Count;

    if(Stat->Min > Value)
    {
        Stat->Min = Value;
    }

    if(Stat->Max < Value)
    {
        Stat->Max = Value;
    }

    Stat->Sum += Value;
}

internal void
EndDebugStat(debug_stat *Stat)
{
    if(Stat->Count)
    {
        Stat->Avg = Stat->Sum / (f64)Stat->Count;
    }
    else
    {
        Stat->Min = 0.0f;
        Stat->Max = 0.0f;
        Stat->Avg = 0.0f;
    }
}

internal memory_index
DEBUGEventToText(char *Buffer, char *End, debug_element *Element,
                 debug_event *Event, enum32(debug_variable_to_text_flag) Flags)
{
    char *At = Buffer;

    if(Flags & DEBUGVarToText_AddDebugUI)
    {
        At += FormatString(End - At, At, "#define DEBUGUI_");
    }

    if(Flags & DEBUGVarToText_AddName)
    {
        char *UseName = (Flags & DEBUGVarToText_ShowEntireGUID) ? Event->GUID : Event->Name;
        At += FormatString(End - At, At, "%s%s ", UseName, (Flags & DEBUGVarToText_Colon) ? ":" : "");
    }

    if(Flags & DEBUGVarToText_AddValue)
    {
        switch(Event->Type)
        {
            case DebugType_f32:
            {
                At += FormatString(End - At, At, "%f", Event->Value_f32);
                if(Flags & DEBUGVarToText_FloatSuffix)
                {
                    *At++ = 'f';
                }
            } break;

            case DebugType_b32:
            {
                if(Flags & DEBUGVarToText_PrettyBools)
                {
                    At += FormatString(End - At, At, "%s",
                                       Event->Value_b32 ? "true" : "false");
                }
                else
                {
                    At += FormatString(End - At, At, "%d", Event->Value_b32);
                }
            } break;

            case DebugType_s32:
            {
                At += FormatString(End - At, At, "%d", Event->Value_s32);
            } break;

            case DebugType_u32:
            {
                At += FormatString(End - At, At, "%u", Event->Value_u32);
            } break;

            case DebugType_v2:
            {
                At += FormatString(End - At, At, "V2(%f, %f)",
                                   Event->Value_v2.x, Event->Value_v2.y);
            } break;

            case DebugType_v3:
            {
                At += FormatString(End - At, At, "V3(%f, %f, %f)",
                                   Event->Value_v3.x, Event->Value_v3.y, Event->Value_v3.z);
            } break;

            case DebugType_v4:
            {
                At += FormatString(End - At, At, "V4(%f, %f, %f, %f)",
                                  Event->Value_v4.x, Event->Value_v4.y,
                                  Event->Value_v4.z, Event->Value_v4.w);
            } break;

            case DebugType_rect2:
            {
                At += FormatString(End - At, At, "Rect2(%f, %f -> %f, %f)",
                                  Event->Value_rect2.Min.x,
                                  Event->Value_rect2.Min.y,
                                  Event->Value_rect2.Max.x,
                                  Event->Value_rect2.Max.y);
            } break;

            case DebugType_rect3:
            {
                At += FormatString(End - At, At, "Rect3(%f, %f, %f -> %f, %f, %f)",
                                  Event->Value_rect3.Min.x,
                                  Event->Value_rect3.Min.y,
                                  Event->Value_rect3.Min.z,
                                  Event->Value_rect3.Max.x,
                                  Event->Value_rect3.Max.y,
                                  Event->Value_rect3.Max.z);
            } break;

            case DebugType_bitmap_id:
            {
            } break;

            default:
            {
                At += FormatString(End - At, At, "UNHANDLED: %s", Event->GUID);
            } break;
        }
    }

    if(Flags & DEBUGVarToText_LineFeedEnd)
    {
        *At++ = '\n';
    }

    if(Flags & DEBUGVarToText_NullTerminator)
    {
        *At++ = 0;
    }

    return(At - Buffer);
}

internal debug_view *
GetOrCreateDebugViewFor(debug_state *DebugState, debug_id ID)
{
    u32 HashValue = PCGHash2(V2U(U32FromPointer(ID.Value[0]), U32FromPointer(ID.Value[1])));
    u32 HashIndex = HashValue % Len(DebugState->ViewHash);
    debug_view **HashSlot = DebugState->ViewHash + HashIndex;

    debug_view *Result = 0;
    for(debug_view *Search = *HashSlot;
        Search;
        Search = Search->NextInHashInternal)
    {
        if(DebugIDsAreEqual(Search->ID, ID))
        {
            Result = Search;
            break;
        }
    }

    if(!Result)
    {
        Result = PushStruct(&DebugState->DebugArena, debug_view);
        Result->ID = ID;
        Result->Type = DebugViewType_Unknown;
        Result->NextInHashInternal = *HashSlot;
        *HashSlot = Result;
    }

    return(Result);
}

internal debug_interaction
ElementInteraction(debug_state *DebugState, debug_id DebugID, debug_interaction_type Type, debug_element *Element)
{
    debug_interaction ItemInteraction = {};
    ItemInteraction.ID = DebugID;
    ItemInteraction.Type = Type;
    ItemInteraction.Element = Element;

    return(ItemInteraction);
}

internal debug_interaction
DebugIDInteraction(debug_interaction_type Type, debug_id ID)
{
    debug_interaction ItemInteraction = {};
    ItemInteraction.ID = ID;
    ItemInteraction.Type = Type;

    return(ItemInteraction);
}

internal debug_interaction
DebugLinkInteraction(debug_interaction_type Type, debug_variable_link *Link)
{
    debug_interaction ItemInteraction = {};
    ItemInteraction.Link = Link;
    ItemInteraction.Type = Type;

    return(ItemInteraction);
}

internal b32
IsSelected(debug_state *DebugState, debug_id ID)
{
    b32 Result = false;

    forN(u32, Index, DebugState->SelectedIDCount)
    {
        if(DebugIDsAreEqual(ID, DebugState->SelectedID[Index]))
        {
            Result = true;
            break;
        }
    }

    return(Result);
}

internal void
ClearSelection(debug_state *DebugState)
{
    DebugState->SelectedIDCount = 0;
}

internal void
AddToSelection(debug_state *DebugState, debug_id ID)
{
    if((DebugState->SelectedIDCount < Len(DebugState->SelectedID)) &&
       !IsSelected(DebugState, ID))
    {
        DebugState->SelectedID[DebugState->SelectedIDCount++] = ID;
    }
}

internal void
DEBUG_HIT(debug_id ID, f32 ZValue)
{
    debug_state *DebugState = DEBUGGetState();
    if(DebugState)
    {
        DebugState->NextHotInteraction = DebugIDInteraction(DebugInteraction_Select, ID);
    }
}

internal b32
DEBUG_HIGHLIGHTED(debug_id ID, v4 *Colour)
{
    b32 Result = false;

    debug_state *DebugState = DEBUGGetState();
    if(DebugState)
    {
        if(IsSelected(DebugState, ID))
        {
            *Colour = V4(0, 1, 1, 1);
            Result = true;
        }

        if(DebugIDsAreEqual(DebugState->HotInteraction.ID, ID))
        {
            *Colour = V4(1, 1, 0, 1);
            Result = true;
        }
    }

    return(Result);
}

internal b32
DEBUG_REQUESTED(debug_id ID)
{
    b32 Result = false;

    debug_state *DebugState = DEBUGGetState();
    if(DebugState)
    {
        Result = IsSelected(DebugState, ID)
            || DebugIDsAreEqual(DebugState->HotInteraction.ID, ID);
    }

    return(Result);
}

internal u64
GetTotalClocks(debug_element_frame *Frame)
{
    u64 Result = 0;
    for(debug_stored_event *Event = Frame->OldestEvent;
        Event;
        Event = Event->Next)
    {
        Result += Event->ProfileNode.Duration;
    }

    return(Result);
}

internal void
DrawProfileBars(debug_state *DebugState, debug_id GraphID, rect2 ProfileRect, v2 MouseP,
                debug_profile_node *RootNode, f32 LaneStride, f32 LaneHeight, u32 DepthRemaining)
{
    f32 FrameSpan = (f32)(RootNode->Duration);
    f32 PixelSpan = GetDim(ProfileRect).x;

    f32 BaseZ = 100.0f - 10.0f*(f32)DepthRemaining;

    f32 Scale = 0.0f;
    if(FrameSpan > 0)
    {
        // NOTE: PixelSpan is how big things are if they take the entire time.
        Scale = PixelSpan / FrameSpan;
    }

    for(debug_stored_event *StoredEvent = RootNode->FirstChild;
        StoredEvent;
        StoredEvent = StoredEvent->ProfileNode.NextSameParent)
    {
        debug_profile_node *Node = &StoredEvent->ProfileNode;
        debug_element *Element = Node->Element;
        Assert(Element);

        f32 ThisMinX = ProfileRect.Min.x + Scale*(f32)(Node->ParentRelativeClock);
        f32 ThisMaxX = ThisMinX + Scale*(f32)(Node->Duration);

        u32 LaneIndex = Node->ThreadOrdinal;
        f32 LaneY = ProfileRect.Max.y - LaneStride*LaneIndex;
        rect2 RegionRect = RectMinMax(V2(ThisMinX, LaneY - LaneHeight),
                                           V2(ThisMaxX, LaneY));

        PushRect(&DebugState->RenderGroup, &DebugState->UIXform, RegionRect,
                 BaseZ, V4(RandomPaletteFromID(DatavizPaletteTable, Element->GUID), 1));
        PushRectOutline(&DebugState->RenderGroup, &DebugState->UIXform, RegionRect,
                        BaseZ + 1.0f, V4(0, 0, 0, 1), 2.0f);

        // TODO: Pull this out so that all profilers shares this!
        if(IsInRectangle(RegionRect, MouseP))
        {
            string TextBuffer = AddTooltip(DebugState);
            FormatString(TextBuffer.Size, (char *)TextBuffer.Data, "%s|%s: %10ucy",
                         Element->GUID, Element->Name, Node->Duration);

            // TODO: Better to Graph + Element debugID here!
            debug_view *View = GetOrCreateDebugViewFor(DebugState, GraphID);
            DebugState->NextHotInteraction =
                SetPointerInteraction(GraphID, (void **)&View->ProfileGraph.GUID, Element->GUID);
        }

        if(DepthRemaining > 0)
        {
            DrawProfileBars(DebugState, GraphID, RegionRect, MouseP, Node, 0, LaneHeight/2,
                            DepthRemaining - 1);
        }
    }
}

internal void
DrawArenaOccupancy(debug_state *DebugState, debug_id GraphID, rect2 FrameRect, v2 MouseP,
                   debug_element *RootElement)
{
#if 0
    debug_element_frame *RootFrame = RootElement->Frames + DebugState->ViewingFrameOrdinal;
    debug_stored_event *Event = RootFrame->OldestEvent;
    if(Event)
    {
        memory_arena *Arena = Event->Event.Value_memory_arena_p;

        f32 t = (f32)(((f64)Arena->Used) / ((f64)Arena->Size));
        f32 SplitPoint = Lerp(FrameRect.Min.x, t, FrameRect.Max.x);
        rect2 UsedRect = RectMinMax(V2(FrameRect.Min.x, FrameRect.Min.y),
                                         V2(SplitPoint, FrameRect.Max.y));
        rect2 UnusedRect = RectMinMax(V2(SplitPoint, FrameRect.Min.y),
                                           V2(FrameRect.Max.x, FrameRect.Max.y));

        PushRect(&DebugState->RenderGroup, &DebugState->UIXform, UsedRect,
                 0.0f, V4(1.0f, 0.5f, 0, 1));
        PushRectOutline(&DebugState->RenderGroup, &DebugState->UIXform, UsedRect,
                        1.0f, V4(0, 0, 0, 1), 2.0f);

        PushRect(&DebugState->RenderGroup, &DebugState->UIXform, UnusedRect,
                 0.0f, V4(0, 1, 0, 1));
        PushRectOutline(&DebugState->RenderGroup, &DebugState->UIXform, UnusedRect,
                        1.0f, V4(0, 0, 0, 1), 2.0f);
    }
#endif
}

internal void
DrawProfileIn(debug_state *DebugState, debug_id GraphID, rect2 ProfileRect, v2 MouseP,
              debug_element *RootElement)
{
    u32 LaneCount = DebugState->FrameBarLaneCount;
    f32 LaneHeight = 0.0f;
    if(LaneCount > 0)
    {
        LaneHeight = GetDim(ProfileRect).y / (f32)LaneCount;
    }

    debug_element_frame *RootFrame = RootElement->Frames + DebugState->ViewingFrameOrdinal;
    f32 NextX = ProfileRect.Min.x;
    u64 TotalClock = GetTotalClocks(RootFrame);
    u64 RelativeClock = 0;
    for(debug_stored_event *Event = RootFrame->OldestEvent;
        Event;
        Event = Event->Next)
    {
        debug_profile_node *Node = &Event->ProfileNode;
        rect2 EventRect = ProfileRect;

        // STUDY: Compute every single time, else you run the risk of accumulation rounding.
        RelativeClock += Node->Duration;
        f32 t = (f32)((f64)RelativeClock / (f64)TotalClock); // NOTE: Cannot use parent-relative clock, it tells us the full spaced out version
        EventRect.Min.x = NextX;
        EventRect.Max.x = (1.0f - t)*ProfileRect.Min.x + t*ProfileRect.Max.x;
        NextX = EventRect.Max.x;

        DrawProfileBars(DebugState, GraphID, EventRect, MouseP, Node, LaneHeight, LaneHeight, 1);
    }
}

internal void
DrawFrameBars(debug_state *DebugState, debug_id GraphID, rect2 ProfileRect, v2 MouseP,
              debug_element *RootElement)
{
    u32 FrameCount = Len(RootElement->Frames);
    if(FrameCount > 0)
    {
        f32 BarWidth = (GetDim(ProfileRect).x / (f32)FrameCount);
        f32 AtX = ProfileRect.Min.x;
        forN(u32, FrameIndex, FrameCount)
        {
            debug_stored_event *RootEvent = RootElement->Frames[FrameIndex].MostRecentEvent;
            if(RootEvent)
            {
                debug_profile_node *RootNode = &RootEvent->ProfileNode;
                f32 FrameSpan = (f32)(RootNode->Duration);
                f32 PixelSpan = GetDim(ProfileRect).y;
                f32 Scale = 0.0f;
                if(FrameSpan > 0)
                {
                    // NOTE: PixelSpan is how big things are if they take the entire time.
                    Scale = PixelSpan / FrameSpan;
                }

                b32 Highlight = (FrameIndex == DebugState->ViewingFrameOrdinal);
                f32 HighDim = Highlight ? 1.0f : 0.5f;
                for(debug_stored_event *StoredEvent = RootNode->FirstChild;
                    StoredEvent;
                    StoredEvent = StoredEvent->ProfileNode.NextSameParent)
                {
                    debug_profile_node *Node = &StoredEvent->ProfileNode;
                    debug_element *Element = Node->Element;
                    Assert(Element);

                    f32 ThisMinY = ProfileRect.Min.y + Scale*(f32)(Node->ParentRelativeClock);
                    f32 ThisMaxY = ThisMinY + Scale*(f32)(Node->Duration);

                    rect2 RegionRect = RectMinMax(V2(AtX, ThisMinY), V2(AtX + BarWidth, ThisMaxY));

                    PushRect(&DebugState->RenderGroup, &DebugState->UIXform, RegionRect,
                             0.0f, V4(HighDim*RandomPaletteFromID(DatavizPaletteTable, Element->GUID), 1));
                    PushRectOutline(&DebugState->RenderGroup, &DebugState->UIXform, RegionRect,
                                    1.0f, V4(0, 0, 0, 1), 2.0f);

                    if(IsInRectangle(RegionRect, MouseP))
                    {
                        string TextBuffer = AddTooltip(DebugState);
                        FormatString(TextBuffer.Size, (char *)TextBuffer.Data, "%s|%s: %10ucy",
                                     Element->GUID, Element->Name, Node->Duration);

                        debug_view *View = GetOrCreateDebugViewFor(DebugState, GraphID);
                        DebugState->NextHotInteraction =
                            SetPointerInteraction(GraphID, (void **)&View->ProfileGraph.GUID, Element->GUID);
                    }
                }

                AtX += BarWidth;
            }
        }
    }
}

internal void
DrawFrameSlider(debug_state *DebugState, debug_id SliderID, rect2 TotalRect, v2 MouseP,
                debug_element *RootElement)
{
    u32 FrameCount = Len(RootElement->Frames);
    if(FrameCount > 0)
    {
        PushRect(&DebugState->RenderGroup, &DebugState->BackingXform, TotalRect, 0.0f, V4(0, 0, 0, 0.25f));

        f32 BarWidth = (GetDim(TotalRect).x / (f32)FrameCount);
        f32 AtX = TotalRect.Min.x;
        f32 ThisMinY = TotalRect.Min.y;
        f32 ThisMaxY = TotalRect.Max.y;
        forN(u32, FrameIndex, FrameCount)
        {
            rect2 RegionRect = RectMinMax(V2(AtX, ThisMinY), V2(AtX + BarWidth, ThisMaxY));

            v4 HiColour = ReadingTextPalette(White);
            b32 Highlight = false;
            if(FrameIndex == DebugState->ViewingFrameOrdinal)
            {
                HiColour = DatavizPalette(Yellow);
                Highlight = true;
            }

            if(FrameIndex == DebugState->MostRecentFrameOrdinal)
            {
                HiColour = DatavizPalette(SkyBlue);
                Highlight = true;
            }

            if(FrameIndex == DebugState->CollationFrameOrdinal)
            {
                HiColour = DatavizPalette(Orange);
                Highlight = true;
            }

            if(FrameIndex == DebugState->OldestFrameOrdinal)
            {
                HiColour = DatavizPalette(Blue);
                Highlight = true;
            }

            if(Highlight)
            {
                PushRect(&DebugState->RenderGroup, &DebugState->UIXform, RegionRect,
                         0.0f, HiColour);
            }

            PushRectOutline(&DebugState->RenderGroup, &DebugState->UIXform, RegionRect,
                            1.0f, ReadingTextPalette(Grey), 2.0f);

            if(IsInRectangle(RegionRect, MouseP))
            {
                string TextBuffer = AddTooltip(DebugState);
                FormatString(TextBuffer.Size, (char *)TextBuffer.Data, "%u", FrameIndex);

                DebugState->NextHotInteraction =
                    SetU32Interaction(SliderID, &DebugState->ViewingFrameOrdinal, FrameIndex);
            }

            AtX += BarWidth;
        }
    }
}

struct debug_clock_entry
{
    debug_element *Element;
    debug_stat Stats;
};
internal void
DrawTopClocksList(debug_state *DebugState, debug_id GraphID, rect2 ProfileRect, v2 MouseP,
                  debug_element *RootElement)
{
    temporary_memory Temp = BeginTemporaryMemory(&DebugState->DebugArena);

    // STUDY: Small list just loop over them rather than keeping in variable!
    u32 LinkCount = 0;
    for(debug_variable_link *Link = GetSentinel(DebugState->ProfileGroup)->Next;
        Link != GetSentinel(DebugState->ProfileGroup);
        Link = Link->Next)
    {
        ++LinkCount;
    }

    debug_clock_entry *Entries = PushArray(Temp.Arena, debug_clock_entry, LinkCount, NoClear());
    sort_entry *SortA = PushArray(Temp.Arena, sort_entry, LinkCount, NoClear());
    sort_entry *SortB = PushArray(Temp.Arena, sort_entry, LinkCount, NoClear());

    f64 TotalTime = 0.0f;
    {
        u32 Index = 0;
        for(debug_variable_link *Link = GetSentinel(DebugState->ProfileGroup)->Next;
            Link != GetSentinel(DebugState->ProfileGroup);
            Link = Link->Next, ++Index)
        {
            Assert(Link->FirstChild == GetSentinel(Link));

            debug_clock_entry *Entry = Entries + Index;
            sort_entry *Sort = SortA + Index;

            Entry->Element = Link->Element;
            debug_element *Element = Entry->Element;

            BeginDebugStat(&Entry->Stats);
            for(debug_stored_event *Event = Element->Frames[DebugState->ViewingFrameOrdinal].OldestEvent;
                Event;
                Event = Event->Next)
            {
                // NOTE: Include events that starts on this frame, and concluded after the frame was over
                u64 ClocksWithChildren = Event->ProfileNode.Duration;
                u64 ClocksWithoutChildren = ClocksWithChildren - Event->ProfileNode.DurationOfChildren;
                AccDebugStat(&Entry->Stats, (f64)ClocksWithoutChildren);
            }
            EndDebugStat(&Entry->Stats);
            TotalTime += Entry->Stats.Sum;

            Sort->SortKey = -(f32)Entry->Stats.Sum; // STUDY: Negative sort key to prioritise high values first than low
            Sort->Index = Index;
        }
    }

    RadixSort5n(LinkCount, SortA, SortB);

    f64 PC = 0.0f; // NOTE: Percent Coeff
    if(TotalTime > 0)
    {
        PC = 100.0f / TotalTime; // NOTE: Premultiply by 100% instead of 1 /
    }

    f64 RunningSum = 0.0f;

    v2 At = V2(ProfileRect.Min.x, ProfileRect.Max.y - GetBaseline(DebugState));
    forN(u32, LinkIndex, LinkCount)
    {
        debug_clock_entry *Entry = Entries + SortA[LinkIndex].Index; // STUDY: Indirectly jump, sort array has been sorted.
        debug_stat *Stats = &Entry->Stats;
        debug_element *Element = Entry->Element;

        RunningSum += Stats->Sum;

        char TextBuffer[256];
        FormatString(sizeof(TextBuffer), TextBuffer,
                     "%10ucy %5.2f%% %4d %s", // STUDY: To include a percent sign, use double %%
                     (u32)Stats->Sum, // NOTE: Cycles
                     (PC*Stats->Sum),
                     Stats->Count,
                     GetName(Element));

        TextOutAt(DebugState, At, WrapZ(TextBuffer));
        rect2 TextRect = GetTextSize(DebugState, At, WrapZ(TextBuffer));
        if(IsInRectangle(TextRect, MouseP))
        {
            string CumulativeBuffer = AddTooltip(DebugState);
            FormatString(CumulativeBuffer.Size, (char *)CumulativeBuffer.Data, "  %5.2f%%cy each; cumulative to this point: %5.2f%%",
                         SafeRatio0((f64)Stats->Sum, (f64)Stats->Count),
                         (PC*RunningSum)); // NOTE: Running total as a cumulative percentage
        }

        // STUDY: Clips a line past on the outside, so that resizing
        // shows the text with the clipping rect.
        if(At.y < ProfileRect.Min.y)
        {
            break;
        }
        else
        {
            At.y -= GetLineAdvance(DebugState);
        }
    }

    EndTemporaryMemory(Temp);
}

internal void
DEBUGDrawElement(layout *Layout, debug_tree *Tree, debug_element *Element, debug_id DebugID,
                 u32 FrameOrdinal)
{
    object_xform NoXform = DefaultFlatXform();

    debug_state *DebugState = Layout->DebugState;
    render_group *RenderGroup = &DebugState->RenderGroup;
    debug_stored_event *StoredEvent = Element->Frames[FrameOrdinal].MostRecentEvent;

    debug_interaction ItemInteraction =
        ElementInteraction(DebugState, DebugID, DebugInteraction_AutoModifyVariable, Element);

    debug_stored_event *OldestStoredEvent =
        Element->Frames[DebugState->ViewingFrameOrdinal].OldestEvent;

    debug_view *View = GetOrCreateDebugViewFor(DebugState, DebugID);
    switch(Element->Type)
    {
        case DebugType_bitmap_id:
        {
            debug_event *Event = OldestStoredEvent ? &OldestStoredEvent->Event : 0;
            loaded_bitmap *Bitmap = 0;
            f32 BitmapScale = View->InlineBlock.Dim.y;
            if(Event)
            {
                Bitmap = GetBitmap(RenderGroup->Assets, Event->Value_bitmap_id);
                if(Bitmap)
                {
                    used_bitmap_dim Dim = GetBitmapDim(RenderGroup, &NoXform, Bitmap, BitmapScale, V3(0.0f, 0.0f, 0.0f), 1.0f);
                    View->InlineBlock.Dim.x = Dim.Size.x;
                }
            }

            layout_element LayoutElement = BeginElementRect(Layout, &View->InlineBlock.Dim);
            MakeElementSizable(&LayoutElement);
            DefaultInteraction(&LayoutElement, ItemInteraction);
            EndElement(&LayoutElement);

            PushRect(&DebugState->RenderGroup, &DebugState->BackingXform, LayoutElement.Bounds, 0.0f, V4(0, 0, 0, 1.0f));

            if(Bitmap)
            {
                PushBitmap(&DebugState->RenderGroup, &DebugState->BackingXform, Event->Value_bitmap_id, BitmapScale,
                           V3(GetMinCorner(LayoutElement.Bounds), 1.0f), ReadingTextPalette(Grey), 0.0f);
            }
        } break;

        // IMPORTANT: TODO: This is totally useless, REMOVE!
        case DebugType_memory_arena_p:
        case DebugType_ArenaOccupancy:
        {
            debug_view_arena_graph *Graph = &View->ArenaGraph;

            // NOTE: Debug control
            BeginRow(Layout);
            Label(Layout, WrapZ(GetName(Element)));
            BooleanButton(Layout, WrapZ("Occupancy"), (Element->Type == DebugType_ArenaOccupancy),
                          SetU32Interaction(DebugID, (u32 *)&Element->Type, DebugType_ArenaOccupancy));
            EndRow(Layout);

            // COULDDO: Probably the size should depend on the width of the window, but don't care atm
            layout_element LayoutElement = BeginElementRect(Layout, &Graph->Block.Dim);
            if(HasArea(Graph->Block.Dim))
            {
                Graph->Block.Dim = V2(1400, 280);
            }

            MakeElementSizable(&LayoutElement);
            //DefaultInteraction(&LayoutElement, ItemInteraction);
            EndElement(&LayoutElement);

            PushRect(&DebugState->RenderGroup, &DebugState->BackingXform,
                     LayoutElement.Bounds, 0.0f, V4(0, 0, 0, 0.75f));

            transient_clip_rect TransientClipRect(RenderGroup,
                                                  GetClipRect(&DebugState->RenderGroup, &DebugState->BackingXform, LayoutElement.Bounds, 0.0f));

            switch(Element->Type)
            {
                case DebugType_ArenaOccupancy:
                {
                    DrawArenaOccupancy(DebugState, DebugID, LayoutElement.Bounds, Layout->MouseP, Element);
                } break;
            }
        } break;

        case DebugType_ThreadIntervalGraph:
        case DebugType_FrameBarGraph:
        case DebugType_TopClocksList:
        {
            debug_view_profile_graph *Graph = &View->ProfileGraph;

            // NOTE: Debug control
            BeginRow(Layout);
            ActionButton(Layout, WrapZ("Root"), SetPointerInteraction(DebugID, (void **)&Graph->GUID, 0));
            BooleanButton(Layout, WrapZ("Threads"), (Element->Type == DebugType_ThreadIntervalGraph),
                          SetU32Interaction(DebugID, (u32 *)&Element->Type, DebugType_ThreadIntervalGraph));
            BooleanButton(Layout, WrapZ("Frames"), (Element->Type == DebugType_FrameBarGraph),
                          SetU32Interaction(DebugID, (u32 *)&Element->Type, DebugType_FrameBarGraph));
            BooleanButton(Layout, WrapZ("Clocks"), (Element->Type == DebugType_TopClocksList),
                          SetU32Interaction(DebugID, (u32 *)&Element->Type, DebugType_TopClocksList));
            EndRow(Layout);

            // COULDDO: Probably the size should depend on the width of the window, but don't care atm
            layout_element LayoutElement = BeginElementRect(Layout, &Graph->Block.Dim);
            if(HasArea(Graph->Block.Dim))
            {
                Graph->Block.Dim = V2(1400, 280);
            }

            MakeElementSizable(&LayoutElement);
            //DefaultInteraction(&LayoutElement, ItemInteraction);
            EndElement(&LayoutElement);

            // NOTE: Boundaries are in world space, xy boundary
            PushRect(&DebugState->RenderGroup, &DebugState->BackingXform,
                     LayoutElement.Bounds, 0.0f, V4(0, 0, 0, 0.75f));

            transient_clip_rect ClipRect(RenderGroup,
                                         GetClipRect(&DebugState->RenderGroup, &DebugState->BackingXform, LayoutElement.Bounds, 0.0f));

            debug_stored_event *RootNode = 0;

            u32 ViewingFrameOrdinal = DebugState->ViewingFrameOrdinal;
            debug_element *ViewingElement = GetElementFromGUID(DebugState, View->ProfileGraph.GUID);
            if(!ViewingElement)
            {
                ViewingElement = DebugState->RootProfileElement;
            }

            switch(Element->Type)
            {
                case DebugType_ThreadIntervalGraph:
                {
                    DrawProfileIn(DebugState, DebugID, LayoutElement.Bounds, Layout->MouseP, ViewingElement);
                } break;

                case DebugType_FrameBarGraph:
                {
                    // TODO: Frames themselves should have been events, you could use them directly, these nodes are synthetic and not chained together
                    // debug_frame *Frame = DebugState->OldestFrame->RootProfileNode;
                    DrawFrameBars(DebugState, DebugID, LayoutElement.Bounds, Layout->MouseP, ViewingElement);
                } break;

                case DebugType_TopClocksList:
                {
                    DrawTopClocksList(DebugState, DebugID, LayoutElement.Bounds, Layout->MouseP, ViewingElement);
                } break;
            }
        } break;

        case DebugType_FrameSlider:
        {
            v2 Dim = View->InlineBlock.Dim;
            if(HasArea(Dim))
            {
                Dim = V2(1400, 32);
            }

            layout_element LayoutElement = BeginElementRect(Layout, &Dim);
            MakeElementSizable(&LayoutElement);
            EndElement(&LayoutElement);

            // NOTE: Debug control
            BeginRow(Layout);
            BooleanButton(Layout, WrapZ("Pause"), DebugState->Paused,
                          SetU32Interaction(DebugID, (u32 *)&DebugState->Paused, !DebugState->Paused));
            ActionButton(Layout, WrapZ("Oldest"),
                         SetU32Interaction(DebugID, &DebugState->ViewingFrameOrdinal,
                                           DebugState->OldestFrameOrdinal)); // STUDY: Poorman's lambda/closure
            ActionButton(Layout, WrapZ("Most Recent"),
                         SetU32Interaction(DebugID, &DebugState->ViewingFrameOrdinal,
                                           DebugState->MostRecentFrameOrdinal)); // STUDY: Poorman's lambda/closure
            EndRow(Layout);

            DrawFrameSlider(DebugState, DebugID, LayoutElement.Bounds, Layout->MouseP, Element);
        } break;

        case DebugType_LastFrameInfo:
        {
            char Text[256];

            debug_frame *MostRecentFrame = DebugState->Frames + DebugState->ViewingFrameOrdinal;
            FormatString(sizeof(Text), Text, "Viewing frame time: %.02fms %de %dp %dd",
                        MostRecentFrame->WallSecondsElapsed * 1000.0f,
                        MostRecentFrame->StoredEventCount,
                        MostRecentFrame->ProfileBlockCount,
                        MostRecentFrame->DataBlockCount);

            BasicTextElement(Layout, WrapZ(Text), ItemInteraction, ReadingTextPalette(White));
        } break;

        case DebugType_DebugMemoryInfo:
        {
#if 0
            char Text[256];
            FormatString(sizeof(Text), Text,
                        "Per-Frame arena space remaining: %ukb",
                        (u32)(GetArenaSizeRemaining(&DebugState->PerFrameArena, AlignNoClear(1)) / 1024));

            BasicTextElement(Layout, Text, ItemInteraction);
#endif
        } break;

        default:
        {
            debug_event NullEvent = {};
            NullEvent.GUID = Element->GUID;
            NullEvent.Type = (u8)Element->Type;

            debug_event *Event = OldestStoredEvent ? &OldestStoredEvent->Event : &NullEvent;
            char Text[256];
            DEBUGEventToText(Text, Text + sizeof(Text), Element, Event,
                             DEBUGVarToText_AddName|
                             DEBUGVarToText_AddValue |
                             DEBUGVarToText_NullTerminator|
                             DEBUGVarToText_Colon|
                             DEBUGVarToText_PrettyBools);

            BasicTextElement(Layout, WrapZ(Text), ItemInteraction, ReadingTextPalette(White));
        } break;
    }
}

// TODO: STUDY: Move tree into layout, no penalty to pass more params in the
// line. Sometimes it's annoying to call through for more than one
// recursive function. It's fine when it's one.
internal void
DrawTreeLink(debug_state *DebugState, layout *Layout, debug_tree *Tree, debug_variable_link *Link)
{
    u32 FrameOrdinal = DebugState->ViewingFrameOrdinal;
    if(HasChildren(Link))
    {
        debug_id ID = DebugIDFromLink(Tree, Link);
        debug_view *View = GetOrCreateDebugViewFor(DebugState, ID);
        debug_interaction ItemInteraction = DebugIDInteraction(DebugInteraction_ToggleExpansion, ID);
        if(DebugState->AltUI)
        {
            ItemInteraction = DebugLinkInteraction(DebugInteraction_TearValue, Link);
        }

        string Text = WrapZ(Link->Name);

        rect2 TextBounds = GetTextSize(DebugState, Text);
        v2 Dim = {GetDim(TextBounds).x, Layout->LineAdvance};

        layout_element Element = BeginElementRect(Layout, &Dim);
        DefaultInteraction(&Element, ItemInteraction);
        EndElement(&Element);

        b32 IsHot = InteractionIsHot(DebugState, ItemInteraction);
        TextOutAt(DebugState, V2(GetMinCorner(Element.Bounds).x,
                                 GetMaxCorner(Element.Bounds).y - DebugState->FontScale*GetStartingBaselineY(DebugState->DebugFontInfo)),
                  Text, HotPaletteOrNot(IsHot));

        if(View->Collapsible.ExpandedAlways)
        {
            ++Layout->Depth;

            for(debug_variable_link *SubLink = Link->FirstChild;
                SubLink != GetSentinel(Link);
                SubLink = SubLink->Next)
            {
                DrawTreeLink(DebugState, Layout, Tree, SubLink);
            }

            --Layout->Depth;
        }
    }
    else
    {
        debug_id DebugID = DebugIDFromLink(Tree, Link);
        DEBUGDrawElement(Layout, Tree, Link->Element, DebugID, FrameOrdinal);
    }
}

internal void
DrawTrees(debug_state *DebugState, v2 MouseP)
{
    object_xform NoXform = DefaultFlatXform();
    render_group *RenderGroup = &DebugState->RenderGroup;
    u32 FrameOrdinal = DebugState->ViewingFrameOrdinal;

    for(debug_tree *Tree = DebugState->TreeSentinel.Next;
        Tree != &DebugState->TreeSentinel;
        Tree = Tree->Next)
    {
        layout Layout = BeginLayout(DebugState, MouseP, Tree->UIP);
        debug_variable_link *Group = Tree->Group;
        if(Group)
        {
            DrawTreeLink(DebugState, &Layout, Tree, Group);
        }

        debug_interaction MoveInteraction = {};
        MoveInteraction.Type = DebugInteraction_Move;
        MoveInteraction.P = &Tree->UIP;

        rect2 MoveBox = AddDiameterTo(Tree->UIP - V2(4.0f, 4.0f), V2(4.0f, 4.0f));
        b32 IsHot = InteractionIsHot(DebugState, MoveInteraction);
        PushRect(RenderGroup, &NoXform, MoveBox, 0.0f,
                 HotPaletteOrNot(IsHot));

        if(IsInRectangle(MoveBox, MouseP))
        {
            DebugState->NextHotInteraction = MoveInteraction;
        }

        EndLayout(&Layout);
    }

// #if 0
//     u32 NewHotMenuIndex = Len(DebugVariableList);
//     f32 BestDistanceSq = R32Max;
// 
//     f32 MenuRadius = 400.0f;
//     f32 AngleStep = Tau32 / (f32)Len(DebugVariableList);
//     foreach(u32, MenuItemIndex, DebugVariableList)
//     {
//         debug_variable *Var = DebugVariableList + MenuItemIndex;
//         char *Text = Var->Name;
// 
//         v4 ItemColour = Var->Value ? V4(1, 1, 1, 1) : V4(0.5f, 0.5f, 0.5f, 1);
//         if(MenuItemIndex == DebugState->HotMenuIndex)
//         {
//             ItemColour = V4(1, 1, 0, 1);
//         }
// 
//         f32 Angle = (f32)MenuItemIndex*AngleStep;
//         // NOTE: Center point of text.
//         v2 TextP = DebugState->MenuP + MenuRadius*Arm2(Angle);
// 
//         f32 ThisDistanceSq = LengthSq(TextP - MouseP);
//         if(BestDistanceSq > ThisDistanceSq)
//         {
//             NewHotMenuIndex = MenuItemIndex;
//             BestDistanceSq = ThisDistanceSq;
//         }
// 
//         rect2 TextBounds = DEBUGGetTextSize(DebugState, Text);
//         // NOTE: Shows bounding box!
//         //   PushRect(RenderGroup, Offset(TextBounds, TextP), 0.0f, V4(0, 0, 0.5f, 1));
// 
//         DEBUGTextOutAt(TextP - 0.5f*GetDim(TextBounds), Text, ItemColour);
//     }
// 
//     // NOTE: If the menu has not moved outside the menu radius into zone; don't count it!
//     if(LengthSq(MouseP - DebugState->MenuP) > Square(MenuRadius))
//     {
//         DebugState->HotMenuIndex = NewHotMenuIndex;
//     }
//     else
//     {
//         DebugState->HotMenuIndex = Len(DebugVariableList);
//     }
// #endif
}

internal void
DEBUGBeginInteract(debug_state *DebugState, game_input *Input, v2 MouseP)
{
    u32 FrameOrdinal = DebugState->MostRecentFrameOrdinal;
    if(DebugState->HotInteraction.Type)
    {
        if(DebugState->HotInteraction.Type == DebugInteraction_AutoModifyVariable)
        {
            switch(DebugState->HotInteraction.Element->Frames[FrameOrdinal].MostRecentEvent->Event.Type)
            {
                case DebugType_b32:
                {
                    DebugState->HotInteraction.Type = DebugInteraction_ToggleValue;
                } break;

                case DebugType_f32:
                {
                    DebugState->HotInteraction.Type = DebugInteraction_DragValue;
                } break;

                case DebugType_OpenDataBlock:
                {
                    DebugState->HotInteraction.Type = DebugInteraction_ToggleValue;
                } break;
            }
        }

        switch(DebugState->HotInteraction.Type)
        {
            case DebugInteraction_TearValue:
            {
                debug_variable_link *RootGroup = CloneVariableLink(DebugState, DebugState->HotInteraction.Link);
                debug_tree *Tree = AddTree(DebugState, RootGroup, MouseP);
                DebugState->HotInteraction.Type = DebugInteraction_Move;
                DebugState->HotInteraction.P = &Tree->UIP;
            } break;

            case DebugInteraction_Select:
            {
                if(!Input->ShiftDown)
                {
                    ClearSelection(DebugState);
                }
                AddToSelection(DebugState, DebugState->HotInteraction.ID);
            } break;
        }

        DebugState->Interaction = DebugState->HotInteraction;
    }
    else
    {
        DebugState->Interaction.Type = DebugInteraction_NOP;
    }
}

internal debug_element *
GetOrCreateElement(debug_state *DebugState, debug_event *Event,
                   debug_variable_link *Parent, u32 Op);

internal void
DEBUGMarkEditedEvent(debug_state *DebugState, debug_event *Event)
{
    if(Event)
    {
        GlobalDebugTable->EditEvent = *Event; // NOTE: The original GUID needs to be saved
        GlobalDebugTable->EditEvent.GUID =
            GetOrCreateElement(DebugState, Event, 0, DebugElement_AddToGroup|DebugElement_CreateHierarchy)->OriginalGUID;
    }
}

internal void
DEBUGEndInteract(debug_state *DebugState, game_input *Input, v2 MouseP)
{
    u32 FrameOrdinal = DebugState->MostRecentFrameOrdinal;
    switch(DebugState->Interaction.Type)
    {
        case DebugInteraction_ToggleExpansion:
        {
            debug_view *View = GetOrCreateDebugViewFor(DebugState, DebugState->Interaction.ID);
            View->Collapsible.ExpandedAlways = !View->Collapsible.ExpandedAlways;
        } break;

        case DebugInteraction_SetU32:
        {
            *(u32 *)DebugState->Interaction.Target = DebugState->Interaction.U32;
        } break;

        case DebugInteraction_SetPointer:
        {
            *(void **)DebugState->Interaction.Target = DebugState->Interaction.Pointer;
        } break;

        case DebugInteraction_ToggleValue:
        {
            debug_event *Event = &DebugState->Interaction.Element->Frames[FrameOrdinal].MostRecentEvent->Event;
            Assert(Event);
            switch(Event->Type)
            {
                case DebugType_b32:
                {
                    Event->Value_b32 = !Event->Value_b32;
                } break;
            }
            DEBUGMarkEditedEvent(DebugState, Event);
        } break;
    }

    DebugState->Interaction.Type = DebugInteraction_None;
    DebugState->Interaction.Generic = 0;
}

internal void
DEBUGInteract(debug_state *DebugState, game_input *Input, v2 MouseP)
{
    v2 dMouseP = MouseP - DebugState->LastMouseP;


//   if(Input->MouseButtons[PlatformMouseButton_Right].EndedDown)
//   {
//       if(Input->MouseButtons[PlatformMouseButton_Right].HalfTransitionCount > 0)
//       {
//           DebugState->MenuP = MouseP;
//       }
//       DrawDebugMainMenu(DebugState, RenderGroup, MouseP);
//   }
//   else if(Input->MouseButtons[PlatformMouseButton_Right].HalfTransitionCount > 0)

    if(DebugState->Interaction.Type)
    {
        u32 FrameOrdinal = DebugState->MostRecentFrameOrdinal;
        debug_tree *Tree = DebugState->Interaction.Tree;
        v2 *P = DebugState->Interaction.P;

        // NOTE: Mouse move interaction - drag
        switch(DebugState->Interaction.Type)
        {
            case DebugInteraction_DragValue:
            {
                debug_event *Event = DebugState->Interaction.Element ?
                    &DebugState->Interaction.Element->Frames[FrameOrdinal].MostRecentEvent->Event : 0;

                switch(Event->Type)
                {
                    case DebugType_f32:
                    {
                        Event->Value_f32 += 0.1f*dMouseP.y;
                    } break;
                }
                DEBUGMarkEditedEvent(DebugState, Event);
            } break;

            case DebugInteraction_Resize:
            {
                *P += V2(dMouseP.x, -dMouseP.y);
                P->x = Max(P->x, 10.0f);
                P->y = Max(P->y, 10.0f);
            } break;

            case DebugInteraction_Move:
            {
                *P += V2(dMouseP.x, dMouseP.y);
            } break;
        }

        // NOTE: Click interaction
        for(u32 TransitionIndex = Input->MouseButtons[PlatformMouseButton_Left].HalfTransitionCount;
            TransitionIndex > 1;
            --TransitionIndex)
        {
            // NOTE: Handle clicks inside a frame if wailing on mouse button
            DEBUGEndInteract(DebugState, Input, MouseP);
            DEBUGBeginInteract(DebugState, Input, MouseP);
        }

        if(!Input->MouseButtons[PlatformMouseButton_Left].EndedDown)
        {
            DEBUGEndInteract(DebugState, Input, MouseP);
        }
    }
    else
    {
        // NOTE: Not interacting atm, but might go into interaction
        DebugState->HotInteraction = DebugState->NextHotInteraction;

        for(u32 TransitionIndex = Input->MouseButtons[PlatformMouseButton_Left].HalfTransitionCount;
            TransitionIndex > 1;
            --TransitionIndex)
        {
            // NOTE: Handle clicks inside a frame if wailing on mouse button
            DEBUGBeginInteract(DebugState, Input, MouseP);
            DEBUGEndInteract(DebugState, Input, MouseP);
        }

        // NOTE: Once hit the 1 transition
        if(Input->MouseButtons[PlatformMouseButton_Left].EndedDown)
        {
            DEBUGBeginInteract(DebugState, Input, MouseP);
        }
    }

    DebugState->LastMouseP = MouseP;
}

internal u32
GetLaneFromThreadIndex(debug_state *DebugState, u32 ThreadIndex)
{
    u32 Result = 0;

    // TODO: Implement thread_id lookup

    return(Result);
}

internal debug_thread *
GetDebugThread(debug_state *DebugState, u32 ThreadID)
{
    debug_thread *Result = 0;
    for(debug_thread *Thread = DebugState->FirstThread;
        Thread;
        Thread = Thread->Next)
    {
        if(Thread->ID == ThreadID)
        {
            Result = Thread;
            break;
        }
    }

    if(!Result)
    {
        FREELIST_ALLOCATE(Result, DebugState->FirstFreeThread, PushStruct(&DebugState->DebugArena, debug_thread));

        Result->ID = ThreadID;
        Result->LaneIndex = DebugState->FrameBarLaneCount++;
        Result->FirstOpenCodeBlock = 0;
        Result->FirstOpenDataBlock = 0;
        Result->Next = DebugState->FirstThread;
        DebugState->FirstThread = Result;
    }

    return(Result);
}

internal void
FreeVariableGroup(debug_state *DebugState, debug_variable_link *Group)
{
    Assert(!"Not implemented");
}

internal debug_variable_link *
CreateVariableLink(debug_state *DebugState, u32 NameLength, char *Name)
{
    debug_variable_link *Link = PushStruct(&DebugState->DebugArena, debug_variable_link);
    DLIST_INIT(GetSentinel(Link));
    Link->Next = Link->Prev = 0;
    Link->Name = NameLength ? PushAndNullTerminate(&DebugState->DebugArena, NameLength, Name) : 0;
    Link->Element = 0;

    return(Link);
}

internal debug_variable_link *
AddElementToGroup(debug_state *DebugState, debug_variable_link *Parent, debug_element *Element)
{
    debug_variable_link *Link = CreateVariableLink(DebugState, 0, 0);

    if(Parent)
    {
        DLIST_INSERT_AS_LAST(GetSentinel(Parent), Link);
    }
    Link->Element = Element;

    return(Link);
}

internal debug_variable_link *
AddLinkToGroup(debug_state *DebugState, debug_variable_link *Parent, debug_variable_link *Link)
{
    DLIST_INSERT_AS_LAST(GetSentinel(Parent), Link);
    return(Link);
}

internal debug_variable_link *
CloneVariableLink(debug_state *DebugState, debug_variable_link *DestGroup, debug_variable_link *Source)
{
    debug_variable_link *Dest = AddElementToGroup(DebugState, DestGroup, Source->Element); // TODO: Create this free-standing
    // NOTE: Can use the same string; no need to copy!
    Dest->Name = Source->Name;
    if(HasChildren(Source))
    {
        for(debug_variable_link *Child = Source->FirstChild;
            Child != GetSentinel(Source);
            Child = Child->Next)
        {
            CloneVariableLink(DebugState, Dest, Child);
        }
    }

    return(Dest);
}

internal debug_variable_link *
CloneVariableLink(debug_state *DebugState, debug_variable_link *Source)
{
    debug_variable_link *Result = CloneVariableLink(DebugState, 0, Source);
    return(Result);
}

internal debug_variable_link *
GetOrCreateGroupWithName(debug_state *DebugState, debug_variable_link *Parent, u32 NameLength, char *Name)
{
    debug_variable_link *Result = 0;
    for(debug_variable_link *Link = Parent->FirstChild;
        Link != GetSentinel(Parent);
        Link = Link->Next)
    {
        if(StringsAreEqual(NameLength, Name, Link->Name))
        {
            Result = Link;
        }
    }

    if(!Result)
    {
        Result = CreateVariableLink(DebugState, NameLength, Name);
        AddLinkToGroup(DebugState, Parent, Result);
    }

    return(Result);
}

internal debug_variable_link *
GetGroupForHierarchicalName(debug_state *DebugState, debug_variable_link *Parent, char *Name, b32 CreateTerminal)
{
    debug_variable_link *Result = Parent;

    char *FirstSeparator = 0;
    char *Scan = Name;
    for(;
        *Scan;
        ++Scan)
    {
        if(*Scan == '/')
        {
            FirstSeparator = Scan;
            break;
        }
    }

    if(FirstSeparator || CreateTerminal)
    {
        u32 NameLength = 0;
        if(FirstSeparator)
        {
            NameLength = (u32)(FirstSeparator - Name);
        }
        else
        {
            NameLength = (u32)(Scan - Name); // NOTE: Creates the full name at the end of string - like scan is really first separator
        }

        Result = GetOrCreateGroupWithName(DebugState, Parent, NameLength, Name);
        if(FirstSeparator)
        {
            Result = GetGroupForHierarchicalName(DebugState, Result, FirstSeparator + 1, CreateTerminal);
        }
    }

    return(Result);
}

// TODO: Too much is happening in this function, it 1) Adds to group 2) Adds to Heirarchy
internal debug_element *
GetOrCreateElement(debug_state *DebugState, debug_event *Event, debug_variable_link *Parent,
                   enum32(debug_element_add_op) Op)
{
    Assert(Event->GUID);

    if(!Parent)
    {
        Parent = DebugState->RootGroup;
    }

    debug_parsed_name ParsedName = DebugParseName(Event->GUID, Event->Name);

    // NOTE: Problem is: Don't know how big this is, it could be a
    // 32-bit value or a 64-bit. String table chances are in a defined
    // location, assuming is the top part is not going to be
    // relevant. Pointers should not be unaligned.
    u32 HashIndex = (ParsedName.HashValue % Len(DebugState->ElementHash));

    debug_element *Result = GetElementFromGUID(DebugState, HashIndex, Event->GUID);
    if(!Result)
    {
        Result = PushStruct(&DebugState->DebugArena, debug_element);

        Result->OriginalGUID = Event->GUID;
        Result->GUID = PushString(&DebugState->DebugArena, Event->GUID);
        Result->FileNameCount = ParsedName.FileNameCount;
        Result->LineNumber = ParsedName.LineNumber;
        Result->Name = PushString(&DebugState->DebugArena, ParsedName.Name);
        Result->Type = (debug_type)Event->Type;

        Result->NextInHashInternal = DebugState->ElementHash[HashIndex];
        DebugState->ElementHash[HashIndex] = Result;

        debug_variable_link *ParentGroup = Parent;
        if(Op & DebugElement_CreateHierarchy)
        {
            ParentGroup = GetGroupForHierarchicalName(DebugState, Parent, GetName(Result), false);
        }

        if(Op & DebugElement_AddToGroup)
        {
            AddElementToGroup(DebugState, ParentGroup, Result);
        }
    }

    return(Result);
}

internal open_debug_block *
AllocateOpenDebugBlock(debug_state *DebugState, debug_element *Element,
                       u32 FrameIndex, debug_event *Event,
                       open_debug_block **FirstOpenBlock)
{
    open_debug_block *Result = 0;
    FREELIST_ALLOCATE(Result, DebugState->FirstFreeBlock, PushStruct(&DebugState->DebugArena, open_debug_block));

    Result->StartingFrameIndex = FrameIndex;
    Result->BeginClock = Event->Clock;
    Result->Element = Element;
    Result->NextFree = 0;

    // STUDY: Double pointers, e.g. "**FirstOpenBlock" to is a replace addresses
    Result->Parent = *FirstOpenBlock;
    *FirstOpenBlock = Result;

    return(Result);
}

internal void
DeallocateOpenDebugBlock(debug_state *DebugState, open_debug_block **FirstOpenBlock)
{
    open_debug_block *FreeBlock = *FirstOpenBlock;
    *FirstOpenBlock = FreeBlock->Parent;

    FreeBlock->NextFree = DebugState->FirstFreeBlock;
    DebugState->FirstFreeBlock = FreeBlock;
}

// internal b32
// EventsMatch(debug_event A, debug_event B)
// {
//     // TODO: Have counters for blocks?
//     b32 Result = (A.ThreadID == B.ThreadID);
// 
//     return(Result);
// }

internal void
FreeFrame(debug_state *DebugState, u32 FrameOrdinal)
{
    Assert(FrameOrdinal < DEBUG_FRAME_COUNT); // STUDY: FrameOrdinal that is passed should already be wrapped

    u32 FreedEventCount = 0;

    foreach(u32, ElementHashIndex, DebugState->ElementHash)
    {
        for(debug_element *Element = DebugState->ElementHash[ElementHashIndex];
            Element;
            Element = Element->NextInHashInternal)
        {
            debug_element_frame *ElementFrame = Element->Frames + FrameOrdinal;
            while(ElementFrame->OldestEvent)
            {
                debug_stored_event *FreeEvent = ElementFrame->OldestEvent;
                ElementFrame->OldestEvent = FreeEvent->Next;
                FREELIST_DEALLOCATE(FreeEvent, DebugState->FirstFreeStoredEvent);
                ++FreedEventCount;
            }
            *ElementFrame = {};
        }
    }

    debug_frame *Frame = DebugState->Frames + FrameOrdinal;
    Assert(Frame->StoredEventCount == FreedEventCount); // TODO: STUDY: Frame freed twice - it is debug code so not really necessary, when began on init

    *Frame = {};
}

internal void
InitFrame(debug_state *DebugState, u64 BeginClock, debug_frame *Result)
{
    Result->FrameIndex = DebugState->TotalFrameCount++;
    Result->FrameBarScale = 1.0f;
    Result->BeginClock = BeginClock;
}

internal void
IncrementFrameOrdinal(u32 *Ordinal)
{
    *Ordinal = (*Ordinal + 1) % DEBUG_FRAME_COUNT;
}

internal void
FreeOldestFrame(debug_state *DebugState)
{
    FreeFrame(DebugState, DebugState->OldestFrameOrdinal); // STUDY: No need for freelists, we advance freeframes faster than memory

    if(DebugState->OldestFrameOrdinal == DebugState->MostRecentFrameOrdinal)
    {
        // NOTE: Frame would just got delete // NOTE: Oldest Frame would've just been deleted
        IncrementFrameOrdinal(&DebugState->MostRecentFrameOrdinal);
    }
    IncrementFrameOrdinal(&DebugState->OldestFrameOrdinal);
}

// STUDY: Two ways to do this: leave like this, debug_frame *CollationFrame = DebugState->Frames[DebugState->CollationFrameOrdinal]
// or every time we increment also update a pointer which points to the correct one.
internal debug_frame *
GetCollationFrame(debug_state *DebugState)
{
    debug_frame *Result = DebugState->Frames + DebugState->CollationFrameOrdinal;
    return(Result);
}

internal debug_stored_event *
StoreEvent(debug_state *DebugState, debug_element *Element, debug_event *Event)
{
    debug_stored_event *Result = 0;
    while(!Result)
    {
        Result = DebugState->FirstFreeStoredEvent;
        if(Result)
        {
            DebugState->FirstFreeStoredEvent = Result->NextFree;
        }
        else
        {
            // NOTE: Assume you never free, you can just have it!
            Result = PushStruct(&DebugState->PerFrameArena, debug_stored_event);
        }
    }

    debug_frame *CollationFrame = GetCollationFrame(DebugState);

    Result->Next = 0;
    Result->FrameIndex = CollationFrame->FrameIndex; // NOTE: Stores absolute frame index
    Result->Event = *Event;

    ++CollationFrame->StoredEventCount;

    debug_element_frame *Frame = Element->Frames + DebugState->CollationFrameOrdinal;
    if(Frame->MostRecentEvent)
    {
        // STUDY: Expanded version
        // Element->MostRecentEvent->Next = Storedevent;
        // Element->MostRecentEvent = Storedevent;

        // NOTE: Most recent event is the tail pointer.
        // TODO: This is where a double linked list would be useful here!
        Frame->MostRecentEvent = Frame->MostRecentEvent->Next = Result;
    }
    else
    {
        // NOTE: Oldest recent event is the head pointer.
        Frame->OldestEvent = Frame->MostRecentEvent = Result;
    }

    return(Result);
}

internal void
CollateDebugRecords(debug_state *DebugState, u32 EventCount, debug_event *EventArray)
{
    forN(u32, EventIndex, EventCount)
    {
        debug_event *Event = EventArray + EventIndex;
        if(Event->Type == DebugType_FrameMarker)
        {
            debug_frame *CollationFrame = GetCollationFrame(DebugState);

            CollationFrame->EndClock = Event->Clock;
            if(CollationFrame->RootProfileNode)
            {
                CollationFrame->RootProfileNode->ProfileNode.Duration =
                    (CollationFrame->EndClock - CollationFrame->BeginClock);
            }

            CollationFrame->WallSecondsElapsed = Event->Value_f32;

//            f32 ClockRange = (f32)(CollationFrame->EndClock - CollationFrame->BeginClock);
            ++DebugState->TotalFrameCount;

            if(DebugState->Paused)
            {
                FreeFrame(DebugState, DebugState->CollationFrameOrdinal);
            }
            else
            {
                DebugState->MostRecentFrameOrdinal = DebugState->CollationFrameOrdinal;
                IncrementFrameOrdinal(&DebugState->CollationFrameOrdinal);
                if(DebugState->CollationFrameOrdinal == DebugState->OldestFrameOrdinal)
                {
                    FreeOldestFrame(DebugState); // NOTE: Delete the oldest frame, and move it forward as we are about to start writing into it.
                }
                CollationFrame = GetCollationFrame(DebugState);
            }
            InitFrame(DebugState, Event->Clock, CollationFrame);
        }
        else
        {
            debug_frame *CollationFrame = GetCollationFrame(DebugState);
            Assert(CollationFrame);

            u32 FrameIndex = DebugState->TotalFrameCount - 1;
            debug_thread *Thread = GetDebugThread(DebugState, Event->ThreadID);
            u64 RelativeClock = Event->Clock - CollationFrame->BeginClock;

            // NOTE: Want to know if I'm in a data block, it's
            // element should be my parent - but not anything
            // else; Use whatever it was as my initial parent.
            debug_variable_link *DefaultParentGroup = DebugState->RootGroup;
            if(Thread->FirstOpenDataBlock)
            {
                DefaultParentGroup = Thread->FirstOpenDataBlock->Group;
            }

            switch(Event->Type)
            {
                // NOTE: Each element must have an open/close
                // block. It tells us when a block entered and exit
                // (not restricted to a function), forming a pattern
                // linked list entry/exit entries -> it tells us every
                // time this function was called and how. We would not
                // know who called it. We can determine it by sorting
                // in temporal order - we don't want to sum up what
                // children's was whose. When we store an event of
                // this type, we record which debug element was the
                // parent, called "Call Attribution".
                case DebugType_BeginBlock:
                {
                    ++CollationFrame->ProfileBlockCount;
                    // TODO: We can consider avoiding the profile group!
                    debug_element *Element =
                        GetOrCreateElement(DebugState, Event, DebugState->ProfileGroup,
                                           DebugElement_AddToGroup);

                    debug_stored_event *ParentEvent = CollationFrame->RootProfileNode;
                    u64 ClockBasis = CollationFrame->BeginClock; // NOTE: Basis if we don't have an open group
                    if(Thread->FirstOpenCodeBlock)
                    {
                        // NOTE: May have many threads executing at
                        // once, cannot look at global variable or
                        // state since each thread could have many
                        // open profile blocks during collation.
                        ParentEvent = Thread->FirstOpenCodeBlock->Node;
                        ClockBasis = Thread->FirstOpenCodeBlock->BeginClock;
                    }
                    else if(!ParentEvent)
                    {
                        debug_event NullEvent = {};
                        ParentEvent = StoreEvent(DebugState, DebugState->RootProfileElement, &NullEvent);
                        debug_profile_node *Node = &ParentEvent->ProfileNode;
                        Node->Element = 0;
                        Node->FirstChild = 0;
                        Node->NextSameParent = 0;
                        Node->ParentRelativeClock = 0;
                        Node->Duration = 0;
                        Node->DurationOfChildren = 0;
                        Node->ThreadOrdinal = 0;
                        Node->CoreIndex = 0;

                        ClockBasis = CollationFrame->BeginClock;
                        CollationFrame->RootProfileNode = ParentEvent;
                    }

                    // STUDY: Events are transitory - after being
                    // processed, we cannot guarantee its live anymore
                    // NOTE: Cheesy overwrite profile code.
                    debug_stored_event *StoredEvent = StoreEvent(DebugState, Element, Event);
                    debug_profile_node *Node = &StoredEvent->ProfileNode;
                    Node->Element = Element;
                    Node->FirstChild = 0;
                    Node->ParentRelativeClock = Event->Clock - ClockBasis; // NOTE: OpenDebugBlock OpeningEvent in parent block will be our relative clock is
                    Node->Duration = 0;
                    Node->DurationOfChildren = 0;
                    Node->ThreadOrdinal = (u16)Thread->LaneIndex;
                    Node->CoreIndex = Event->CoreIndex; // TODO: RDTSCP?

                    // NOTE: Thread in reverse order as we don't care about the order
                    Node->NextSameParent = ParentEvent->ProfileNode.FirstChild;
                    ParentEvent->ProfileNode.FirstChild = StoredEvent;

                    open_debug_block *DebugBlock = AllocateOpenDebugBlock(
                        DebugState, Element, FrameIndex, Event,
                        &Thread->FirstOpenCodeBlock);
                    DebugBlock->Node = StoredEvent;
                } break;

                case DebugType_EndBlock:
                {
                    if(Thread->FirstOpenCodeBlock)
                    {
                        open_debug_block *MatchingBlock = Thread->FirstOpenCodeBlock;
                        Assert(Thread->ID == Event->ThreadID);

                        // NOTE: Duration could be longer than frame,
                        // we are only classifying by what frames you
                        // started in
                        // STUDY: We could either go to first child to
                        // sum all the durations or include the total
                        // nodes' duration into the block. We do the
                        // latter because we don't want to keep happening.
                        debug_profile_node *Node = &MatchingBlock->Node->ProfileNode;
                        Node->Duration = Event->Clock - MatchingBlock->BeginClock;

                        DeallocateOpenDebugBlock(DebugState, &Thread->FirstOpenCodeBlock);

                        if(Thread->FirstOpenCodeBlock)
                        {
                            debug_profile_node *ParentNode =
                                &Thread->FirstOpenCodeBlock->Node->ProfileNode;
                            ParentNode->DurationOfChildren += Node->Duration; // STUDY: Knows to clip by duration.
                        }
                    }
                } break;

                case DebugType_OpenDataBlock:
                {
                    ++CollationFrame->DataBlockCount;

                    open_debug_block *DebugBlock = AllocateOpenDebugBlock(
                        DebugState, 0, FrameIndex, Event, &Thread->FirstOpenDataBlock);

                    debug_parsed_name ParsedName = DebugParseName(Event->GUID, Event->Name);
                    DebugBlock->Group =
                        GetGroupForHierarchicalName(DebugState, DefaultParentGroup, ParsedName.Name, true);
                } break;

                case DebugType_CloseDataBlock:
                {
                    if(Thread->FirstOpenDataBlock)
                    {
                        open_debug_block *MatchingBlock = Thread->FirstOpenDataBlock;
                        Assert(Thread->ID == Event->ThreadID);
                        DeallocateOpenDebugBlock(DebugState, &Thread->FirstOpenDataBlock);
                    }
                } break;

                default:
                {
                    debug_element *Element = GetOrCreateElement(DebugState, Event, DefaultParentGroup,
                                                                DebugElement_AddToGroup|DebugElement_CreateHierarchy);
                    Element->OriginalGUID = Event->GUID; // TODO: Remove? Should this even be here at all?
                    StoreEvent(DebugState, Element, Event); // NOTE: Feed-forward values gets piled up (elements are overridden).
                } break;
            }
        }
    }
}

// STUDY: Instead of creating a debug struct inside Win32 and point to
// it, set it to 0's so you know it's initialised. Interesting we can
// set the pointer to not be anything at all. We can return debug
// state, initialised would be if it was set to 0 or not
internal debug_state *
DEBUGInit(v2s Dim)
{
    debug_state *DebugState = BootstrapPushStruct(debug_state, DebugArena);

    DebugState->CollationFrameOrdinal = 1;
    DebugState->TreeSentinel.Next = &DebugState->TreeSentinel;
    DebugState->TreeSentinel.Prev = &DebugState->TreeSentinel;

    DebugState->RootGroup = CreateVariableLink(DebugState, 4, "Root");
    DebugState->RootInfoSize = 256;
    DebugState->RootGroup->Name =
        DebugState->RootInfo = (char *)PushSize(&DebugState->DebugArena, DebugState->RootInfoSize);

    DebugState->ProfileGroup = CreateVariableLink(DebugState, 7, "Profile");

    debug_event RootProfileEvent = {};
    RootProfileEvent.GUID = DEBUG_NAME("RootProfile");
    RootProfileEvent.Name = "RootProfile";
    DebugState->RootProfileElement = GetOrCreateElement(DebugState, &RootProfileEvent, 0, 0);

    AddTree(DebugState, DebugState->RootGroup, V2(-0.5f*Dim.Width, 0.5f*Dim.Height));

    return(DebugState);
}

internal void
DEBUGStart(debug_state *DebugState, game_render_commands *Commands, game_assets *Assets, v2s Dim)
{
    TIMED_FUNCTION();

    DebugState->RenderGroup = BeginRenderGroup(Assets, Commands, Dim);

    DebugState->DebugFont = PushFont(&DebugState->RenderGroup, DebugState->FontID);
    DebugState->DebugFontInfo = GetFontInfo(DebugState->RenderGroup.Assets, DebugState->FontID);

    asset_vector MatchVector = {};
    MatchVector.E[Tag_FontType] = (f32)FontType_Debug;
    DebugState->FontID = GetBestMatchFontFrom(Assets, Asset_Font, &MatchVector);

    DebugState->FontScale = 1.0f;
    // COULDDO: Reverse Z/Infinite Far Clip Plane would mean we would have to undo 2.0f
    // STUDY: Sets aspect with height in setcameratransform call
    SetCameraXform(&DebugState->RenderGroup, true, 1.0f,
                   M4x3(V3(2.0f/Dim.Width, 0, 0), V3(0, 2.0f/Dim.Width, 0), V3(0, 0, 1), V3(0, 0, 0)),
                   -10000.0f, 10000.0f);
    DebugState->LeftEdge  = -0.5f*Dim.Width;
    DebugState->RightEdge = 0.5f*Dim.Width;

    DebugState->TooltipXform = DefaultFlatXform();
    DebugState->TextXform = DefaultFlatXform();
    DebugState->ShadowXform = DefaultFlatXform();
    DebugState->UIXform = DefaultFlatXform();
    DebugState->BackingXform = DefaultFlatXform();

    DebugState->BackingXform.OffsetP.z = -5000.0f;
    DebugState->ShadowXform.OffsetP.z = -4000.0f;
    DebugState->UIXform.OffsetP.z = -3000.0f;
    DebugState->TextXform.OffsetP.z = -2000.0f;
    DebugState->TooltipXform.OffsetP.z = -1000.0f;

    DebugState->DefaultClipRect = DebugState->RenderGroup.LastSetup.ClipRect;

    DebugState->TooltipCount = 0;

    if(!DebugState->Paused)
    {
        DebugState->ViewingFrameOrdinal = DebugState->MostRecentFrameOrdinal;
    }
}

#if 0
internal void
DEBUGDumpStruct(u32 MemberCount, member_definition *MemberDefs, void *StructPtr, u32 IndentLevel = 0)
{
    forN(u32, MemberIndex, MemberCount)
    {
        char TextBufferBase[256];
        char *TextBuffer = TextBufferBase;
        forN(u32, Indent, IndentLevel)
        {
            *TextBuffer++ = ' ';
            *TextBuffer++ = ' ';
            *TextBuffer++ = ' ';
            *TextBuffer++ = ' ';
        }
        TextBuffer[0] = 0;
        size_t TextBufferLeft = (TextBufferBase + sizeof(TextBufferBase)) - TextBuffer;

        member_definition *Member = MemberDefs + MemberIndex;

        void *MemberPtr = (((u8 *)StructPtr) + Member->Offset);
        if(Member->Flags & MetaMemberFlag_IsPointer)
        {
            MemberPtr = *(void **)MemberPtr;
        }

        if(MemberPtr)
        {
            switch(Member->Type)
            {
                case MetaType_u32:
                {
                    _snprintf_s(TextBuffer, TextBufferLeft, TextBufferLeft, "%s: %u", Member->Name, *(u32 *)MemberPtr);
                } break;

                case MetaType_b32:
                {
                    _snprintf_s(TextBuffer, TextBufferLeft, TextBufferLeft, "%s: %u", Member->Name, *(b32 *)MemberPtr);
                } break;

                case MetaType_s32:
                {
                    _snprintf_s(TextBuffer, TextBufferLeft, TextBufferLeft, "%s: %d", Member->Name, *(s32 *)MemberPtr);
                } break;

                case MetaType_f32:
                {
                    _snprintf_s(TextBuffer, TextBufferLeft, TextBufferLeft, "%s: %f", Member->Name, *(f32 *)MemberPtr);
                } break;

                case MetaType_v2:
                {
                    _snprintf_s(TextBuffer, TextBufferLeft, TextBufferLeft, "%s: {%f,%f}",
                                Member->Name,
                                ((v2 *)MemberPtr)->x,
                                ((v2 *)MemberPtr)->y);
                } break;

                case MetaType_v3:
                {
                    _snprintf_s(TextBuffer, TextBufferLeft, TextBufferLeft, "%s: {%f,%f,%f}",
                                Member->Name,
                                ((v3 *)MemberPtr)->x,
                                ((v3 *)MemberPtr)->y,
                                ((v3 *)MemberPtr)->z);
                } break;

                META_HANDLE_TYPE_DUMP(MemberPtr, IndentLevel + 1);
            }
        }

        if(TextBuffer[0])
        {
            DEBUGTextLine(TextBufferBase);
        }
    }
}
#endif

internal void
DEBUGEnd(debug_state *DebugState, game_input *Input)
{
    TIMED_FUNCTION();

    render_group *RenderGroup = &DebugState->RenderGroup;
    PushSortBarrier(RenderGroup, true);

    debug_event *HotEvent = 0;

    debug_platform_memory_stats MemStats = Platform.DEBUGGetMemoryStats();

    debug_frame *MostRecentFrame = DebugState->Frames + DebugState->ViewingFrameOrdinal;

    // NOTE: Prints how long did we call from the last call to
    // SwapBuffers to the next (we stall out at 16ms since vsync is
    // on) under frame display. d = datablocks like entity data.
    FormatString(DebugState->RootInfoSize, DebugState->RootInfo,
                 "%.02fms %de %dp %dd - Mem: %lu blocks, %lu used / %lu size",
                 MostRecentFrame->WallSecondsElapsed * 1000.0f,
                 MostRecentFrame->StoredEventCount,
                 MostRecentFrame->ProfileBlockCount,
                 MostRecentFrame->DataBlockCount,
                 MemStats.BlockCount,
                 MemStats.TotalUsed,
                 MemStats.TotalSize);

    DebugState->AltUI = Input->MouseButtons[PlatformMouseButton_Right].EndedDown; // NOTE: Left + Right Click
    v2 MouseP = Unproject(&DebugState->RenderGroup, &RenderGroup->GameXForm, Input->Mouse.xy, 0.0f).xy;
    DebugState->MouseTextLayout = BeginLayout(DebugState, MouseP, MouseP);
    DrawTrees(DebugState, MouseP);
    EndLayout(&DebugState->MouseTextLayout);
    DEBUGInteract(DebugState, Input, MouseP);

    DrawTooltips(DebugState);

//    DEBUGTextLine("\\5C0F\\8033\\6728\\514E");
    //DEBUGTextLine("AVA WA Ta");
    // NOTE: Exclusive to debugger!
    EndRenderGroup(&DebugState->RenderGroup);

    // NOTE: Clear the UI state for the frame
    DebugState->NextHotInteraction = {};
}

// COULDDO: Expand out and remove function?
internal game_assets *
DEBUGGetGameAssets(game_memory *Memory)
{
    game_assets *Assets = 0;

    tran_state *TranState = Memory->TranState;
    if(TranState)
    {
        Assets = TranState->Assets;
    }

    return(Assets);
}

extern "C"
DEBUG_GAME_FRAME_END(DEBUGGameFrameEnd)
{
    GlobalDebugTable->EditEvent = {}; // NOTE: Make sure this is cleared before debugging

    // STUDY: Ping-pong / Toggle between the two arrays. Atomic exchange clears out the value, sets new later.
    GlobalDebugTable->CurrentEventArrayIndex = !GlobalDebugTable->CurrentEventArrayIndex;
    u64 ArrayIndex_EventIndex = AtomicExchangeU64(&GlobalDebugTable->EventArrayIndex_EventIndex,
                                                  (u64)GlobalDebugTable->CurrentEventArrayIndex << 32);

    u32 EventArrayIndex = ArrayIndex_EventIndex >> 32;
    Assert(EventArrayIndex <= 1);
    u32 EventCount = ArrayIndex_EventIndex & 0xFFFFFFFF;

    if(!Memory->DebugState)
    {
        Memory->DebugState = DEBUGInit(RenderCommands->Dim);
    }

    debug_state *DebugState = Memory->DebugState;
    if(DebugState)
    {
        game_assets *Assets = DEBUGGetGameAssets(Memory);

        DEBUGStart(DebugState, RenderCommands, Assets, RenderCommands->Dim);
        CollateDebugRecords(DebugState, EventCount, GlobalDebugTable->Events[EventArrayIndex]);

        DEBUGEnd(DebugState, Input);
    }
}
