#if !defined(RUINENGLASS_MATH_H)
/* ========================================================================
   $File: $
   $Date: $
   $Revision: $
   $Creator: Michael Chow $
   $Notice: $
   ======================================================================== */

#define QUADRATIC(a) ((a)*(a))
#define CUBIC(a) ((a)*(a)*(a))
#define QUARTIC(a) ((a)*(a)*(a)*(a))
#define QUINTIC(a) ((a)*(a)*(a)*(a)*(a))
#define Epsilon32 0.0001f

//
// Casts
//

internal v2
V2i(s32 X, s32 Y)
{
    v2 Result = {(f32)X, (f32)Y};
    return(Result);
}

internal v2
V2i(v2s Value)
{
    v2 Result = {(f32)Value.x, (f32)Value.y};
    return(Result);
}

internal v2
V2i(u32 X, u32 Y)
{
    v2 Result = {(f32)X, (f32)Y};
    return(Result);
}

internal v2s
V2S(s32 X, s32 Y)
{
    v2s Result = {X, Y};
    return(Result);
}

internal v2s
V2S(s32 Value)
{
    v2s Result = {Value, Value};
    return(Result);
}

internal v2u
V2U(u32 X, u32 Y)
{
    v2u Result = {X, Y};
    return(Result);
}

internal v2u
V2U(u32 Value)
{
    v2u Result = {Value, Value};
    return(Result);
}

internal v2
V2(f32 Value)
{
    v2 Result = {Value, Value};
    return(Result);
}

internal v2
V2(f32 X, f32 Y)
{
    v2 Result = {X, Y};
    return(Result);
}

internal v3s
V3S(s32 X, s32 Y, s32 Z)
{
    v3s Result = {X, Y, Z};
    return(Result);
}

internal v3
V3i(v3s Value)
{
    v3 Result = {(f32)Value.x, (f32)Value.y, (f32)Value.z};
    return(Result);
}

internal v3s
V3S(v2s XY, s32 Z)
{
    v3s Result = {XY.x, XY.y, Z};
    return(Result);
}

internal v3
V3(f32 X, f32 Y, f32 Z)
{
    v3 Result = {X, Y, Z};
    return(Result);
}

internal v3
V3(f32 Value)
{
    v3 Result = {Value, Value, Value};
    return(Result);
}

internal v3
V3(v2 XY, f32 Z)
{
    v3 Result = {XY.x, XY.y, Z};
    return(Result);
}

internal v4
V4(f32 X, f32 Y, f32 Z, f32 W)
{
    v4 Result = {X, Y, Z, W};
    return(Result);
}

internal v4
V4(v3 XYZ, f32 W)
{
    v4 Result = {XYZ, W};
    return(Result);
}

internal v3u
V3U(u32 Value)
{
    v3u Result = {Value, Value, Value};
    return(Result);
}

internal v3u
V3U(u32 X, u32 Y, u32 Z)
{
    v3u Result = {X, Y, Z};
    return(Result);
}

internal v4u
V4U(u32 Value)
{
    v4u Result = {Value, Value, Value, Value};
    return(Result);
}

internal v4u
V4U(u32 X, u32 Y, u32 Z, u32 W)
{
    v4u Result = {X, Y, Z, W};
    return(Result);
}

internal m4x3
M4x3(v3 X, v3 Y, v3 Z, v3 P)
{
    m4x3 Result =
    {
        X,
        Y,
        Z,
        P,
    };

    return(Result);
}

internal m3x3
M3x3(v3 X, v3 Y, v3 Z)
{
    m3x3 Result =
    {
        X,
        Y,
        Z,
    };

    return(Result);
}

//
// Scalar Ops
//

// NOTE: Squaring functions are nice since it might be a whole expression
internal f32
Sqr(f32 A)
{
    f32 Result = QUADRATIC(A);
    return(Result);
}

internal v3
Sqr(v3 A)
{
    v3 Result = V3(QUADRATIC(A.r), QUADRATIC(A.g), QUADRATIC(A.b));
    return(Result);
}

internal f32
Cube(f32 A)
{
    f32 Result = CUBIC(A);
    return(Result);
}

internal v3
Cube(v3 A)
{
    v3 Result = V3(CUBIC(A.r), CUBIC(A.g), CUBIC(A.b));
    return(Result);
}

internal v3
Sqrt(v3 A)
{
    v3 Result =
    {
        Sqrt(A.x),
        Sqrt(A.y),
        Sqrt(A.z),
    };

    return(Result);
}

// NOTE: Parabolas 0.5f, can be used with lerp!
internal f32
Sin01(f32 t)
{
    f32 Result = Sin(Pi32*t);
    return(Result);
}

// NOTE: As 0 -> 1, at 0.5f to be at 1.
internal f32
Triangle01(f32 t)
{
    f32 Result = 2.0f*t;
    if(Result > 1.0f)
    {
        Result = 2.0f - Result;
    }

    return(Result);
}

internal f32
Clamp(f32 Min, f32 Value, f32 Max)
{
    f32 Result = Value;

    if(Result < Min)
    {
        Result = Min;
    }
    else if(Result > Max)
    {
        Result = Max;
    }

    return(Result);
}

internal f32
Clamp01(f32 Value)
{
    f32 Result = Clamp(0.0f, Value, 1.0f);
    return(Result);
}

// NOTE: Like a barycentricafier
internal f32
Clamp01MapToRange(f32 Min, f32 t, f32 Max)
{
    f32 Result = 0.0f;
    f32 Range = Max - Min;
    if(Range != 0.0f)
    {
        // NOTE: Normalise; t bases around min, produce between 0 to
        // range, divide by range changes to 0 - 1
        Result = Clamp01((t - Min) / Range);
    }

    return(Result);
}

internal f32
ClampAboveZero(f32 Value)
{
    f32 Result = (Value < 0) ? 0.0f : Value;
    return(Result);
}

// NOTE: One of the dimensions of GetBarycentric could be collapsed,
// where there is no size, that would produce a nonsense value
// NOTE: SafeRatios are for cases where you are less concerned about
// performance and more concerned about robustness
internal f32
SafeRatioN(f32 Numerator, f32 Divisor, f32 N)
{
    f32 Result = N;
    if(Divisor != 0.0f)
    {
        Result = Numerator / Divisor;
    }

    return(Result);
}

internal f32
SafeRatio0(f32 Numerator, f32 Divisor)
{
    f32 Result = SafeRatioN(Numerator, Divisor, 0.0f);
    return(Result);
}

// NOTE: Handles divide by 0
internal f32
SafeRatio1(f32 Numerator, f32 Divisor)
{
    f32 Result = SafeRatioN(Numerator, Divisor, 1.0f);
    return(Result);
}

internal f64
SafeRatioN(f64 Numerator, f64 Divisor, f64 N)
{
    f64 Result = N;
    if(Divisor != 0.0f)
    {
        Result = Numerator / Divisor;
    }

    return(Result);
}

internal f64
SafeRatio0(f64 Numerator, f64 Divisor)
{
    f64 Result = SafeRatioN(Numerator, Divisor, 0.0);
    return(Result);
}

//
// v2 ops
//

internal v2
operator*(f32 A, v2 B)
{
    v2 Result = {A*B.x, A*B.y};
    return(Result);
}

// NOTE: Now can do 5*Vector or Vector*5
internal v2
operator*(v2 B, f32 A)
{
    v2 Result = A*B;
    return(Result);
}

// NOTE: Hadamard
internal v2
operator*(v2 A, v2 B)
{
    v2 Result = {A.x*B.x, A.y*B.y};
    return(Result);
}

internal v2 &
operator*=(v2 &B, f32 A)
{
    B = A*B;
    return(B);
}

internal v2
operator/(v2 B, f32 A)
{
    v2 Result = (1.0f/A)*B;
    return(Result);
}

internal v2
operator/(f32 B, v2 A)
{
    v2 Result = {B/A.x, B/A.y};
    return(Result);
}

internal v2
operator/(v2 A, v2 B)
{
    v2 Result = {A.x/B.x, A.y/B.y};
    return(Result);
}

internal v2 &
operator/=(v2 &B, f32 A)
{
    B = B/A;
    return(B);
}

internal v2
operator-(v2 A)
{
    v2 Result = {-A.x, -A.y};
    return(Result);
}

internal v2
operator+(v2 A, v2 B)
{
    v2 Result = {A.x + B.x, A.y + B.y};
    return(Result);
}

internal v2 &
operator+=(v2 &A, v2 B)
{
    A = A + B;
    return(A);
}

internal v2
operator-(v2 A, v2 B)
{
    v2 Result = {A.x - B.x, A.y - B.y};
    return(Result);
}

internal v2 &
operator-=(v2 &A, v2 B)
{
    A = A - B;
    return(A);
}

//
//

internal v2
Sqrt(v2 A)
{
    v2 Result =
    {
        Sqrt(A.x),
        Sqrt(A.y),
    };

    return(Result);
}

internal v2
Perp(v2 A)
{
    v2 Result = {-A.y, A.x};
    return(Result);
}

internal f32
Dot(v2 A, v2 B)
{
    f32 Result = SumOfProducts(A.x, B.x, A.y, B.y);
    return(Result);
}

internal f32
LengthSq(v2 A)
{
    f32 Result = Dot(A, A);
    return(Result);
}

// NOTE: Although sqrt is undefined negative numbers. LengthSq makes
// it so that it cannot produce a negative number Negative*Negative
// will get a positive
internal f32
Length(v2 A)
{
    f32 Result = Sqrt(LengthSq(A));
    return(Result);
}

internal v2
Clamp01(v2 Value)
{
    v2 Result = {Clamp01(Value.x), Clamp01(Value.y)};
    return(Result);
}

// NOTE: For radial
internal v2
Arm2(f32 Angle)
{
    v2 Result = {Cos(Angle), Sin(Angle)};
    return(Result);
}

internal b32
HasArea(v2 A)
{
    b32 Result = ((A.x == 0) && (A.y == 0));
    return(Result);
}

internal v2
Clamp01MapToRange(f32 A, v2 Value, f32 B)
{
    v2 Result = {Clamp01MapToRange(A, Value.x, B), Clamp01MapToRange(A, Value.y, B)};
    return(Result);
}

internal v2
Clamp01MapToRange(v2 A, v2 Value, v2 B)
{
    v2 Result = {Clamp01MapToRange(A.x, Value.x, B.x), Clamp01MapToRange(A.y, Value.y, B.y)};
    return(Result);
}

//
// v3 ops
//

internal v3
operator*(f32 A, v3 B)
{
    // NOTE: Wrote the two below in terms as the single multiplier
    v3 Result = {A*B.x, A*B.y, A*B.z};
    return(Result);
}

internal v3
operator*(v3 B, f32 A)
{
    v3 Result = A*B;
    return(Result);
}

internal v3
operator*(v3 A, v3 B)
{
    v3 Result = {A.x*B.x, A.y*B.y, A.z*B.z};
    return(Result);
}

internal v3 &
operator*=(v3 &B, f32 A)
{
    B = A * B;
    return(B);
}

internal v3
operator/(v3 B, f32 A)
{
    v3 Result = (1.0f/A)*B;
    return(Result);
}

internal v3
operator/(f32 B, v3 A)
{
    v3 Result = {B / A.x, B / A.y, B / A.z};
    return(Result);
}

internal v3
operator/(v3 A, v3 B)
{
    v3 Result = {A.x/B.x, A.y/B.y, A.z/B.z};
    return(Result);
}

internal v3 &
operator/=(v3 &B, f32 A)
{
    B = B / A;
    return(B);
}

