/* ========================================================================
   $File: $
   $Date: $
   $Revision: $
   $Creator: Michael Chow $
   $Notice: $
   ======================================================================== */

#include "symbol_preprocessor.h"

internal char *
ReadEntireFileZ(char *FileName)
{
    char *Result = 0;

    FILE *File = fopen(FileName, "r");
    if(File)
    {
        DEFER(fclose(File));

        fseek(File, 0, SEEK_END);
        umm FileSize = ftell(File);
        fseek(File, 0, SEEK_SET);

        Result = (char *)malloc(FileSize + 1);
        fread(Result, FileSize, 1, File);
        Result[FileSize] = 0;
    }

    return(Result);
}

static void
EatAllWhitespace(tokenizer *Tokenizer)
{
    for(;;)
    {
        if(IsWhitespace(Tokenizer->At[0]))
        {
            ++Tokenizer->At;
        }
        else
        {
            break;
        }
    }
}

internal token
GetToken(tokenizer *Tokenizer)
{
    EatAllWhitespace(Tokenizer);

    token Token = {};
    Token.Text.Size = 1;
    Token.Text.Data = Tokenizer->At;
    u8 C = Tokenizer->At[0];
    ++Tokenizer->At;
    switch(C)
    {
        case '\0': {Token.Type = Token_EndOfStream;} break;
        case '$':  {Token.Type = Token_Radix40_Symbol;} break;

        default:
        {
            if(IsAlnum(C))
            {
                Token.Type = Token_Identifier;
                while(IsAlnum((char)Tokenizer->At[0]) ||
                      (Tokenizer->At[0] == '_'))
                {
                    ++Tokenizer->At;
                }

                Token.Text.Size = Tokenizer->At - Token.Text.Data;
            }
            else
            {
                Assert("Token unknown!");
            }
        }
    }

    return(Token);
}

internal void
ParseRadix40(tokenizer *Tokenizer, linear_memory_arena *TextArena)
{
    token NameToken = GetToken(Tokenizer);

    string Extract = LinearPushString(TextArena, NameToken.Text);

    meta_radix40_symbol *Meta = LinearPushStruct(TextArena, meta_radix40_symbol);
    Meta->Name = Extract;
    Meta->Next = FirstRadix40Symbol;
    FirstRadix40Symbol = Meta;
}

internal meta_radix40_symbol *
ReverseList(meta_radix40_symbol *Head)
{
    meta_radix40_symbol *Prev = 0;
    meta_radix40_symbol *Curr = Head;
    while(Curr)
    {
        meta_radix40_symbol *NextTemp = Curr->Next;
        Curr->Next = Prev;
        Prev = Curr;
        Curr = NextTemp;
    }

    return(Prev);
}

internal void
ReadCSV(char *FileName)
{
    FILE *Out = fopen(FileName, "rb");
    if(Out)
    {
        u8 BOMHeader[3] = {};
        umm BytesRead = fread(BOMHeader, 1, 3, Out);

        // NOTE: If first 3 bytes not BOM, set back to byte 0
        Assert(BytesRead != 3 || BOMHeader[0] != 0xEF || BOMHeader[1] != 0xBB || BOMHeader[2] != 0xBF);
    }
}

