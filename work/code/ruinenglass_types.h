#if !defined(RUINENGLASS_TYPES_H)
/* ========================================================================
   $File: $
   $Date: $
   $Revision: $
   $Creator: Michael Chow $
   $Notice: $
   ======================================================================== */

// NOTE(chowie): Prevent brackets {} from screwing formatting in Emacs
// STUDY(chowie): Extern prevents _C++ name mangling_
#define CExternStart extern "C" {
#define CExternEnd }

#ifdef __cplusplus
CExternStart
#endif

//
// Preprocessor
//

// TODO: Have the meta parser ignore its own #define
// NOTE: A macro that just vanishes
#define introspect(IGNORED)
#define counted_pointer(IGNORED)

//
// Compilers
//

#if !defined(COMPILER_MSVC)
#define COMPILER_MSVC 0
#endif

#if !defined(COMPILER_LLVM)
#define COMPILER_LLVM 0
#endif

#if !COMPILER_MSVC && !COMPILER_LLVM
#if _MSC_VER
#undef COMPILER_MSVC
#define COMPILER_MSVC 1
#else
// TODO: More compilers
#undef COMPILER_LLVM
#define COMPILER_LLVM 1
#endif
#endif

#if COMPILER_MSVC
#include <intrin.h>
#elif COMPILER_LLVM
#include <x86intrin.h>
#else
#error SSE/NEON optimisations are not available for this platform yet!!
#endif

//
// Commons
//

// RESOURCE: https://handmade.network/p/64/geometer/blog/p/3048-1_year_of_geometer_-_lessons_learnt
// for (int &x : vec) { x++; }
#define foreach(type, Value, array) for(type Value = 0; Value < Len(array); ++Value)
#define forN(type, Value, N) for(type Value = 0; Value < N; ++Value)

#define Len(Array) (sizeof(Array) / sizeof((Array)[0]))
#define Swap(type, A, B) {type Temp_ = (A); (A) = (B); (B) = Temp_;}

#if BUILD_SLOW
// TODO: Complete assertion macro!
#define Assert(Expression) if(!(Expression)) {*(volatile int *)0 = 0;}
// TODO(chowie): Explore proper logging functions? Connect with platform_api?
#define Logging(Message) 
#else
#define Assert(Expression)
#define Logging(Message)
#endif

#if BUILD_INTERNAL
#define NotImplemented Assert(!"NotImplemented")
#else
#define NotImplemented NotImplemented!!!!
#endif

// NOTE: Always asserts in a place that I never expect to code to get in practise
// And I don't want to create a bug at runtime
#define InvalidCodePath Assert(!"InvalidCodePath")
#define InvalidDefaultCase default: {InvalidCodePath;} break

#define Min(A, B) ((A < B) ? (A) : (B))
#define Min3(A, B, C) (Min(A, Min(B, C)))
#define Max(A, B) ((A > B) ? (A) : (B))
#define Max3(A, B, C) (Max(A, Max(B, C)))

#define Pi32 3.14159265359f
#define Tau32 6.28318530717958647692f
#define Euler32 2.718281828459045f
#define GoldenRatio64 1.61803398874989484820458683436563f

//
// Language Features
//

// RESOURCE: https://hero.handmade.network/forums/code-discussion/t/3190-field_array_implementation_union_of_fields_and_array
// NOTE(from Blake "rationalcoder" Martin): Syntactic sugar for vector
// likes (e.g. v2, v3). The downside is bad introspection; usually you
// wouldn't care for this kind of struct. No need for a
// terminator/fake field check!
// IMPORTANT(chowie): Use when you want to say MemoryArena[3] or
// Buttons[12] (to process them all together), and to reference
// individually e.g. PermArena, TempArena, AudioArena
#define Glue_(A, B) A##B
#define Glue(A, B) Glue_(A, B)