internal v3
operator+(v3 A, v3 B)
{
    v3 Result = {A.x + B.x, A.y + B.y, A.z + B.z};
    return(Result);
}

internal v3 &
operator+=(v3 &A, v3 B)
{
    A = A + B;
    return(A);
}

internal v3
operator-(v3 A)
{
    v3 Result = {-A.x, -A.y, -A.z};
    return(Result);
}

internal v3
operator-(v3 A, v3 B)
{
    v3 Result = {A.x - B.x, A.y - B.y, A.z - B.z};
    return(Result);
}

internal v3 &
operator-=(v3 &A, v3 B)
{
    A = A - B;
    return(A);
}

internal f32
Dot(v3 A, v3 B)
{
    f32 Result = A.x*B.x + A.y*B.y + A.z*B.z;
    return(Result);
}

internal v3
Cross(v3 A, v3 B)
{
    v3 Result =
    {
        DifferenceOfProducts(A.y, B.z, A.z, B.y), // A.y*B.z - A.z*B.y,
        DifferenceOfProducts(A.z, B.x, A.x, B.z), // A.z*B.x - A.x*B.z,
        DifferenceOfProducts(A.x, B.y, A.y, B.x), // A.x*B.y - A.y*B.x,
    };

    return(Result);
}

internal f32
LengthSq(v3 A)
{
    f32 Result = Dot(A, A);
    return(Result);
}

internal f32
Length(v3 A)
{
    // NOTE: Although sqroot is undefined negative numbers
    // LengthSq makes it so that it cannot produce a negative number
    // Negative*Negative will get a positive 
    f32 Result = Sqrt(LengthSq(A));
    return(Result);
}

// RESOURCE(): https://lisyarus.github.io/blog/posts/its-ok-to-compare-floating-points-for-equality.html
// NOTE(chowie): Use this when you want to treat FP-precision
// carefully, instead of a length + threshold/epsilon
internal f32
LengthPrecise(v3 A)
{
    f32 Result = 0;

    f32 M = Max3(Abs(A.x), Abs(A.y), Abs(A.z));
    if(M == 0.f)
    {
        Result = 0.f;
    }
    else
    {
        v3 u = A / M;
        Result = M*Sqrt(LengthSq(u));
    }

    return(Result);
}

internal v3
Normalise(v3 A)
{
    v3 Result = A*(1.0f / Length(A));
    return(Result);
}

// STUDY: E.g. asks if moving in this direction is roughly the same
// direction as the head, Cos0. This will be scaled by the distance;
// it would get higher as it gets further, but we would like the
// opposite. 1 if directly pointed in the same direction, -1 if
// opposite. 0 if perp.
// NOTE: Automatic epsilon check, becomes a zero vector. Another
// example is NOU (Unit) returns a unit vector. For Inner Product
// NOTE: Use this if you don't know how long the line could be, and if
// degerate!
internal v3
NOZ(v3 A)
{
    v3 Result = {};

    f32 LenSq = LengthSq(A);
    if(LenSq > Sqr(0.001f))
    {
        Result = A*InvSqrt(LenSq);
    }

    return(Result);
}

// NOTE(chowie): Normalise _or_ Unit Vector.
// TODO(chowie): Piecewise multiplication/hadamard for scaling?
internal v3
NOU(v3 A)
{
    v3 Result = V3(1, 1, 1);

    f32 LenSq = LengthSq(A);
    if(Abs(LenSq - 1.0f) > Sqr(Epsilon32))
    {
        Result = A*InvSqrt(LenSq);
    }

    return(Result);
}

internal v3
Floor(v3 Value)
{
    v3 Result = {Floor(Value.x), Floor(Value.y), Floor(Value.z)};
    return(Result);
}

internal v3
Round(v3 Value)
{
    v3 Result = {Round(Value.x), Round(Value.y), Round(Value.z)};
    return(Result);
}

internal v3
Clamp01(v3 Value)
{
    v3 Result = {Clamp01(Value.x), Clamp01(Value.y), Clamp01(Value.z)};
    return(Result);
}

// COULDDO(chowie): For stepping in a grid via a ray intersection test
// NOTE(chowie): Outputs 1 +tive, -1 -tive
internal v3
SignOfDir(v3 A)
{
    v3 Result = {SignOf(A.x), SignOf(A.y), SignOf(A.z)};
    return(Result);
}

// RESOURCE(ken whatmough): https://math.stackexchange.com/questions/137362/how-to-find-perpendicular-vector-to-another-vector/4112622#4112622
// RESOURCE(sam): https://web.archive.org/web/20210725181210/https://lolengine.net/blog/2013/9
// NOTE(whatmough): Sqrt free, trig free, abs free, branchless!
// "This solution has the added bonus that the magnitude of the result
// is within a factor of Sqrt(2) of the magnitude of the input."
// TODO(chowie): Replace with proper copysign in instrinsics.h
internal v3
Perp(v3 A)
{
    v3 Result =
    {
        (f32)copysign(A.z, A.x),
        (f32)copysign(A.z, A.y),
        -(f32)copysign(A.x, A.z) - (f32)copysign(A.y, A.z),
    };

    return(Result);
}

// RESOURCE(gaul): https://web.archive.org/web/20200414122444/https://www.randygaul.net/2014/11/
// RESOURCE(gaul): https://www.reddit.com/r/gamedev/comments/2ljvlz/collection_of_numerically_robust_parallel_vectors/
// TODO(chowie): Double Check this!
internal b32
IsPerp(v3 A, v3 B, f32 Epsilon = Epsilon32)
{
    b32 Result = false;
    if(Abs(Dot(A, B)) < Epsilon)
    {
        Result = true;
    }

    return(Result);
}

// TODO(chowie): Double Check this!
// NOTE(chowie): Pros; No non-linearity issues, fast with 2
// sqrts. Cons; Epsilons with v3 of wildly different components, bias
// to scale to the shorter or longer version - shorter?
internal b32
IsParallel(v3 A, v3 B, f32 Epsilon = Epsilon32)
{
    A = Normalise(A);
    B = Normalise(B);
    b32 Result = ((1.0f - Abs(Dot(A, B))) < Epsilon);

    return(Result);
}

// STUDY(chowie): For determinate of a 3x3 matrix, test if
// transformation has been flipped. 0 means coplanar (lies in same 2D
// plane). Convex hull checks if points is in front or behind a face
internal f32
TripleScalar(v3 A, v3 B, v3 C)
{
    f32 Result = Dot(Cross(A, B), C);
    return(Result);
}

struct get_basis_result
{
    v3 BasisB;
    v3 BasisC;
};
// RESOURCE: https://box2d.org/posts/2014/02/computing-a-basis/
// RESOURCE: https://web.archive.org/web/20190120215637/http://www.randygaul.net/2015/10/27/compute-basis-with-simd/
// TODO(chowie): Find out if this can be a replacement for entities? If so, SIMD this?
internal get_basis_result
GetBasis(v3 A, v3 B, v3 C)
{
    get_basis_result Result = {};

    // NOTE(): Suppose vector a has all equal components and is a unit vector:
    // a = (s, s, s)
    // Then 3*s*s = 1, s = sqrt(1/3) = 0.57735. This means that at
    // least one component of a unit vector must be greater or equal
    // to 0.57735.
#define SqrtThird 0.57735f
    if(Abs(A.x) >= SqrtThird)
    {
        B = V3(A.y, -A.x, 0.0f);
    }
    else
    {
        B = V3(0.0f, A.z, -A.y);
    }

    Result.BasisB = Normalise(B);
    Result.BasisC = Cross(A, B);

    return(Result);
}

// RESOURCE(inigo quilez): https://iquilezles.org/articles/dontflip/
// TODO(chowie): Use for collision sliding on walls and collision bounces
internal v3
Reflect(v3 A, v3 B)
{
    f32 Coeff = Dot(A, B);
    v3 Result = (Coeff > 0.0f) ? A : (A - 2.0f*B*Coeff);
    return(Result);
}

// NOTE(chowie): Snaps to the half-plane
internal v3
Clip(v3 A, v3 B)
{
    f32 Coeff = Dot(A, B);
    v3 Result = (Coeff > 0.0f) ? A :
        ((A - B*Coeff)*InvSqrt(1.0f - Sqr(Coeff) / Dot(A, A)));
    return(Result);
}

// NOTE(chowie): Doesn't preserve length, must normalise after clipping
internal v3
ClipNoLength(v3 A, v3 B)
{
    f32 Coeff = Dot(A, B);
    v3 Result = (Coeff > 0.0f) ? A : (A - B*Coeff);
    return(Result);
}

// RESOURCE(): https://iquilezles.org/articles/trianglearea/
// RESOURCE(): https://www.johndcook.com/blog/2020/02/27/numerical-heron/
// RESOURCE(): https://www.johndcook.com/blog/2016/08/23/area-of-a-triangle-and-its-projections/
// NOTE(chowie): For sampling and normals!
internal v3
TriangleArea(v3 A, v3 B)
{
    v3 Result = Sqrt(Cross(A, B));
    return(Result);
}

internal f32
TriangleAreaHeronInternal(v3 Value)
{
    f32 A = Sqr(Value.x);
    f32 B = Sqr(Value.y);
    f32 C = Sqr(Value.z);

    f32 Result = Sqrt((2*A*B + 2*B*C + 2*C*A - Sqr(A) - Sqr(B) - Sqr(C))/16);
    return(Result);
}

// TODO(chowie): Double check this is correct
internal v3
TriangleAreaHeron(v3 A, v3 B, v3 C)
{
    v3 Result =
    {
        TriangleAreaHeronInternal(V3(A.x, B.x, C.x)),
        TriangleAreaHeronInternal(V3(A.y, B.y, C.y)),
        TriangleAreaHeronInternal(V3(A.z, B.z, C.z)),
    };

    return(Result);
}

internal m3x3
m3x3Identity(void)
{
    m3x3 Result =
    {
        {{1, 0, 0},
         {0, 1, 0},
         {0, 0, 1}}
    };

    return(Result);
}

//
//
//

internal v3s
operator+(v3s A, v3s B)
{
    v3s Result = {A.x + B.x, A.y + B.y, A.z + B.z};
    return(Result);
}

internal v3s &
operator+=(v3s &A, v3s B)
{
    A = A + B;
    return(A);
}

internal v3s
operator-(v3s A)
{
    v3s Result = {-A.x, -A.y, -A.z};
    return(Result);
}

internal v3s
operator-(v3s A, v3s B)
{
    v3s Result = {A.x - B.x, A.y - B.y, A.z - B.z};
    return(Result);
}

internal v3s &
operator-=(v3s &A, v3s B)
{
    A = A - B;
    return(A);
}

//
// NOTE: v4 operations
//

internal v4
operator*(f32 A, v4 B)
{
    // NOTE: Wrote the two below in terms as the single multiplier
    v4 Result;

    Result.x = A*B.x;
    Result.y = A*B.y;
    Result.z = A*B.z;
    Result.w = A*B.w;

    return(Result);
}

internal v4
operator*(v4 B, f32 A)
{
    // NOTE: Now can do 5*Vector or Vector*5
    v4 Result = A*B;

    return(Result);
}

internal v4 &
operator*=(v4 &B, f32 A)
{
    // NOTE: Calls operator*
    B = A * B;

    return(B);
}

internal v4
operator-(v4 A)
{
    // NOTE: B = -A
    v4 Result;

    Result.x = -A.x;
    Result.y = -A.y;
    Result.z = -A.z;
    Result.w = -A.w;

    return(Result);
}