internal void
WriteCSV(char *FileName)
{
    FILE *Out = fopen(FileName, "wb");
    if(Out)
    {
        DEFER(fclose(Out));

        u8 BOMHeader[3] = { 0xEF, 0xBB, 0xBF };
        fwrite(BOMHeader, 1, 3, Out);

        // COULDDO: Count number of cells?
        // COULDDO: If there are more columns to fill in, you can't take len()
        char *CSVHeader = "";
        char *CSVEmptyRows = "";
        forN(u32, LocIndex, Len(LocColumns) - 1) // NOTE: "Notes section is a special-case"
        {
            CSVHeader = d7sam_concat(CSVHeader)(LocColumns[LocIndex])(",");
            CSVEmptyRows = d7sam_concat(CSVEmptyRows)(",");
        }

        // IMPORTANT: Language CSV must be at the top!
        meta_radix40_symbol *Head = FirstRadix40Symbol;
        meta_radix40_symbol *Tail = ReverseList(Head);
        DEFER(ReverseList(Tail)); // NOTE: Reverse list
        for(meta_radix40_symbol *Meta = Tail;
            Meta;
            Meta = Meta->Next)
        {
            if((Meta->Name.Data[3] == '_') &&
               (Meta->Name.Data[4] == 'l') &&
               (Meta->Name.Data[5] == '_'))
            {
// NOTE: E.g. cuts "set_l_en_US", 6 places to "en_US"
#define SET_L_SIZE 6
                char *Shortened = (char *)Skip(Meta->Name, SET_L_SIZE).Data;
                CSVHeader = d7sam_concat(CSVHeader)(Shortened)(",");
                CSVEmptyRows = d7sam_concat(CSVEmptyRows)(",");
            }
            else
            {
                break;
            }
        }
        CSVHeader = d7sam_concat(CSVHeader)(LocColumns[Len(LocColumns) - 1])("\n");
        fprintf(Out, CSVHeader);

        for(meta_radix40_symbol *Meta = Tail;
            Meta;
            Meta = Meta->Next)
        {
            fprintf(Out, "%s%s\n", (char *)Meta->Name.Data, CSVEmptyRows);
        }
    }
}

int
main(int ArgCount, char **Args)
{
    linear_memory_arena TextArena;
    void *ArenaBase = GlobalMemory;
    LinearInitArena(&TextArena, Megabytes(64), (u8 *)ArenaBase);

    // NOTE: Will have problems in like 100 years, but would be a
    // remaster or something. Recompile script again.
    // Need to compare file + date!
    SYSTEMTIME Stamp;
    GetSystemTime(&Stamp);

    char *Year = (char *)Skip(WrapZ(d7sam_concat(Stamp.wYear)), 2).Data;
    char *Calendar = d7sam_concat(Stamp.wDay)(Stamp.wMonth)(Year)(Stamp.wHour)(Stamp.wMinute)(Stamp.wSecond);
    printf("#define $%s %llu\n",
           Calendar, ToRadix40(WrapZ(Calendar)));

    symbol_files SymbolFileNames = {};
    SymbolFileNames.Loc = "../loc/loc_symbol.txt";
    SymbolFileNames.Dev = "../dev/dev_symbol.txt";
    SymbolFileNames.Csv = "../loc/loc_generated.csv";

    forN(u32, FileIndex, Len(SymbolFileNames.E) - 1) // NOTE: Ignore generated file
    {
        char *FileContents = ReadEntireFileZ(SymbolFileNames.E[FileIndex]);

        tokenizer Tokenizer = {};
        Tokenizer.At = (u8 *)FileContents;

        b32 Parsing = true;
        while(Parsing)
        {
            token Token = GetToken(&Tokenizer);
            switch(Token.Type)
            {
                case Token_EndOfStream:
                {
                    Parsing = false;
                } break;

                case Token_Radix40_Symbol:
                {
                    ParseRadix40(&Tokenizer, &TextArena);
                } break;

                default:
                {
                }
            }
        }

        // NOTE: Loc file to .csv
        if(FileIndex == 0)
        {
            WriteCSV(SymbolFileNames.Csv);
        }
    }

    meta_radix40_symbol *Head = FirstRadix40Symbol;
    meta_radix40_symbol *Tail = ReverseList(Head);
    DEFER(ReverseList(Tail)); // NOTE: Reverse list
    for(meta_radix40_symbol *Meta = Tail;
        Meta;
        Meta = Meta->Next)
    {
        printf("#define $%s %llu\n",
               (char *)Meta->Name.Data, ToRadix40(Meta->Name));
    }
}