#define FIELD_ARRAY_(type, struct_definition, counter)                  \
typedef struct struct_definition Glue(_anon_array, counter);            \
union                                                                   \
{                                                                       \
    struct struct_definition;                                           \
    type E[sizeof(Glue(_anon_array, counter)) / sizeof(type)];          \
};                                                                      \
static_assert(sizeof(Glue(_anon_array, counter)) % sizeof(type) == 0,   \
              "Field Array of type '" #type "' must be a multiple of sizeof(" #type ")")\

#define FIELD_ARRAY(type, struct_definition)       \
FIELD_ARRAY_(type, struct_definition, __COUNTER__)

//
//

// RESOURCE(): https://andreleite.com/posts/2025/cpp/implementing-defer-in-cpp/
#define NAME_CONCAT_IMPL(x, y) x##y
#define NAME_CONCAT(x, y) NAME_CONCAT_IMPL(x, y)
#define DEFER_UNIQ(prefix) NAME_CONCAT(prefix, __COUNTER__)

typedef void (*defer_fn)(void*);
struct DeferGuard
{
    defer_fn fn;
    void* ctx;

    DeferGuard(defer_fn f, void* c) : fn(f), ctx(c) {}
    ~DeferGuard()
    {
        fn(ctx);
    }
};

#define DEFER_IMPL(ID, CAP, ...)                                    \
    auto NAME_CONCAT(ID, _lam) = CAP() {                            \
        __VA_ARGS__;                                                \
    };                                                              \
    struct NAME_CONCAT(ID, _Thunk) {                                \
        static void call(void* ctx) {                               \
            (*static_cast<decltype(NAME_CONCAT(ID, _lam))*>(ctx))();\
        }                                                           \
    };                                                              \
    DeferGuard NAME_CONCAT(ID, _g)(&NAME_CONCAT(ID, _Thunk)::call,  \
                                   &NAME_CONCAT(ID, _lam))

#define DEFER(...) DEFER_IMPL(DEFER_UNIQ(__defer_), [=], __VA_ARGS__)
#define DEFER_REF(...) DEFER_IMPL(DEFER_UNIQ(__defer_), [&], __VA_ARGS__)

//
// Basic Usage
// 

//
// FILE* f = fopen("data.txt", "rb");
// if (f)
// {
//     DEFER(fclose(f));
//     // Read data...
// }
//

//
// Modifying State (Capture by Reference) If you need the deferred
// code to see the latest state of a variable, or if you need to
// modify a variable in the outer scope, use DEFER_REF().
//

//
// Temp tmp = get_scratch();
// DEFER_REF(temp_end(&tmp));
// 
// Arena* arena = tmp.arena; // Allocate temp memory
// void* data = arena_push(arena, 1024);
//
// // ... use data ...
// 
// // Arena automatically resets to saved position when tmp goes out of scope
//

//
// Types
//

#if !defined(internal)
#define internal static
#endif
#define local_persist static
#define global static

#include <stdint.h>
#include <stddef.h>
#include <limits.h>
#include <float.h>

typedef int8_t s8;
typedef int16_t s16;
typedef int32_t s32;
typedef int64_t s64;
typedef s32 b32;

typedef uint8_t u8;
typedef uint16_t u16;
typedef uint32_t u32;
typedef uint64_t u64;

typedef float f32; // NOTE: Casey swaped to 'f' because r sounds too much like red in packed value formats, gets confusing
typedef double f64;

typedef uintptr_t umm;
typedef intptr_t smm;

typedef wchar_t w16;

#define flag8(type)  u8
#define flag16(type) u16
#define flag32(type) u32
#define flag64(type) u64

#define enum8(type)  u8
#define enum16(type) u16
#define enum32(type) u32
#define enum64(type) u64

typedef u64 sym64; // NOTE: Preprocessor symbol

// NOTE: Stops compiler complaining when casting to GLuint
#define U32FromPointer(Pointer) ((u32)(umm)(Pointer))
#define PointerFromU32(type, Value) (type *)((umm)Value)

// NOTE(chowie): Limit macros
#define F32Max FLT_MAX
#define F32Min -FLT_MAX
#define S32Max INT32_MAX
#define S32Min -INT32_MAX
#define U64Max ((u64) - 1)
#define U32Max ((u32) - 1)
#define U16Max ((u16) - 1)
#define U8Max  ((u8) - 1)

//
// Bits & Alignment
//

// TODO(chowie): Should these always be 64-bit?
// NOTE(chowie): "LL" prevents integral promotion to 32-bits, instead wanting 64-bits
#define Kilobytes(Value) ((Value)*1024LL)
#define Megabytes(Value) (Kilobytes(Value)*1024LL)
#define Gigabytes(Value) (Megabytes(Value)*1024LL)
#define Terabytes(Value) (Gigabytes(Value)*1024LL)

#define Odd(Value) ((Value) & 1)

// RESOURCE(fabien): https://fgiesen.wordpress.com/2016/10/26/rounding-up-to-the-nearest-int-k-mod-n/
// NOTE(chowie): Round to nearest congrument k % Alignment
// TODO(chowie): Use this for memory allocators, which address falls off alignment by specified distance.
#define AlignPow(Value, Alignment, k) ((Value - k + (Alignment - 1)) & ~((Alignment) - 1) + k)
// STUDY(chowie): "(Value-Value)" forces integral promotion to size of Value
#define AlignPow2(Value, Alignment) ((Value + ((Alignment) - 1)) & ~((Value - Value) + (Alignment) - 1))
#define Align4(Value) ((Value + 3) & ~3)
#define Align8(Value) ((Value + 7) & ~7)
#define Align16(Value) ((Value + 15) & ~15)

internal b32
IsPow2(u32 Value)
{
    b32 Result = ((Value & ~(Value - 1)) == Value);
    return(Result);
}

#define Pow2N(Value) (1 << (Value))
#define BitSet(Bit) Pow2N(Bit)
#define BitSet64(Bit) ((1ULL << Bit))

#define FlagSet(A, Flag) (A & Flag)
#define AddFlag(A, Flag) (A |= Flag)
#define ClearFlag(A, Flag) (A &= ~Flag)
#define ToggleFlag(A, Test, Flag) (Test) ? AddFlag(A, Flag) : ClearFlag(A, Flag);
// RESOURCE: ToggleFlag = MaskSet() from https://github.com/gingerBill/gb/blob/master/gb.h

#define FILE_FORMAT_CODE(a, b, c, d) (((u32)(a) << 0) | ((u32)(b) << 8) | ((u32)(c) << 16) | ((u32)(d) << 24))

//
// Math Primitives
//

union v2u
{
    struct
    {
        u32 x, y;
    };
    struct
    {
        u32 Width, Height;
    };
    struct
    {
        u32 a, b; // NOTE(chowie): For making equations
    };
    struct
    {
        u32 Min, Max;
    };
    struct
    {
        u32 Start, End; // NOTE(chowie): For animation
    };
    u32 E[2];
};

union v2u64
{
    struct
    {
        u64 x, y;
    };
    struct
    {
        u64 Width, Height;
    };
    struct
    {
        u64 a, b; // NOTE(chowie): For making equations
    };
    struct
    {
        u64 Min, Max;
    };
    struct
    {
        u64 Start, End; // NOTE(chowie): For animation
    };
    u64 E[2];
};

union v2s
{
    struct
    {
        s32 x, y;
    };
    struct
    {
        s32 u, v;
    };
    struct
    {
        s32 s, t;
    };
    struct
    {
        s32 Min, Max;
    };
    struct
    {
        s32 Width, Height;
    };
    struct
    {
        s32 Start, End; // NOTE(chowie): For animation
    };
    s32 E[2];
};

union v2
{
    struct
    {
        f32 x, y;
    };
    struct
    {
        f32 u, v;
    };
    struct
    {
        f32 s, t;
    };
    struct
    {
        f32 Avg, t;
    };
    struct
    {
        f32 Min, Max;
    };
    struct
    {
        f32 Width, Height;
    };
    struct
    {
        f32 Radius, Height;
    };
    struct
    {
        f32 Sin, Cos;
    };
    f32 E[2];
};

//

union v3u
{
    struct
    {
        u32 x, y, z;
    };
    struct
    {
        u32 r, g, b;
    };
    struct
    {
        v2u xy;
        u32 Ignored0_;
    };
    struct
    {
        u32 Ignored1_;
        v2u yz;
    };
    u32 E[3];
};

union v3s
{
    struct
    {
        s32 x, y, z;
    };
    struct
    {
        s32 r, g, b;
    };
    struct
    {
        s32 u, v, w;
    };
    struct
    {
        s32 s, t, r;
    };
    struct
    {
        v2s xy;
        s32 Ignored0_;
    };
    struct
    {
        s32 Ignored1_;
        v2s yz;
    };
    struct
    {
        v2s uv;
        s32 Ignored2_;
    };
    struct
    {
        s32 Ignored3_;
        v2s vw;
    };
    s32 E[3];
};

union v3
{
    struct
    {
        f32 x, y, z;
    };
    struct
    {
        f32 r, g, b;
    };
    struct
    {
        f32 u, v, w;
    };
    struct
    {
        f32 s, t, r;
    };
    struct
    {
        v2 xy;
        f32 Ignored0_;
    };
    struct
    {
        f32 Ignored1_;
        v2 yz;
    };
    struct
    {
        v2 uv;
        f32 Ignored2_;
    };
    struct
    {
        f32 Ignored3_;
        v2 vw;
    };
    struct
    {
        f32 Pitch, Orbit, Dolly; // STUDY: Orbit = Known as yaw (but yaw isn't used for orbiting)
    };
    struct
    {
        f32 Yaw, Pitch, Roll;
    };
    f32 E[3];
};

//

union v4u
{
    struct
    {
        union
        {
            v3u xyz;
            struct
            {
                u32 x, y, z;
            };
        };

        u32 w;
    };
    struct
    {
        v2u xy;
        u32 Ignored0_;
        u32 Ignored1_;
    };
    struct
    {
        u32 Ignored2_;
        v2u yz;
        u32 Ignored3_;
    };
    struct
    {
        u32 Ignored4_;
        v2u zw;
        u32 Ignored5_;
    };
    u32 E[4];
};

union v4
{
    struct
    {
        union
        {
            v3 xyz;
            struct
            {
                f32 x, y, z;
            };
        };

        f32 w;
    };
    struct
    {
        v2 xy;
        f32 Ignored0_;
        f32 Ignored1_;
    };
    struct
    {
        f32 Ignored2_;
        v2 yz;
        f32 Ignored3_;
    };
    struct
    {
        f32 Ignored4_;
        v2 zw;
        f32 Ignored5_;
    };
    struct
    {
        union
        {
            v3 rgb;
            struct
            {
                f32 r, g, b;
            };
        };

        f32 a;
    };
    struct
    {
        union
        {
            v3 str;
            struct
            {
                f32 s, t, r;
            };
        };

        f32 q;
    };
    struct
    {
        union
        {
            v3 bxyyzzx; // NOTE(chowie): Biv3
            struct
            {
                f32 bxy, byz, bzx;
            };
        };

        f32 s; // NOTE(chowie): Scalar
    };
    f32 E[4];
};

//
// Quaternion / Rotor
//

// RESOURCE(): https://endesga.xyz/?page=rotor
union rotor
{
    struct
    {
        v3 v;
        f32 h; // NOTE: Hangle (uses hyradians/radians)
    };
    struct
    {
        v4 vh;
    };
    f32 E[4];
};

#define Hyradians(Degree) ((Pi32*Degree)/360)

//

union m3x3
{
    struct
    {
        v3 RowA;
        v3 RowB;
        v3 RowC;
    };
    // NOTE(chowie): ROW-MAJOR order - E[Row][Column]
    f32 E[3][3];
};

// IMPORTANT: Read all transformations the "math way", not "graphics
// way"; go right to left.
union m4x4
{
    // NOTE: Row Major E[Row][Col]. OpenGL is Column Major!
    // COULDDO: Replace glLoadMatrixf with glLoadTransposedMatrix
    struct
    {
        v4 RowA;
        v4 RowB;
        v4 RowC;
        v4 RowD;
    };
    f32 E[4][4];
};

// STUDY: CASEY generates both the forward and inverse automatically!
struct m4x4_inv
{
    m4x4 Forward;
    m4x4 Inverse;
};

// NOTE: Common Xform optimisation, often you don't need to work with
// full m4x4 .w (besides perspective xforms)
union m4x3
{
    // NOTE: Row Major E[Row][Col]. OpenGL is Column Major!
    struct
    {
        v3 x;
        v3 y;
        v3 z;
        v3 p;
    };
    struct
    {
        m3x3 mat;
        v3 p;
    };
    f32 E[4][3];
};

introspect(category:"math") union rect2
{
    struct
    {
        v2 Min;
        v2 Max;
    };
    struct
    {
        v2 Min;
        v2 MaxN; // NOTE(chowie): N is negative
    };
    f32 E[4];
};

introspect(category:"math") union rect3
{
    struct
    {
        v3 Min;
        v3 Max;
    };
    struct
    {
        v3 Min;
        v3 MaxN;
    };
    f32 E[9];
};

union rect2i
{
    struct
    {
        v2s Min, Max;
    };
    struct
    {
        v2s Min;
        v2s MaxN; // NOTE(chowie): N is negative
    };
    f32 E[4];
};

//

#define MMSetExpr(Expr) _mm_set_ps(Expr, Expr, Expr, Expr)
#define mmSquare(a) _mm_mul_ps(a, a)
#define M(a, i) ((f32 *)&(a))[i]
#define Mi(a, i) ((u32 *)&(a))[i]

struct v3_4x
{
    union
    {
        __m128 x;
        __m128 r;
    };

    union
    {
        __m128 y;
        __m128 g;
    };

    union
    {
        __m128 z;
        __m128 b;
    };
};

struct v4_4x
{
    union
    {
        __m128 x;
        __m128 r;
    };

    union
    {
        __m128 y;
        __m128 g;
    };

    union
    {
        __m128 z;
        __m128 b;
    };

    union
    {
        __m128 w;
        __m128 a;
    };
};

struct buffer
{
    umm Size;
    u8 *Data;
};
typedef buffer string;
#define CONST_STRING(String) {sizeof(String) - 1, (u8 *)(String)}

//
// Atomics
//

#if COMPILER_MSVC
#define CompletePreviousReadsBeforeFutureReads _ReadBarrier()
#define CompletePreviousWritesBeforeFutureWrites _WriteBarrier()
internal u32
AtomicCompareExchangeU32(u32 volatile *Value, u32 New, u32 Expected)
{
    u32 Result = _InterlockedCompareExchange((long *)Value, New, Expected);
    return(Result);
}

internal u64
AtomicExchangeU64(u64 volatile *Value, u64 New)
{
    u64 Result = _InterlockedExchange64((__int64 *)Value, New);
    return(Result);
}

// NOTE: Could be Atomicincrement, but add has more flexibility
// Linux equivalent "(__sync_fetch_and_add(Value, Addend) + Addend)"
internal u64
AtomicAddU64(u64 volatile *Value, u64 Addend)
{
    // NOTE: Returns the original value _prior_ to adding
    u64 Result = _InterlockedExchangeAdd64((__int64 *)Value, Addend);
    return(Result);
}

internal u32
GetThreadID(void)
{
    u8 *ThreadLocalStorage = (u8 *)__readgsqword(0x30);
    u32 ThreadID = *(u32 *)(ThreadLocalStorage + 0x48);
    return(ThreadID);
}

#elif COMPILER_LLVM
// TODO: Does LLVM has read-specific barriers?
#define CompletePreviousReadsBeforeFutureReads asm volatile("" ::: "memory")
#define CompletePreviousWritesBeforeFutureWrites asm volatile("" ::: "memory")
internal u32
AtomicCompareExchangeU32(u32 volatile *Value, u32 New, u32 Expected)
{
    // NOTE: Internal will be treated as volatile for Value
    u32 Result = __sync_val_compare_and_swap(Value, Expected, New);
    return(Result);
}

internal u64
AtomicExchangeU64(u64 volatile *Value, u64 New)
{
    u64 Result = __sync_lock_test_and_set(Value, New);
    return(Result);
}

internal u64
AtomicAddU64(u64 volatile *Value, u64 Addend)
{
    // NOTE: Returns the original value _prior_ to adding
    u64 Result = __sync_fetch_and_add(Value, Addend);
    return(Result);
}

internal u32
GetThreadID(void)
{
    u32 ThreadID;

    // NOTE: GNU Source -> Dest
#if defined(__APPLE__) && defined(__x86_64__)
    asm("mov %%gs:0x00,%0" : "=r"(ThreadID));
#elif defined(__i386__)
    asm("mov %%gs:0x08,%0" : "=r"(ThreadID));
#elif defined(__x86_64__)
    asm("mov %%fs:0x10,%0" : "=r"(ThreadID));
#else
#error Unsupported architecture
#endif

    return(ThreadID);
}
#else
// COULDDO: Other compilers/Platforms?
#endif
    
// NOTE(chowie): We're just using U64 because that's what we have;
// could always do U32
// STUDY: CASEY has never tried padding the struct based on the cache
// lines for the MESI protocol; but would be hard to measure
struct ticket_mutex
{
    u64 volatile Ticket;
    u64 volatile Serving;
};

//
// Data Structures
//

// NOTE: Inserts at head-end
#define DLIST_INSERT(Sentinel, Element)         \
    (Element)->Next = (Sentinel)->Next;         \
    (Element)->Prev = (Sentinel);               \
    (Element)->Next->Prev = (Element);          \
    (Element)->Prev->Next = (Element);          \

#define DLIST_INSERT_AS_LAST(Sentinel, Element) \
    (Element)->Next = (Sentinel);               \
    (Element)->Prev = (Sentinel)->Prev;         \
    (Element)->Next->Prev = (Element);          \
    (Element)->Prev->Next = (Element);          \

#define DLIST_INIT(Sentinel)                    \
    (Sentinel)->Next = (Sentinel);              \
    (Sentinel)->Prev = (Sentinel);              \

// NOTE: Dequeuing a free list
#define FREELIST_ALLOCATE(Result, FreeListPointer, AllocationCode)      \
    (Result) = (FreeListPointer);                                       \
    if(Result) {FreeListPointer = (Result)->NextFree;} else {Result = AllocationCode;}

#define FREELIST_DEALLOCATE(Pointer, FreeListPointer)                   \
    if(Pointer) {(Pointer)->NextFree = (FreeListPointer); (FreeListPointer) = (Pointer);}

#ifdef __cplusplus
CExternEnd
#endif

#define RUINENGLASS_TYPES_H
#endif