internal v4
operator+(v4 A, v4 B)
{
    // NOTE: A + B
    v4 Result;

    Result.x = A.x + B.x;
    Result.y = A.y + B.y;
    Result.z = A.z + B.z;
    Result.w = A.w + B.w;

    return(Result);
}

internal v4 &
operator+=(v4 &A, v4 B)
{
    A = A + B;
    // NOTE: Calls the + operator on yourself

    return(A);
}

internal v4
operator-(v4 A, v4 B)
{
    // NOTE: A - B
    v4 Result;

    Result.x = A.x - B.x;
    Result.y = A.y - B.y;
    Result.z = A.z - B.z;
    Result.w = A.w - B.w;

    return(Result);
}

internal v4 &
operator-=(v4 &A, v4 B)
{
    A = A - B; // NOTE: Calls the + operator on yourself
    return(A);
}

// NOTE: Difference between hadamard and inner product is that the terms are not summed
internal v4
Hadamard(v4 A, v4 B)
{
    v4 Result = {A.x*B.x, A.y*B.y, A.z*B.z, A.w*B.w};
    return(Result);
}

internal f32
Dot(v4 A, v4 B)
{
    f32 Result = A.x*B.x + A.y*B.y + A.z*B.z + A.w*B.w;
    return(Result);
}

internal f32
LengthSq(v4 A)
{
    f32 Result = Dot(A, A);
    return(Result);
}

internal f32
Length(v4 A)
{
    // NOTE: Although sqroot is undefined negative numbers
    // LengthSq makes it so that it cannot produce a negative number
    // Negative*Negative will get a positive 
    f32 Result = Sqrt(LengthSq(A));
    return(Result);
}

internal v4
Clamp01(v4 Value)
{
    v4 Result;

    Result.x = Clamp01(Value.x);
    Result.y = Clamp01(Value.y);
    Result.z = Clamp01(Value.z);
    Result.w = Clamp01(Value.w);

    return(Result);
}

// RESOURCE(owl): https://fastcpp.blogspot.com/2012/02/calculating-length-of-3d-vector-using.html
internal v4
Normalise(v4 A)
{
    f32 LenSq = LengthSq(A);
    v4 Result = A*InvSqrt(LenSq);
    return(Result);
}

//
// NOTE: Rect2
//

internal rect2
InvertedInfinityRect2(void)
{
    rect2 Result = {V2(F32Max), V2(-F32Max)};
    return(Result);
}

// RESOURCE(fabian): https://fgiesen.wordpress.com/2013/01/14/min-max-under-negation-and-an-aabb-trick/
internal rect2
Union(rect2 A, rect2 B)
{
    A.MaxN = V2(-A.MaxN.x, -A.MaxN.y);
    B.MaxN = V2(-B.MaxN.x, -B.MaxN.y);

    rect2 Result = {};
    foreach(s32, Corner, Result.E)
    {
        Result.E[Corner] = Min(A.E[Corner], B.E[Corner]);
    }

    Result.MaxN = V2(-Result.MaxN.x, -Result.MaxN.y);
    return(Result);
}

internal rect2
Intersect(rect2 A, rect2 B)
{
    A.MaxN = V2(-A.MaxN.x, -A.MaxN.y);
    B.MaxN = V2(-B.MaxN.x, -B.MaxN.y);

    rect2 Result = {};
    foreach(s32, Corner, Result.E)
    {
        Result.E[Corner] = Max(A.E[Corner], B.E[Corner]);
    }

    Result.MaxN = V2(-Result.MaxN.x, -Result.MaxN.y);
    return(Result);
}

internal v2
GetMinCorner(rect2 Rect)
{
    v2 Result = Rect.Min;
    return(Result);
}

internal v2
GetMaxCorner(rect2 Rect)
{
    v2 Result = Rect.Max;
    return(Result);
}

internal v2
GetDim(rect2 Rect)
{
    v2 Result = Rect.Max - Rect.Min;
    return(Result);
}

internal v2
GetCenter(rect2 Rect)
{
    v2 Result = 0.5f*(Rect.Min + Rect.Max);
    return(Result);
}

internal rect2
RectMinMax(v2 Min, v2 Max)
{
    rect2 Result;

    Result.Min = Min;
    Result.Max = Max;

    return(Result);
}

internal rect2
RectMinDim(v2 Min, v2 Dim)
{
    // NOTE: Min is for the corner
    rect2 Result;

    Result.Min = Min;
    Result.Max = Min + Dim;

    return(Result);
}

internal rect2
AddHalfDiameterTo(v2 Center, v2 HalfDim)
{
    // NOTE: Dim stores like half width and half height
    rect2 Result;

    Result.Min = Center - HalfDim;
    Result.Max = Center + HalfDim;

    return(Result);
}

// NOTE: Minkowski Sum
internal rect2
AddRadiusTo(rect2 A, v2 Radius)
{
    rect2 Result;

    Result.Min = A.Min - Radius;
    Result.Max = A.Max + Radius;

    return(Result);
}

internal rect2
Offset(rect2 A, v2 Offset)
{
    rect2 Result;

    Result.Min = A.Min + Offset;
    Result.Max = A.Max + Offset;

    return(Result);
}

internal rect2
AddDiameterTo(v2 Center, v2 Dim)
{
    rect2 Result = AddHalfDiameterTo(Center, 0.5f*Dim);

    return(Result);
}

// STUDY: More like "PointInRectangle"
internal b32
IsInRectangle(rect2 Rectangle, v2 Test)
{
    b32 Result = ((Test.x >= Rectangle.Min.x) &&
                   (Test.y >= Rectangle.Min.y) &&
                   (Test.x < Rectangle.Max.x) &&
                   (Test.y < Rectangle.Max.y));

    return(Result);
}

// STUDY: Inverval inclusion, 1D rect if point in between two bounds
internal b32
IsInRange(f32 Min, f32 Value, f32 Max)
{
    b32 Result = ((Min <= Value) &&
                   (Value <= Max));
    return(Result);
}

internal b32
RectanglesIntersect(rect2 A, rect2 B)
{
    b32 Result = !((B.Max.x <= A.Min.x) ||
                   (B.Min.x >= A.Max.x) ||
                   (B.Max.y <= A.Min.y) ||
                   (B.Min.y >= A.Max.y));
    return(Result);
}

internal v2
GetBarycentric(rect2 A, v2 P)
{
    v2 Result;
    Result.x = SafeRatio0(P.x - A.Min.x, A.Max.x - A.Min.x);
    Result.y = SafeRatio0(P.y - A.Min.y, A.Max.y - A.Min.y);

    return(Result);
}

internal f32
GetArea(rect2 A)
{
    v2 Dim = GetDim(A);
    f32 Result = Dim.x*Dim.y;
    return(Result);
}

//
// NOTE: Rect3
//

// RESOURCE(): https://zeux.io/2010/10/17/aabb-from-obb-with-component-wise-abs/
// TODO(chowie): Support OBB?
// RESOURCE(): https://ktstephano.github.io/rendering/stratusgfx/aabbs
// RESOURCE(): https://ktstephano.github.io/rendering/stratusgfx/lod
// TODO(chowie): View fustrum culling? Need to take into account how
// much as the AABB takes up in screen space. Refer to how HmH sorting
// passing the screen space.
// TODO(chowie): 3D AABB collision detection?
internal rect3
Union(rect3 A, rect3 B)
{
    A.MaxN = V3(-A.MaxN.x, -A.MaxN.y, -A.MaxN.z);
    B.MaxN = V3(-B.MaxN.x, -B.MaxN.y, -B.MaxN.z);

    rect3 Result = {};
    foreach(s32, Corner, Result.E)
    {
        Result.E[Corner] = Min(A.E[Corner], B.E[Corner]);
    }

    Result.MaxN = V3(-Result.MaxN.x, -Result.MaxN.y, -Result.MaxN.z);
    return(Result);
}

internal rect3
Intersect(rect3 A, rect3 B)
{
    A.MaxN = V3(-A.MaxN.x, -A.MaxN.y, -A.MaxN.z);
    B.MaxN = V3(-B.MaxN.x, -B.MaxN.y, -B.MaxN.z);

    rect3 Result = {};
    foreach(s32, Corner, Result.E)
    {
        Result.E[Corner] = Max(A.E[Corner], B.E[Corner]);
    }

    Result.MaxN = V3(-Result.MaxN.x, -Result.MaxN.y, -Result.MaxN.z);
    return(Result);
}

internal v3
GetMinCorner(rect3 Rect)
{
    v3 Result = Rect.Min;
    return(Result);
}

internal v3
GetMaxCorner(rect3 Rect)
{
    v3 Result = Rect.Max;
    return(Result);
}

internal v3
GetDim(rect3 Rect)
{
    v3 Result = Rect.Max - Rect.Min;
    return(Result);
}

internal v3
GetCenter(rect3 Rect)
{
    v3 Result = 0.5f*(Rect.Min + Rect.Max);
    return(Result);
}

internal rect3
RectMinMax(v3 Min, v3 Max)
{
    rect3 Result;

    Result.Min = Min;
    Result.Max = Max;

    return(Result);
}

internal rect3
RectMinDim(v3 Min, v3 Dim)
{
    // NOTE: Min is for the corner
    rect3 Result;

    Result.Min = Min;
    Result.Max = Min + Dim;

    return(Result);
}

internal rect3
AddHalfDiameterTo(v3 Center, v3 HalfDim)
{
    // NOTE: Dim stores like half width and half height
    rect3 Result;

    Result.Min = Center - HalfDim;
    Result.Max = Center + HalfDim;

    return(Result);
}

internal rect3
AddRadiusTo(rect3 A, v3 Radius)
{
    rect3 Result;

    Result.Min = A.Min - Radius;
    Result.Max = A.Max + Radius;

    return(Result);
}

internal rect3
Offset(rect3 A, v3 Offset)
{
    rect3 Result;

    Result.Min = A.Min + Offset;
    Result.Max = A.Max + Offset;

    return(Result);
}

internal rect3
AddDiameterTo(v3 Center, v3 Dim)
{
    rect3 Result = AddHalfDiameterTo(Center, 0.5f*Dim);

    return(Result);
}

internal b32
IsInRectangle(rect3 Rectangle, v3 Test)
{
    b32 Result = ((Test.x >= Rectangle.Min.x) &&
                     (Test.y >= Rectangle.Min.y) &&
                     (Test.z >= Rectangle.Min.z) &&
                     (Test.x < Rectangle.Max.x) &&
                     (Test.y < Rectangle.Max.y) &&
                     (Test.z < Rectangle.Max.z));
    // NOTE: I had done a mistake, (Test.y < Rectangle.Max.z));
    // As a result, bitmaps were fading in and out of view based on
    // the player's position. The collision still functioned.

    return(Result);
}

internal b32
RectanglesIntersect(rect3 A, rect3 B)
{
    b32 Result = !((B.Max.x <= A.Min.x) ||
                      (B.Min.x >= A.Max.x) ||
                      (B.Max.y <= A.Min.y) ||
                      (B.Min.y >= A.Max.y) ||
                      (B.Max.z <= A.Min.z) ||
                      (B.Min.z >= A.Max.z));

    return(Result);
}

internal v3
GetBarycentric(rect3 A, v3 P)
{
    v3 Result;

    Result.x = SafeRatio0(P.x - A.Min.x, A.Max.x - A.Min.x);
    Result.y = SafeRatio0(P.y - A.Min.y, A.Max.y - A.Min.y);
    Result.z = SafeRatio0(P.z - A.Min.z, A.Max.z - A.Min.z);

    return(Result);
}

internal rect2
ToRectangleXY(rect3 A)
{
    rect2 Result;

    Result.Min = A.Min.xy;
    Result.Max = A.Max.xy;

    return(Result);
}

//
//
//

internal v2u
operator+(v2u A, v2u B)
{
    v2u Result = {A.x + B.x, A.y + B.y};
    return(Result);
}
internal v2u
operator*(u32 A, v2u B)
{
    v2u Result = {A*B.x, A*B.y};
    return(Result);
}

internal v2u
operator*(v2u B, u32 A)
{
    v2u Result = A*B;
    return(Result);
}

internal v2u
operator*(v2u A, v2u B)
{
    v2u Result = {A.x*B.x, A.y*B.y};
    return(Result);
}

internal v2u
operator-(v2u A, v2u B)
{
    v2u Result = {A.x - B.x, A.y - B.y};
    return(Result);
}

internal v2u &
operator+=(v2u &A, v2u B)
{
    A = A + B;
    return(A);
}

internal v2u &
operator-=(v2u &A, v2u B)
{
    A = A - B;
    return(A);
}

//
//
//

internal v3u
operator*(u32 A, v3u B)
{
    v3u Result = {A*B.x, A*B.y, A*B.z};
    return(Result);
}

internal v3u
operator*(v3u B, u32 A)
{
    v3u Result = A*B;
    return(Result);
}

internal v3u
operator*(v3u A, v3u B)
{
    v3u Result = {A.x*B.x, A.y*B.y, A.z*B.z};
    return(Result);
}

internal v3u &
operator*=(v3u &B, u32 A)
{
    B = A*B;
    return(B);
}

internal v3u
operator+(v3u A, v3u B)
{
    v3u Result = {A.x + B.x, A.y + B.y, A.z + B.z};
    return(Result);
}

internal v3u &
operator+=(v3u &A, v3u B)
{
    A = A + B;
    return(A);
}

//
//
//

internal v4u
operator+(v4u A, v4u B)
{
    v4u Result = {A.x + B.x, A.y + B.y, A.z + B.z, A.w + B.w};
    return(Result);
}

internal v4u
operator*(v4u A, v4u B)
{
    v4u Result = {A.x*B.x, A.y*B.y, A.z*B.z, A.w*B.w};
    return(Result);
}

internal v4u
operator*(u32 A, v4u B)
{
    v4u Result = {A*B.x, A*B.y, A*B.z, A*B.w};
    return(Result);
}

internal v4u
operator*(v4u B, u32 A)
{
    v4u Result = A*B;
    return(Result);
}

internal v4u &
operator*=(v4u &B, u32 A)
{
    B = A*B;
    return(B);
}

//
//
//

// NOTE: Convention is not add the final row with +1. If the max and
// min are coincident, the rect is empty, not a 1px long rect.
internal s32
GetWidth(rect2i A)
{
    s32 Result = A.Max.x - A.Min.x;
    return(Result);
}

internal s32
GetHeight(rect2i A)
{
    s32 Result = A.Max.y - A.Min.y;
    return(Result);
}

internal rect2i
Offset(rect2i A, v2s Value)
{
    rect2i Result = A;

    Result.Min.x += Value.x;
    Result.Min.y += Value.y;
    Result.Max.x += Value.x;
    Result.Max.y += Value.y;

    return(Result);
}

internal rect2i
RectMinMax(s32 MinX, s32 MinY, s32 MaxX, s32 MaxY)
{
    rect2i Result;

    Result.Min.x = MinX;
    Result.Min.y = MinY;
    Result.Max.x = MaxX;
    Result.Max.y = MaxY;

    return(Result);
}

internal rect2i
RectMinDim(s32 MinX, s32 MinY, s32 DimX, s32 DimY)
{
    // NOTE: Min is for the corner
    rect2i Result;

    Result.Min.x = MinX;
    Result.Min.y = MinY;
    Result.Max.x = MinX + DimX;
    Result.Max.y = MinY + DimY;

    return(Result);
}

// TODO: Convert Union() like rect2
internal rect2i
Union(rect2i A, rect2i B)
{
    rect2i Result;

    Result.Min.x = (A.Min.x < B.Min.x) ? A.Min.x : B.Min.x;
    Result.Min.y = (A.Min.y < B.Min.y) ? A.Min.y : B.Min.y;
    Result.Max.x = (A.Max.x > B.Max.x) ? A.Max.x : B.Max.x;
    Result.Max.y = (A.Max.y > B.Max.y) ? A.Max.y : B.Max.y;

    return(Result);
};

internal rect2i
Intersect(rect2i A, rect2i B)
{
    rect2i Result;

    Result.Min.x = (A.Min.x < B.Min.x) ? B.Min.x : A.Min.x;
    Result.Min.y = (A.Min.y < B.Min.y) ? B.Min.y : A.Min.y;
    Result.Max.x = (A.Max.x > B.Max.x) ? B.Max.x : A.Max.x;
    Result.Max.y = (A.Max.y > B.Max.y) ? B.Max.y : A.Max.y;

    return(Result);
};

internal s32
GetClampedRectArea(rect2i A)
{
    s32 Width = (A.Max.x - A.Min.x);
    s32 Height = (A.Max.y - A.Min.y);
    s32 Result = 0;
    if((Width > 0) && (Height > 0))
    {
        Result = Width*Height;
    }

    return(Result);
}

internal b32
HasArea(rect2i A)
{
    b32 Result = ((A.Min.x < A.Max.x) && (A.Min.y < A.Max.y));
    return(Result);
}

internal b32
HasArea(rect3 A)
{
    b32 Result = ((A.Min.x < A.Max.x) && (A.Min.y < A.Max.y) && (A.Min.z < A.Max.z));
    return(Result);
}

internal rect2i
InvertedInfinityRect2i(void)
{
    rect2i Result;

    Result.Min = V2S(INT_MAX);
    Result.Max = V2S(-INT_MAX);

    return(Result);
}

// STUDY: Convert srgb to linear e.g. SRGB255ToLinear1(V4(0.0f,
// 0.6f, 0.3f, 1)) Approximation of un-srgb to srgb input

// TODO: Do a real srgb curve, not square. Use graphics hardware!
internal v4
SRGBToLinear(v4 C)
{
    v4 Result;

    Result.r = Sqr(C.r);
    Result.g = Sqr(C.g);
    Result.b = Sqr(C.b);
    Result.a = C.a;

    return(Result);
}

internal v4
SRGBToLinear(f32 R, f32 G, f32 B, f32 A)
{
    v4 Input = {R, G, B, A};
    v4 Result = SRGBToLinear(Input);

    return(Result);
}

internal v4
LinearToSRGB(v4 C)
{
    v4 Result;

    Result.r = Sqrt(C.r);
    Result.g = Sqrt(C.g);
    Result.b = Sqrt(C.b);
    Result.a = C.a;

    return(Result);
}

internal v4
SRGB255ToLinear1(v4 C)
{
    v4 Result;

    f32 Inv255 = 1.0f / 255.0f;

    Result.r = Sqr(Inv255*C.r);
    Result.g = Sqr(Inv255*C.g);
    Result.b = Sqr(Inv255*C.b);
    // NOTE: Alpha is not a brightness value, but a value tells us how
    // much we want to blend (as a percentage). Only ever blend in
    // that linear space anyway, assume inputs are in linearly encoded
    // alpha (but who knows really depending on the program).
    // NOTE: Alpha channels are not converted to sRGB, is linear
    // NOTE: Alpha channel is not an sRGB in current system, not converting
    Result.a = Inv255*C.a;

    return(Result);
}

internal v4
Linear1ToSRGB255(v4 C)
{
    v4 Result;

    f32 One255 = 255.0f;

    Result.r = One255*Sqrt(C.r);
    Result.g = One255*Sqrt(C.g);
    Result.b = One255*Sqrt(C.b);
    Result.a = One255*C.a;

    return(Result);
}

// RESOURCE(Ameye): https://ameye.dev/notes/rendering-outlines/
// TODO(chowie): Figure out which outlines might be the best!
internal f32
FresnelSphericalOutline(v4 NormalisedNormal, v4 NormalisedView, f32 Power)
{
    f32 Result = Pow((1.0f - Clamp01(Dot(NormalisedNormal, NormalisedView))), Power);
    return(Result);
}

//
//
//

internal m4x4
operator*(m4x4 A, m4x4 B)
{
    // IMPORTANT: STUDY: This is the instructive version, not optimised!
    m4x4 Result = {};

    // NOTE: Compiler should be smart to unroll constants in loops

    // NOTE: Rows of A
    forN(u32, r, 4)
    {
        // NOTE: Columns of B
        forN(u32, c, 4)
        {
            // COULDDO: Pull out A.E[r][i], i = 1 to be optimal
            // NOTE: Columns of A, Rows of B
            forN(u32, i, 4)
            {
                // STUDY: A is free to have as many col and B as many
                // rows, notice how r(ow) c(ol) are dependent
                // respectively. A.E[r][i] r only exists in
                // "A". B.E[i][c] only exists in "B". i appears in both
                Result.E[r][c] += A.E[r][i]*B.E[i][c];
            }
        }
    }

    return(Result);
}

internal v4
Xform(m4x4 A, v4 P) // STUDY: CASEY like for the user to specify the W if necessary
{
    // IMPORTANT: STUDY: This is the instructive version, not optimised!
    v4 Result;

    // NOTE: Compiler should be smart to unroll constants in loops

    Result.x = P.x*A.E[0][0] + P.y*A.E[0][1] + P.z*A.E[0][2] + P.w*A.E[0][3];
    Result.y = P.x*A.E[1][0] + P.y*A.E[1][1] + P.z*A.E[1][2] + P.w*A.E[1][3];
    Result.z = P.x*A.E[2][0] + P.y*A.E[2][1] + P.z*A.E[2][2] + P.w*A.E[2][3];
    Result.w = P.x*A.E[3][0] + P.y*A.E[3][1] + P.z*A.E[3][2] + P.w*A.E[3][3];

    return(Result);
}

internal v3
operator*(m4x4 A, v3 P) // STUDY: CASEY like for the user to specify the W if necessary
{
    v3 Result = Xform(A, V4(P, 1.0f)).xyz;
    return(Result);
}

internal v4
operator*(m4x4 A, v4 P)
{
    v4 Result = Xform(A, P);
    return(Result);
}

internal m4x4
Identity(void)
{
    // IMPORTANT: STUDY: This is the instructive version, not optimised!
    m4x4 Result =
    {
        {{1, 0, 0, 0},
         {0, 1, 0, 0},
         {0, 0, 1, 0},
         {0, 0, 0, 1}}
    };

    return(Result);
}

internal m4x4
XRotation(f32 Angle)
{
    f32 c = Cos(Angle);
    f32 s = Sin(Angle);

    // IMPORTANT: STUDY: This is the instructive version, not optimised!
    m4x4 Result =
    {
        {{1, 0, 0, 0},
         {0, c,-s, 0},
         {0, s, c, 0},
         {0, 0, 0, 1}}
    };

    return(Result);
}

internal m4x4
YRotation(f32 Angle)
{
    f32 c = Cos(Angle);
    f32 s = Sin(Angle);

    // IMPORTANT: STUDY: This is the instructive version, not optimised!
    m4x4 Result =
    {
        {{ c, 0, s, 0},
         { 0, 1, 0, 0},
         {-s, 0, c, 0},
         { 0, 0, 0, 1}}
    };

    return(Result);
}

internal m4x4
ZRotation(f32 Angle)
{
    f32 c = Cos(Angle);
    f32 s = Sin(Angle);

    // IMPORTANT: STUDY: This is the instructive version, not optimised!
    m4x4 Result =
    {
        {{c,-s, 0, 0},
         {s, c, 0, 0},
         {0, 0, 1, 0},
         {0, 0, 0, 1}}
    };

    return(Result);
}

internal m4x4
Translation(v3 T)
{
    m4x4 Result =
    {
        {{1, 0, 0, T.x},
         {0, 1, 0, T.y},
         {0, 0, 1, T.z},
         {0, 0, 0, 1}}
    };

    return(Result);
}

// TODO: STUDY: HmH 371 55:13 Make a Set8() call, is this actually correct?
internal void
Set8(u32 Result[4][4], u32 Value)
{
    forN(u32, Y, 4)
    {
        forN(u32, X, 4)
        {
            Result[Y][X] = Value;
        }
    }
}

// NOTE: A transpose op for m4x4 may not be that useful. Since OpenGL
// should handle it. Maybe for smaller matrices or other reasons?
internal m4x4
Transpose(m4x4 A)
{
    m4x4 Result = {};

    forN(u32, j, 4)
    {
        forN(u32, i, 4)
        {
            Result.E[j][i] = A.E[i][j];
        }
    }

    return(Result);
}

//
//
//

// RESOURCE(): https://unspecified.wordpress.com/2012/06/21/calculating-the-gluperspective-matrix-and-other-opengl-matrix-maths/
internal m4x4_inv
PerspectiveProj(f32 AspectWidthOverHeight, f32 FocalLength,
                f32 NearClipPlane, f32 FarClipPlane)
{
    f32 a = 1.0f;
    f32 b = AspectWidthOverHeight; // STUDY: HmH 363, we've put Aspect in {2,2} of the matrix Y-correction instead of {1, 1} X-correction (X requires inversion 1/aspect, but Y doesn't need to)
    f32 c = FocalLength; // STUDY: People take the Z directly (as -1) and not modify by the focal length

    f32 n = NearClipPlane; // NOTE: Near clip plane dist = OpenGL map to -1
    f32 f = FarClipPlane; // NOTE: Far clip plane dist = OpenGL map to 1

    // NOTE: These are perspective corrected terms, when you divide by -z
    f32 d = (n+f)/(n-f);
    f32 e = (2*f*n) / (n-f);

    m4x4_inv Result =
    {
        // NOTE: Forward
        {{{a*c,   0,  0, 0},
          {  0, b*c,  0, 0},
          {  0,   0,  d, e},
          {  0,   0, -1, 0}}}, // NOTE: -1 to get negated, right-handed coord independent

        // NOTE: Inverse
        {{{1/(a*c),       0,   0,   0},
          {      0, 1/(b*c),   0,   0},
          {      0,       0,   0,  -1},
          {      0,       0, 1/e, d/e}}},
    };

#if BUILD_SLOW
    m4x4 I = Result.Inverse*Result.Forward;
    v4 Test0 = Result.Forward*V4(0, 0, -n, 1);
    Test0.xyz /= Test0.w;
    v4 Test1 = Result.Forward*V4(0, 0, -f, 1);
    Test1.xyz /= Test1.w;
#endif

    return(Result);
}

// NOTE: Outputs -1 to 1, not in pixel coords
// TODO: Pass in the near and far clip plane?
internal m4x4_inv
OrthographicProj(f32 AspectWidthOverHeight,
                 f32 NearClipPlane, f32 FarClipPlane)
{
    f32 a = 1.0f;
    f32 b = AspectWidthOverHeight; // STUDY: Should take care of width + height, the caller of SetCameraTransform only needs width!

    // STUDY: Since everything can be proj on a sheet with no
    // foreshortening in orthographic, you can draw in front like behind.
    f32 n = NearClipPlane; // NOTE: Near clip plane dist = OpenGL map to -1
    f32 f = FarClipPlane; // NOTE: Far clip plane dist = OpenGL map to 1

    // NOTE: These are non-perspective corrected terms, for orthographic
    f32 d = 2.0f / (n - f); // NOTE: Near clip plane
    f32 e = (n + f) / (n - f); // NOTE: Far clip plane

    m4x4_inv Result =
    {
        {{{a, 0, 0, 0},
          {0, b, 0, 0},
          {0, 0, d, e},
          {0, 0, 0, 1}}},

        {{{1/a,   0,   0, 0},
          {  0, 1/b,   0, 0},
          {  0,   0, 1/d, -e/d},
          {  0,   0,   0, 1}}},
    };

#if BUILD_SLOW
    m4x4 I = Result.Inverse*Result.Forward;
    v3 Test0 = Result.Forward*V3(0, 0, -n);
    v3 Test1 = Result.Forward*V3(0, 0, -f);
#endif

    return(Result);
}

internal m4x4
Columns3x3(v3 X, v3 Y, v3 Z)
{
    m4x4 Result =
    {
        {{X.x, Y.x, Z.x, 0},
         {X.y, Y.y, Z.y, 0},
         {X.z, Y.z, Z.z, 0},
         {  0,   0,   0, 1}
        },
    };

    return(Result);
}

internal m4x4
Rows3x3(v3 X, v3 Y, v3 Z)
{
    m4x4 Result =
    {
        {{X.x, X.y, X.z, 0},
         {Y.x, Y.y, Y.z, 0},
         {Z.x, Z.y, Z.z, 0},
         {  0,   0,   0, 1}
        },
    };

    return(Result);
}

internal m4x4
Translate(m4x4 A, v3 T)
{
    m4x4 Result = A;
    Result.E[0][3] += T.x;
    Result.E[1][3] += T.y;
    Result.E[2][3] += T.z;

    return(Result);
}

internal v3
GetColumn(m4x4 A, u32 Column)
{
    v3 Result = {A.E[0][Column], A.E[1][Column], A.E[2][Column]};
    return(Result);
}

internal v3
GetRow(m4x4 A, u32 Row)
{
    v3 Result = {A.E[Row][0], A.E[Row][1], A.E[Row][2]};
    return(Result);
}

internal m4x3
M4x3(m4x4 m, v3 p)
{
    m4x3 Result =
    {
        GetColumn(m, 0),
        GetColumn(m, 1),
        GetColumn(m, 2),
        p,
    };

    return(Result);
}

internal m4x3
M4x3(m4x4 m)
{
    m4x3 Result =
    {
        GetColumn(m, 0),
        GetColumn(m, 1),
        GetColumn(m, 2),
        GetColumn(m, 3),
    };

    return(Result);
}

internal m4x4_inv
CameraXform(m4x3 m)
{
    m4x4_inv Result;

    m4x4 A = Rows3x3(m.x, m.y, m.z);
    v3 AP = -(A*m.p);
    A = Translate(A, AP); // TODO: Math would notate as "-Result*P", but needs an operator overload
    Result.Forward = A;

    v3 InvX = m.x/LengthSq(m.x);
    v3 InvY = m.y/LengthSq(m.y);
    v3 InvZ = m.z/LengthSq(m.z);
    v3 InvP = V3(AP.x*InvX.x + AP.y*InvY.x + AP.z*InvZ.x,
                 AP.x*InvX.y + AP.y*InvY.y + AP.z*InvZ.y,
                 AP.x*InvX.z + AP.y*InvY.z + AP.z*InvZ.z);

    // STUDY: Not the most efficient way to build!
    m4x4 B = Columns3x3(InvX, InvY, InvZ);
    B = Translate(B, -InvP);
    Result.Inverse = B;

#if BUILD_SLOW
    m4x4 I = Result.Inverse*Result.Forward;
#endif

    return(Result);
}

internal v2
RayIntersect2(v2 Pa, v2 ra, v2 Pb, v2 rb)
{
    v2 Result = {};

    f32 d  = (rb.x*ra.y - rb.y*ra.x);
    if(d != 0.0f)
    {
        // STUDY: Originally the demonator wasn't the same for ta,
        // thus we would've needed to have another failure
        // case. Converting to the same denominator helped!
        f32 ta = ((Pa.x - Pb.x)*rb.y + (Pb.y - Pa.y)*rb.x) / d;
        f32 tb = ((Pa.x - Pb.x)*ra.y + (Pb.y - Pa.y)*ra.x) / d;

        Result = V2(ta, tb);
    }

    return(Result);
}

// TODO: Reposition clipping region in OpenGL viewport instead!
internal rect2i
AspectRatioFit(v2s RenderDim, v2s WinDim)
{
    rect2i Result = {};

#if 0
    f32 OptimalWindowWidth = (f32)WinDim.Height * ((f32)RenderDim.Width / (f32)RenderDim.Height);
    f32 OptimalWindowHeight = (f32)WinDim.Width * ((f32)RenderDim.Height / (f32)RenderDim.Width);
 
    Result.Min = {};
    Result.Max.x = RoundF32ToS32(OptimalWindowWidth);
    Result.Max.y = RoundF32ToS32(OptimalWindowHeight);
#else
    if((RenderDim.Width > 0) &&
       (RenderDim.Height > 0) &&
       (WinDim.Width > 0) &&
       (WinDim.Height > 0))
    {
        f32 OptimalWindowWidth = (f32)WinDim.Height * ((f32)RenderDim.Width / (f32)RenderDim.Height);
        f32 OptimalWindowHeight = (f32)WinDim.Width * ((f32)RenderDim.Height / (f32)RenderDim.Width);

        if(OptimalWindowWidth > (f32)WinDim.Width)
        {
            // NOTE: Width-constrained display - top and bottom black bars
            Result.Min.x = 0;
            Result.Max.x = WinDim.Width;

            f32 Empty = (f32)WinDim.Height - OptimalWindowHeight;
            s32 HalfEmpty = RoundF32ToS32(0.5f*Empty);
            s32 UseHeight = RoundF32ToS32(OptimalWindowHeight);

            Result.Min.y = HalfEmpty;
            Result.Max.y = Result.Min.y + UseHeight;
        }
        else
        {
            // NOTE: Height-constrained display - left and right black bars
            Result.Min.y = 0;
            Result.Max.y = WinDim.Height;

            f32 Empty = (f32)WinDim.Width - OptimalWindowWidth;
            s32 HalfEmpty = RoundF32ToS32(0.5f*Empty);
            s32 UseWidth = RoundF32ToS32(OptimalWindowWidth);

            Result.Min.x = HalfEmpty;
            Result.Max.x = Result.Min.x + UseWidth;
        }
    }
#endif

    return(Result);
}

//
//
//

// TODO: Overload operators for __m128 so we don't always to have use
// sse operator every time!
// STUDY: As = "A scalar"!
internal v3_4x
operator*(f32 As, v3_4x B)
{
    __m128 A = _mm_set1_ps(As);

    v3_4x Result =
    {
        _mm_mul_ps(A, B.x),
        _mm_mul_ps(A, B.y),
        _mm_mul_ps(A, B.z),
    };

    return(Result);
}

internal v3_4x
operator+(v3_4x A, v3_4x B)
{
    v3_4x Result =
    {
        _mm_add_ps(A.x, B.x),
        _mm_add_ps(A.y, B.y),
        _mm_add_ps(A.z, B.z),
    };

    return(Result);
}

internal v3_4x &
operator+=(v3_4x &A, v3_4x B)
{
    A.x = _mm_add_ps(A.x, B.x);
    A.y = _mm_add_ps(A.y, B.y);
    A.z = _mm_add_ps(A.z, B.z);

    return(A);
}

internal v4_4x
operator*(f32 As, v4_4x B)
{
    __m128 A = _mm_set1_ps(As);

    v4_4x Result =
    {
        _mm_mul_ps(A, B.x),
        _mm_mul_ps(A, B.y),
        _mm_mul_ps(A, B.z),
        _mm_mul_ps(A, B.w),
    };

    return(Result);
}

internal v4_4x
operator+(v4_4x A, v4_4x B)
{
    v4_4x Result =
    {
        _mm_add_ps(A.x, B.x),
        _mm_add_ps(A.y, B.y),
        _mm_add_ps(A.z, B.z),
        _mm_add_ps(A.w, B.w),
    };

    return(Result);
}

internal v4_4x &
operator+=(v4_4x &A, v4_4x B)
{
    A.x = _mm_add_ps(A.x, B.x);
    A.y = _mm_add_ps(A.y, B.y);
    A.z = _mm_add_ps(A.z, B.z);
    A.w = _mm_add_ps(A.w, B.w);

    return(A);
}

internal v3_4x
ToV34x(v3 A)
{
    v3_4x Result =
    {
        _mm_set1_ps(A.x),
        _mm_set1_ps(A.y),
        _mm_set1_ps(A.z),
    };

    return(Result);
}

//
// Animation
//

/*
  RESOURCE(jblow): http://number-none.com/product/Understanding%20Slerp,%20Then%20Not%20Using%20It/

                      | Commutative | Constant Velocity | Torque-Minimal |
  Quaternion slerp    |     No!     |       Yes         |      Yes       |
  Quaternion nlerp    |     Yes     |       No!         |      No!       |
  Log-Quaternion lerp |     Yes     |       Yes         |      Yes       |
*/

// RESOURCE(longtran): https://handmade.network/forums/t/8776-best_way_to_generate_lerp_function
// RESOURCE(fabian): https://fgiesen.wordpress.com/2012/08/15/linear-interpolation-past-present-and-future/
// NOTE(chowie): Can be also represented as "A + T*(B - A)" or "(1.0f - t)*A + t*B"
internal f32
Lerp(f32 A, f32 t, f32 B)
{
    __m128 LerpT = _mm_set_ss(t);
    __m128 LerpA = _mm_set_ss(A);

    f32 Result = _mm_cvtss_f32(_mm_fmadd_ss(LerpT, _mm_set_ss(B), _mm_fnmadd_ss(LerpT, LerpA, LerpA)));
    return(Result);
}

internal v3
Lerp(v3 A, f32 t, v3 B)
{
    v3 Result = (1.0f - t)*A + t*B;
    return(Result);
}

internal v4
Lerp(v4 A, f32 t, v4 B)
{
    v4 Result = (1.0f - t)*A + t*B;
    return(Result);
}

// RESOURCE(freya): https://www.gamedev.net/articles/programming/general-and-gameplay-programming/inverse-lerp-a-super-useful-yet-often-overlooked-function-r5230/
// NOTE(chowie): Returns t based on value between A and B without
// needing to normalise. E.g. explosion or sound based on distance,
// hue-shifting water depth
internal f32
InvLerp(f32 A, f32 Value, f32 B)
{
    f32 Result = (Value - A)/(B - A);
    return(Result);
}

internal f32
LerpRemap(v2 A, f32 Value, v2 B)
{
    f32 t = InvLerp(A.Min, Value, A.Max);
    f32 Result = Lerp(B.Min, t, B.Max);
    return(Result);
}

// RESOURCE(): https://theorangeduck.com/page/scalar-velocity
// NOTE(chowie): For scaling between two values. Eerp requires mult,
// div, pow. Compared to lerp (for positions), it requires add, sub,
// mult. Slerp (for rotations) requires angles.
internal f32
Eerp(f32 A, f32 Value, f32 B)
{
    f32 Result = Exp(Lerp(Log(A), Value, Log(B)));
    return(Result);
}

// RESOURCE(maggio): https://keithmaggio.wordpress.com/2011/02/15/math-magician-lerp-slerp-and-nlerp/
// STUDY(chowie): For animation
// TODO(chowie): V2?
internal v3
NLerp(v3 A, f32 t, v3 B)
{
    v3 Result = Normalise(Lerp(A, t, B));
    return(Result);
}

// RESOURCE(): https://lisyarus.github.io/blog/posts/its-ok-to-compare-floating-points-for-equality.html
internal v3
SLerp(v3 A, f32 t, v3 B)
{
    v3 Result = {};

    f32 TestDot = Dot(A, B);
    if(TestDot >= 1.0f)
    {
        Result = Lerp(A, t, B);
    }
    else
    {
        f32 Angle = ACos(TestDot);
        Result = (Sin((1 - t)*Angle)*A + Sin(t*Angle)*B) / Sin(Angle);
    }

    return(Result);
}

// NOTE(chowie): It could be rewritten as "Sqr(Result) * (3.0f - 2.0f*Result)"
// RESOURCE: https://handmade.network/p/64/geometer/blog/p/3048-1_year_of_geometer_-_lessons_learnt
// NOTE(chowie): Smooth curve for blending (lerp)
internal f32
SmoothStep(f32 t)
{
    f32 Result = Sqr(t) * (3.0f - 2.0f*t); /* 3t^2 - 2t^3 */
    return(Result);
}

// RESOURCE(inigo quilez): https://iquilezles.org/articles/smoothstepintegral/
// NOTE(chowie): Also called EaseInOut = Cubic curve
// RESOURCE: https://realtimecollisiondetection.net/blog/?p=95
// RESOURCE: https://www.fundza.com/rman_shaders/smoothstep/
// TODO(chowie): Test smooth-step and pulse for alpha tests?
// NOTE(chowie): Smooth curve for blending (lerp)
internal f32
SmoothStep(f32 Min, f32 t, f32 Max)
{
    f32 Clamp = Clamp01MapToRange(Min, t, Max);
    f32 Result = SmoothStep(Clamp);
    return(Result);
}

/********************************
     WHAT IS INTERVAL OVERLAP?
   ******************************

   Take the timeline below:
   0               12
   |---------------|

   And you want to calculate a wrapping overlap
   0               12
   |###---------###|

   For point-overlap and multi-overlap test.

   Please use this for time systems, animation systems

   RESOURCE(): https://fgiesen.wordpress.com/2015/09/24/intervals-in-modular-arithmetic/
  
   RESOURCE(): https://www.drmaciver.com/2017/05/a-hybrid-voting-system-for-scheduling/
   TODO(chowie): Use this for gameplay (calculating a scheduling
   system), animation systems and ring buffers.
*/

// TODO(chowie): Remove of ModN and have wrapping intentional and merge with RLEJoin?
// NOTE(chowie): Must be non-negative intervals
#define ModN(Value, N) (Value % N)

// NOTE(chowie): [a, b]
internal b32
PointInClosedIntervalBase(u32 Point, v2u Interval, u32 Base = 12)
{
    b32 Result = (ModN(Point - Interval.Start, Base) <= ModN(Interval.End - Interval.Start, Base));
    return(Result);
}

internal b32
PointInClosedInterval(u32 Point, v2u Interval)
{
    b32 Result = (Point - Interval.Start) <= (Interval.End - Interval.Start);
    return(Result);
}

// NOTE(chowie): [a, b)
internal b32
PointInHalfOpenIntervalBase(u32 Point, v2u Interval, u32 Base = 12)
{
    b32 Result = (ModN(Point - Interval.Start, Base) < ModN(Interval.End - Interval.Start, Base));
    return(Result);
}

internal b32
PointInHalfOpenInterval(u32 Point, v2u Interval)
{
    b32 Result = (Point - Interval.Start) < (Interval.End - Interval.Start);
    return(Result);
}

// NOTE(chowie): [a, b] [c, d]
internal b32
ClosedIntervalsOverlapBase(v2u IntervalA, v2u IntervalB, u32 Base = 12)
{
    b32 Result = (ModN(IntervalB.Start - IntervalA.Start, Base) <= ModN(IntervalA.End - IntervalA.Start, Base)) ||
                  (ModN(IntervalA.Start - IntervalB.Start, Base) <= ModN(IntervalB.End - IntervalB.Start, Base));
    return(Result);
}

internal b32
ClosedIntervalsOverlap(v2u IntervalA, v2u IntervalB)
{
    b32 Result = ((IntervalB.Start - IntervalA.Start) <= (IntervalA.End - IntervalA.Start)) ||
                  ((IntervalA.Start - IntervalB.Start) <= (IntervalB.End - IntervalB.Start));
    return(Result);
}

// NOTE(chowie): HalfOpen is for scheduling, timed intervals that are abutt e.g.
// |--------|
//          |----------|
// NOTE(chowie): [a, b) [c, d)
internal b32
HalfOpenIntervalsOverlapBase(v2u IntervalA, v2u IntervalB, u32 Base = 12)
{
    v2u Coeff = V2U(ModN(IntervalA.End - IntervalA.Start, Base),
                    ModN(IntervalB.End - IntervalB.Start, Base));

    b32 Result = ((Coeff.b != 0) && (ModN(IntervalB.Start - IntervalA.Start, Base) < Coeff.a)) ||
                  ((Coeff.a != 0) && (ModN(IntervalA.Start - IntervalB.Start, Base) < Coeff.b));
    return(Result);
}

internal b32
HalfOpenIntervalsOverlap(v2u IntervalA, v2u IntervalB)
{
    v2u Coeff = V2U((IntervalA.End - IntervalA.Start),
                    (IntervalB.End - IntervalB.Start));

    b32 Result = ((Coeff.b != 0) && ((IntervalB.Start - IntervalA.Start) < Coeff.a)) ||
                  ((Coeff.a != 0) && ((IntervalA.Start - IntervalB.Start) < Coeff.b));
    return(Result);
}

internal b32
IsPerfectSqr(u64 Value)
{
    b32 Result = IsIntegerPositive(Sqrt((f64)Value));
    return(Result);
}

//
// NOTE(chowie): Rotors
//

// RESOURCE(endesga): https://endesga.xyz/?page=rotor
// TODO(chowie): Compare the rotor implementation
// TODO(chowie): Double check world coords (I think it's wrong)
// TODO(chowie): Add Motors + Observers!

internal rotor
Rotor(v3 A, f32 B)
{
    rotor Result = {A, B};
    return(Result);
}

internal rotor
NewRotor(v3 Norm, f32 H)
{
    rotor Result = Rotor(Norm*Sin(H), Cos(H));
    return(Result);
}

internal rotor
YawRotor(f32 H) // Z AXIS
{
    rotor Result = Rotor(V3(0, 0, Sin(H)), Cos(H));
    return(Result);
}

internal rotor
PitchRotor(f32 H) // Y AXIS
{
    rotor Result = Rotor(V3(0, Sin(H), 0), Cos(H));
    return(Result);
}

internal rotor
RollRotor(f32 H) // X AXIS
{
    rotor Result = Rotor(V3(Sin(H), 0, 0), Cos(H));
    return(Result);
}

internal rotor
InvertRotor(rotor Rotor)
{
    rotor Result = {-Rotor.v, Rotor.h};
    return(Result);
}

internal rotor
YawPitchRoll(v3 A)
{
    f32 sy = Sin(A.Yaw);
    f32 cy = Cos(A.Yaw);
    f32 sp = Sin(A.Pitch);
    f32 cp = Cos(A.Pitch);
    f32 sr = Sin(A.Roll);
    f32 cr = Cos(A.Roll);

    rotor Result = Rotor(
        V3(sr * cp * cy - cr * sp * sy,
           cr * sp * cy + sr * cp * sy,
           cr * cp * sy - sr * sp * cy),
        cr * cp * cy + sr * sp * sy);

    return(Result);
}

internal rotor
LookRotor(v3 From, v3 To, f32 Roll)
{
    v3 Dir = Normalise(To - From);
    rotor Result = YawPitchRoll(V3(ATan2(Dir.y, Dir.x)*0.5f, ASin(-Dir.z)*0.5f, Roll));
    return(Result);
}

internal v3
V3Rotate(v3 A, rotor Rotor)
{
    v3 Coeff = 2.0f*Cross(Rotor.v, A);
    v3 Result = A + Rotor.h * Coeff - Cross(Coeff, Rotor.v);
    return(Result);
}

internal f32
RotorMag(rotor A, rotor B)
{
    f32 Result = Dot(A.v, B.v) + (A.h*B.h);
    return(Result);
}

internal rotor
RotorNOZ(rotor Rotor)
{
    f32 Mag = RotorMag(Rotor, Rotor);

    rotor Result = {};
    if(Mag < 1e-7)
    {
        Result = {V3(0, 0, 0), 1};
    }
    else
    {
        f32 InvMag = InvSqrt(Mag);
        Result = {Rotor.v * InvMag, Rotor.h * InvMag};
    }

    return(Result);
}

internal rotor
RotorLerp(rotor A, f32 t, rotor B)
{
    f32 Mag = RotorMag(A, B);

    if(Mag < 0.0f)
    {
        B = Rotor(-B.v, -B.h);
    }

    rotor Result = RotorNOZ(Rotor(Lerp(A.v, t, B.v), Lerp(A.h, t, B.h)));

    return(Result);
}

internal rotor
operator+(rotor A, rotor B)
{
    rotor Result = Rotor(A.v + B.v, A.h + B.h);
    return(Result);
}

internal rotor &
operator+=(rotor &A, rotor B)
{
    A = A + B;
    return(A);
}

internal rotor
operator*(rotor A, rotor B)
{
    rotor Result = Rotor(A.h * B.v + B.h * A.v + Cross(A.v, B.v), A.h * B.h - Dot(A.v, B.v));
    return(Result);
}

internal rotor &
operator*=(rotor &B, rotor A)
{
    B = A*B;
    return(B);
}

/*
// TODO(chowie): Read up on this
// RESOURCE(): https://www.reedbeta.com/blog/normals-inverse-transpose-part-1/
// RESOURCE(): https://www.reedbeta.com/blog/normals-inverse-transpose-part-2/
// RESOURCE(): https://www.reedbeta.com/blog/normals-inverse-transpose-part-3/

// RESOURCE(): https://marctenbosch.com/quaternions/
// NOTE(chowie): Small benefits of rotors over quaternions:
// 1) Rotors work in n dimensions, helpful for transitioning from 3D
// to 2D rotations with less effort (only need bivector, x^y)
// 2) Geometric Algebra is conceptually easier to understand for the
// average person
// 3) More physics-based applications care about spinors
// 4) Slerp simplification to Exp and Log, don't need angles

// RESOURCE(endesga): https://endesga.xyz/?page=main
// STUDY(chowie): Hangle is just the scalar! NOTE(chowie): Sometimes
// people for a FPS camera tie the Euclid angle is convenient avoiding
// converting between quaternion and Euclid.

// RESOURCE(): Nothing here yet - https://math.stackexchange.com/questions/4809683/how-to-derive-the-log-and-exp-functions-of-a-geometric-algebra-rotor-for-spheric

// RESOURCE(kromenaker): http://clarkkromenaker.com/post/gengine-09-quaternions/

// NOTE(chowie): Generic abstraction of a cross product
// NOTE(chowie): Also called outer product. Rotations can be thought of the as an "offset" in the axis
//    |                         | offset in x*x-axis, and y*y-axis
//  \ | /                       ^
// __\|/___  -- rotates --> ____|-->___
//    |                         |
//    |                         |
internal v3
Wedge(v3 A, v3 B)
{
    v3 Result =
    {
        DifferenceOfProducts(A.x, B.y, A.y, B.x), // A.x*B.y - A.y*B.x,
        DifferenceOfProducts(A.x, B.z, A.z, B.x), // A.x*B.z - A.z*B.x,
        DifferenceOfProducts(A.y, B.z, A.z, B.y), // A.y*B.z - A.z*B.y,
    };

    return(Result);
}

// NOTE(chowie): Generic abstraction of a quarternion
// NOTE(from marc): Construct the rotor that rotates one unit vector
// to another uses the usual trick to get the half angle
internal v4
FromToRotor(v3 From, v3 To)
{
    v4 Result;
    Result.s = 1.0f + Dot(To, From); // NOTE(chowie): Halfway normalise
    Result.bxyyzzx = Wedge(To, From); // NOTE(from marc): The left side of the products have b a, not a b, so flip
    Result = Normalise(Result);
    return(Result);
}

// TODO(chowie): IMPORTANT(chowie): Why did everyone else's rotors not
// have a dedicated yaw, roll, pitch func than endesga's & Casey's????
// Could the bivector that represents 2 of the axis cover that
// already? See "Axis-angle representation for rotors" on
// jacquesheunis?

// NOTE(chowie): Eq works regardless of the coord handedness!
// NOTE(from marc): Angle+plane, plane must be normalized
// NOTE(from marc): Angle must be in radians
internal v4
RotorPlane(v3 Plane, f32 AngleRadians)
{
    v2 Angle = {Sin(AngleRadians / 2.0f), Cos(AngleRadians / 2.0f)};

    v4 Result;
    Result.s = Angle.Cos;
    Result.bxyyzzx = -Angle.Sin*Plane; // NOTE(chowie): The left side of the products have b a, not a b
    return(Result);
}

// NOTE(chowie): Geometric product -> produces twice angle, -tive direction
internal v4
Geo(v3 A, v3 B)
{
    v4 Result = {Wedge(A, B), Dot(A, B)};
    return(Result);
}

// RESOURCE(): https://hero.handmade.network/forums/code-discussion/t/2305-dot_product_and_cross_product_as_quaternions
// RESOURCE(): https://and-what-happened.blogspot.com/2013/03/basic-linear-algebra-for-3d-graphics.html?view=sidebar
// STUDY(chowie): Rotor/Quaternion can be made by cross + inner/dot product
// TODO(chowie): Is this the correct order? I'm assuming A = P, B = Q
// TODO(chowie): Marc Ten Bosch suggests this can be optimised
// TODO(chowie): Replace with geometric product?
// NOTE(chowie): Rotor product
internal v4
operator*(v4 A, v4 B)
{
    v4 Result =
        {
            A.bxyyzzx*B.s + A.s*B.bxyyzzx + Cross(A.bxyyzzx, B.bxyyzzx), // TODO(chowie): SumOfProd?
            A.s*B.s - Dot(A, B),
        };

    return(Result);
}

// NOTE(chowie): Calls operator*
internal v4 &
operator*=(v4 &B, v4 A)
{
    B = A*B;
    return(B);
}

// NOTE(chowie): Vector rotation > multiply by quaternion > multiply
// inverse = sandwich product
// TODO(chowie): Is this the correct order? I'm assuming A = P, B = X
// TODO(chowie): Marc Ten Bosch suggests this can be Optimised
// STUDY(chowie): For an orbiting camera's "azimuth", think Wii sports orbiting camera for a stadium
internal v3
RotateRotor(v4 A, v3 B)
{
    // NOTE(chowie): Q = A B
    v3 Q =
        {
            A.s*B.x + B.y*A.bxy + B.z*A.byz,
            A.s*B.y - B.x*A.bxy + B.z*A.bzx,
            A.s*B.z - B.x*A.byz - B.y*A.bzx,
        };

    // NOTE(chowie): Trivector part of result is always zero!
    f32 Tri = B.x*A.bzx - B.y*A.byz + B.z*A.bxy;

    // NOTE(chowie): R = Q A*
    v3 Result =
        {
            A.s*Q.x + Q.y*A.bxy + Q.z*A.byz + Tri*A.bzx,
            A.s*Q.y - Q.x*A.bxy - Tri*A.byz + Q.z*A.bzx,
            A.s*Q.z + Tri*A.bxy + Q.x*A.byz - Q.y*A.bzx,
        };

    return(Result);
}

// NOTE(chowie): Same as quarternion conjugate/invert
// NOTE(chowie): Negating only the axis via inversion causes the angle
// to negate = calculates the opposite direction. Looks like 2D perp to me!
internal v4
ReverseRotor(v4 A)
{
    v4 Result = {-A.bxyyzzx, A.s};
    return(Result);
}

// TODO(chowie): The identity quaternion, [(0, 0, 0), 1] is achieved
// by the inverse. Conjugate/LengthSqrd = inverse. A unit length
// quaternion is equal to its conjugate!

// NOTE(chowie): Sandwich Product
internal v4
RotateRotorByAnother(v4 A, v4 B)
{
    v4 Result = A*B*ReverseRotor(A);
    return(Result);
}

// STUDY(chowie): HmH 366 2:07:40 - Camera defined by X,Y,Z and P. You
// would defined by Quaternion and P, generate X,Y,Z axis by
// quaternion. Not so difficult because you can turn a quaternion into
// a matrix, thus you can extract the axis from that!
// TODO(chowie): Marc Ten Bosch suggests this can be optimised
internal m3x3
RotorToMatrix(v4 A)
{
    m3x3 Result =
        {
            RotateRotor(A, V3(1, 0, 0)), // STUDY(chowie): Isn't this the identity matrix?
            RotateRotor(A, V3(0, 1, 0)),
            RotateRotor(A, V3(0, 0, 1)),
        };

    return(Result);
}

internal v4
Nlerp(v4 A, f32 t, v4 B)
{
    v4 Result = Normalise(Lerp(A, t, B));
    return(Result);
}

internal v4
Negate(v4 A)
{
    v4 Result = {-A.x, -A.y, -A.z, -A.w};
    return(Result);
}

// RESOURCE(): https://jacquesheunis.com/post/rotors/
internal v4
Slerp(v4 From, f32 t, v4 To)
{
    v4 Result = {};

    f32 Dot = Dot(From, To);
    if(Dot < 0.0f)
    {
        To = Negate(To);
        Dot = -Dot;
    }

    // Avoid numerical stability issues with trig functions when
    // the angle between `From` and `To` is close To zero.
    // Also assumes `From` and `To` both have magnitude 1.
    if(Dot > 0.99995f)
    {
        Result = Nlerp(From, t, To);
    }
    else
    {
        // Assume that `From` and `To` both have magnitude 1
        // (IE they are the product of two unit vecTors)
        // then cos(Theta) = Dot(From, To)
        f32 CosTheta = Dot;

        f32 Theta = ACos(CosTheta);
        f32 FromFactor = Sin((1.0f - t)*Theta)/Sin(Theta);
        f32 ToFactor = Sin(t*Theta)/Sin(Theta);

        Result.bxy = SumOfProducts(FromFactor, From.bxy, ToFactor, To.bxy);
        Result.byz = SumOfProducts(FromFactor, From.byz, ToFactor, To.byz);
        Result.bzx = SumOfProducts(FromFactor, From.bzx, ToFactor, To.bzx);
        Result.s = SumOfProducts(FromFactor, From.s, ToFactor, To.s);
    }

    return(Result);
}

// RESOURCE(): https://www.euclideanspace.com/maths/algebra/clifford/d3/index.htm
// RESOURCE(): https://www.reddit.com/r/gamedev/comments/np27gy/rotations_using_quaternions/
// RESOURCE(): https://imadr.me/rotations-with-quaternions/
internal v4
RotorLog(v4 A)
{
    v3 Normal = Normalise(A.bxyyzzx);
    f32 Magnitude = LengthSq(A);
    f32 Angle = ACos(A.s / Magnitude);

    v4 Result = V4(Normal.x*Angle, Normal.y*Angle, Normal.z*Angle, Log(Magnitude));
    return(Result);
}

internal v4
RotorExp(v4 A)
{
    v3 Normal = Normalise(A.bxyyzzx);
    f32 Magnitude = LengthSq(A.bxyyzzx);
    v2 Angle = {Sin(Magnitude), Cos(Magnitude)};
    f32 ExpW = Exp(A.s);

    v4 Result = V4(Normal.x*Angle.Sin*ExpW, Normal.y*Angle.Sin*ExpW,
                   Normal.z*Angle.Sin*ExpW, Angle.Cos*ExpW);
    return(Result);
}

internal v4
RotorSlerp(v4 A, f32 t, v4 B)
{
    // RESOURCE(): https://martin.ankerl.com/2007/02/11/optimized-exponential-functions-for-java/
    // STUDY(chowie): Optimisations Exp(B*Log(A)) = Pow(A, B)
    v4 Delta = ReverseRotor(A)*B;
    v4 Result = A*RotorExp(t*RotorLog(Delta));
    return(Result);
}

// TODO(chowie): Is this wrong? I think these only affects
// bivectors, not scalar. See RotorReverse from Marc Ten Bosch.
// internal v4
// Log(v4 A)
// {
//     v4 Result = {};
//     Result.bxy = Log(A.bxy);
//     Result.byz = Log(A.byz);
//     Result.bzx = Log(A.bzx);
//     Result.s = A.s;
// 
//     return(Result);
// }
// 
// internal v4
// Exp(v4 A)
// {
//     v4 Result = {};
//     Result.bxy = Exp(A.bxy);
//     Result.byz = Exp(A.byz);
//     Result.bzx = Exp(A.bzx);
//     Result.s = A.s;
// 
//     return(Result);
// }

// TODO(chowie): Really no angles?
// RESOURCE(): https://rastergraphics.wordpress.com/2022/04/12/geometric-algebra-rotor-average-in-closed-form/
internal v4
RotorAverage(v4 A, f32 t, v4 B)
{
    // RESOURCE(): https://martin.ankerl.com/2007/02/11/optimized-exponential-functions-for-java/
    // TODO(chowie): Optimisations Exp(B*Log(A)) = Pow(A, B)
    v4 Delta = ReverseRotor(A)*B;
    v4 Result = A*RotorExp(t*RotorLog(Delta));
    return(Result);
}
*/

/*
// RESOURCE(quilez): https://www.shadertoy.com/view/3s33zj
// RESOURCE(weiler): https://github.com/graphitemaster/normals_revisited/
// TODO(chowie): Check this works with rotors
/*
internal m3x3
Adjugate(m4x4 A)
{
    m3x3 Result =
        {
            Cross(A.E[1].xyz, A.E[2].xyz),
            Cross(A.E[2].xyz, A.E[0].xyz),
            Cross(A.E[0].xyz, A.E[1].xyz),
        };
    return(Result);
}
*/

// RESOURCE(endesga): https://www.shadertoy.com/view/M3jBDW
// IMPORTANT(chowie): TODO(chowie): Projection!


//
// Colour
//

// RESOURCE(): https://www.leadwerks.com/community/blogs/entry/2844-srgb-and-linear-color-spaces/
// TODO(chowie): Check if I need more heavy-duty pow() -> test with stdlib
internal v3
Pow(v3 A, v3 B)
{
    v3 Result = {Pow(A.r, B.r), Pow(A.g, B.g), Pow(A.b, B.b)};
    return(Result);
}

#define sRGB_GAMMA 2.2f
#define sRGB_INVGAMMA (1.0f / sRGB_GAMMA)

// STUDY(chowie): Convert to linear colours e.g. SRGB255ToLinear1(V4(0.0f, 0.6f, 0.3f, 1))
// Approximation of un-srgb to srgb input
// TODO(chowie): Use graphics hardware or in shader!
internal v3
sRGBToLinear(v3 Colour)
{
    v3 Result = Pow(Colour, V3(sRGB_GAMMA));
    return(Result);
}

internal v3
LinearTosRGB(v3 Colour)
{
    v3 Result = Pow(Colour, V3(sRGB_INVGAMMA));
    return(Result);
}

internal v4
sRGBToLinear(v4 Colour)
{
    v4 Result = {Pow(Colour.rgb, V3(sRGB_GAMMA)), Colour.a};
    return(Result);
}

internal v4
LinearTosRGB(v4 Colour)
{
    v4 Result = {Pow(Colour.rgb, V3(sRGB_INVGAMMA)), Colour.a};
    return(Result);
}

// RESOURCE: https://web.archive.org/web/20211023131624/https://lolengine.net/blog/2011/3/20/understanding-fast-float-integer-conversions
// TODO(chowie): Conversion for colours?
// NOTE(chowie): Alpha is not a brightness value, but a value tells us how
// much we want to blend (as a percentage). Only ever blend in
// that linear space anyway, assume inputs are in linearly encoded
// alpha (but who knows really depending on the program).
// NOTE(chowie): Alpha channels are not converted to sRGB, is linear.

#define sRGB_255 255.0f
#define sRGB_INV255 (1.0f / sRGB_255)

internal v4
sRGB255ToLinear1(v4 Colour)
{
    v4 Result = sRGBToLinear(sRGB_INV255*Colour);
    return(Result);
}

internal v4
Linear1TosRGB255(v4 Colour)
{
    v4 Result = sRGB_255*LinearTosRGB(Colour);
    return(Result);
}

// TODO(chowie): To implement fading to modulating/changing fog
// colours, you would have to set up directly in the renderer. You
// would have to set up a separate texture unit or shader with
// procedural-ness and specify blend per pixel with graphics API
// instead of colour. Adding another layer of complexity; another
// source of screen space data. However, the storecolour code runs
// once at push time.
// STUDY(chowie): Module allows alpha blending & fog effects! Only
// works if fading to black. Then, you would need a concept of a fog
// value to _blend to_ - more flexible than our purposes.
internal v4
PremultipliedStoreColour(v4 Source)
{
    v4 Dest;
    Dest.a = Source.a;
    // STUDY(chowie): We can reverse the sense; inv modulation =
    // higher you go, more you blend in the colour. Can init to 0
    Dest.rgb = Dest.a*Source.rgb;

    return(Dest);
}

internal v4
BGRAUnpack4x8(u32 Packed)
{
    v4 Result = {(f32)((Packed >> 16) & 0xFF),
                 (f32)((Packed >> 8) & 0xFF),
                 (f32)((Packed >> 0) & 0xFF),
                 (f32)((Packed >> 24) & 0xFF)};
    return(Result);
}

// NOTE: Requires multiply 255.0f with Unpacked outside function
internal u32
BGRAPack4x8(v4 Unpacked)
{
    u32 Result = ((RoundF32ToU32(Unpacked.a) << 24) |
                  (RoundF32ToU32(Unpacked.r) << 16) |
                  (RoundF32ToU32(Unpacked.g) << 8) |
                  (RoundF32ToU32(Unpacked.b) << 0));
    return(Result);
}

internal v4
RGBAUnpack4x8(u32 Packed)
{
    v4 Result = {(f32)((Packed >> 0) & 0xFF),
                 (f32)((Packed >> 8) & 0xFF),
                 (f32)((Packed >> 16) & 0xFF),
                 (f32)((Packed >> 24) & 0xFF)};
    return(Result);
}

// NOTE: Requires multiply 255.0f with Unpacked outside function
internal u32
RGBAPack4x8(v4 Unpacked)
{
    u32 Result = ((RoundF32ToU32(Unpacked.a) << 24) |
                  (RoundF32ToU32(Unpacked.b) << 16) |
                  (RoundF32ToU32(Unpacked.g) << 8) |
                  (RoundF32ToU32(Unpacked.r) << 0));
    return(Result);
}

// COULDDO(chowie): Try to use this!
// RESOURCE: https://gist.github.com/d7samurai/f98cb2aa30a6d73e62a65a376d24c6da
// NOTE(from d7sam): Storing argb color in various compact forms, either
// as uint32 or packed into an __m128i, where I had to multply alpha
// values from nested containers and it was beneficial to do it
// in-place, as bytes, without extracting to float and repacking
// normalized byte multiplication:
// range [0, 255] maps to [0.0, 1.0]
// examples:
// 0xff * 0xff = 0xff   (255 * 255 = 255)
// 0xff * 0x7f = 0x7f   (255 * 127 = 127)
// 0x7f * 0x7f = 0x3f   (127 * 127 =  63)
// 0x01 * 0xff = 0x01   (  1 * 255 =   1)
// 0x01 * 0x7f = 0x00   (  1 * 127 =   0) 
internal u8
D7samNormalisedMul(u8 A, u8 B)
{
    return (((u16)A + 1)*B) >> 8;
}

//
// Triangle Number
//

inline u32
TriangleNumber(u32 Value)
{
    u32 Result = (Value*(Value + 1) / 2);
    return(Result);
}

inline u64
TriangleNumber64(u64 Value)
{
    u64 Result = (Value*(Value + 1) / 2);
    return(Result);
}

// RESOURCE(mason remaley): https://gamesbymason.com/2020/03/30/symmetric-matrices/
// NOTE(chowie): For symmetric tables/matrix
inline u32
TriangleNumberMat(u32 Value)
{
    u32 Result = Value + TriangleNumber(Value);
    return(Result);
}

inline u64
TriangleNumberMat64(u64 Value)
{
    u64 Result = Value + TriangleNumber64(Value);
    return(Result);
}

// RESOURCE(mason remaley): https://gamesbymason.com/2020/03/30/symmetric-matrices/
// f(x,y) = (x + (y)(y+1)/2), x = low/column, y = high/triangle
// NOTE(chowie): For asymmetric tables/matrix
inline u32
TriangleNumberMat(v2u Value)
{
    u32 Result = Value.x + TriangleNumber(Value.y);
    return(Result);
}

inline u64
TriangleNumberMat64(v2u64 Value)
{
    u64 Result = Value.x + TriangleNumber64(Value.y);
    return(Result);
}

// RESOURCE(): https://stackoverflow.com/questions/2913215/fastest-method-to-define-whether-a-number-is-a-triangular-number
inline f32
IsTriangleNumber(u32 Value)
{
    f32 Result = (Sqrt(8*(f32)Value + 1) - 1)/2;
    return(Result);
}

// COULDDO(chowie): Could I not delay "-1)/2" later until after
// FloorF64toU64?, then don't need CurrentTriangleNumber? Yes you can,
// but I don't understand how to simplify everything.
inline f64
IsTriangleNumber64(u64 Value)
{
    f64 Result = (Sqrt(8*(f64)Value + 1) - 1)/2;
    return(Result);
}

inline u16
GetPairwiseRow16(u32 Ordinal)
{
    f32 Row = IsTriangleNumber(Ordinal);
    u16 Result = FloorF32ToU16(Row); // STUDY(chowie): New technique I observed to quickly get the row!
    return(Result);
}

inline u32
GetPairwiseRow32(u32 Ordinal)
{
    f32 Row = IsTriangleNumber(Ordinal);
    u32 Result = FloorF32ToU32(Row); // STUDY(chowie): New technique I observed to quickly get the row!
    return(Result);
}

inline u64
GetPairwiseRow64(u64 Ordinal)
{
    f64 Row = IsTriangleNumber64(Ordinal);
    u64 Result = FloorF64ToU64(Row); // STUDY(chowie): New technique I observed to quickly get the row!
    return(Result);
}

#define RUINENGLASS_MATH_H
#endif
