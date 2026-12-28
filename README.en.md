# SpaceZ-3D-Native

English | [简体中文](README.md)

A native 3D C++20 physics engine core: collision detection (broad-phase BVH / narrow-phase GJK-EPA / continuous detection / raycasting), constraint solving (island splitting, solve pairs, contact points), scene objects (Transform / Collider / Rigidbody), memory management, and SIMD math infrastructure.

The project builds two targets: the static library `SpaceZ_Core` (all sources under `Core/`) and the console executable `SpaceZ-3D-Native.exe` (the `Debug/` entry point + linking `SpaceZ_Core`). 64-bit builds only; primarily built with MSVC + CMake (CMake ≥ 3.25); the CMake scripts also provide the corresponding compiler flags for GCC/Clang.

> **Unity integration**: see [README_unity.en.md](README_unity.en.md) (repository `unity` branch: <https://github.com/Mono-Ling/SpaceZ-3D-Native/tree/unity>). It describes how `UnityPlugin/` exports the core as the Unity native plug-in library `SpaceZ_3D_Native.dll`, covering the plug-in layout, exported interfaces, ABI layout and lifecycle conventions; for real hook-ups of the reserved kernel interfaces (§5) in the plug-in, see README_unity.en.md §3.1 and §5.1.

## 1. Core Architecture

SpaceZ-3D-Native is a rigid-body physics engine core that is single-threaded at the public API boundary and multi-threaded internally. It is layered top-down as "system facade → objects → collision pipeline → solver → infrastructure": upper layers depend on lower layers, and the infrastructure never depends back on the business logic.

```
System        PhySystem (facade) / PhyInterface (interface implementation)
              Holds: object table, dirty set, broad-phase BVHTree, collision pair buffer, solver, thread pool
    ↓
Object        Rigidbody / Collider(Box·Sphere·Capsule·Convex) / Transform
              Pure data + self-integration (Step / StepTransform)
    ↓
Collision     BroadPhase : BVHTree (incremental AABB tree)
              NarrowPhase: GJK → EPA → ContactManifold; ContinuousDetect(TOI); Raycast
              Convex / Geometry(Bound·Polyhedron·Ray·Simplex) / Info(LayerMask·CollisionInfo·RayHit)
    ↓
Solver        PhySolver : collision requests → IslandDivider (union-find connected islands)
              → SolverBody object pool → SolvePair multi-iteration solving → write back to rigid bodies
    ↓
Framework     Container(HandleMap/HandleSet/Pool/UnionFindSet) · Math · SIMD
              Memory(MemoryManager) · Thread(ThreadPool) · Debug · Handle
```

| Layer | Key Types | Responsibilities |
| --- | --- | --- |
| System facade | `PhySystem` | Single public entry point: create/destroy rigid bodies and colliders, set properties, `Step(dt)`, queries (Raycast/RayAll/Linecast/Overlap*), collision events (Enter/Stay/Exit) |
| Objects | `Rigidbody`, `Collider`, `Transform` | Rigid bodies store mass/inertia, velocities and damping and perform their own integration (semi-implicit Euler: positions first, then velocities); colliders store shape and local transform, and `BakeConvexState()` bakes them into the convex state used by narrow phase |
| Broad phase | `Collision::BVHTree` | AABB hierarchical bounding volume tree; incrementally syncs dirty objects and continuous-detection objects, outputs candidate collision pairs |
| Narrow phase | `GJK` / `EPA` / `ContactManifold` / `ContinuousDetect` / `Raycast` | Convex intersection tests, penetration depth and contact manifold; continuous detection computes TOI; ray and overlap queries |
| Solver | `Solver::PhySolver` | Takes collision requests, copies participating rigid bodies into `SolverBody` (allocated from an object pool), splits into islands by connectivity, iteratively solves contact constraints, and writes the results back to the rigid bodies at the end |
| Infrastructure | `Framework/*` | Handle containers, custom heap memory management, math library, SIMD wrappers, thread pool, debug logging |

### Per-frame pipeline (`PhySystem::Step`)

1. Clear the dirty-body set and the visibility flags of the collision pair buffer.
2. Split `dt` into `subStep` sub-steps, executed one by one:
   - **CCD phase** (up to `MAX_CCD_ITERATION = 16` rounds): filter candidate pairs containing continuous-detection bodies → `ContinuousDetect` to find TOI → `TransformStep` / `BodyStep` advance to the earliest TOI → generate and solve collision requests for contacts at that moment; the remaining time budget continues to advance until exhausted.
   - **Discrete phase**: `DiscreteCollisionStep` syncs the broad phase, then runs "broad-phase candidate → `GJK` → `EPA` → `ContactManifold`" in parallel, followed by a unified solve.
   - Solve results are written back to the rigid bodies' positions/rotations/velocities, marking objects dirty and syncing their dynamic colliders.
3. After the sub-steps, reset force accumulators; `SyncTransform()` syncs dirty objects into the broad phase (including refreshing continuous-detection structures); `DiffExitPairs()` produces Exit events based on whether pairs remain visible this frame.
4. Collision events are exposed through `CollisionPairBuffer`: newly appearing pairs are Enter, persistent ones are Stay, disappearing ones are Exit; `ForeachDirtyBodies` hands the pose and velocity changes of rigid bodies this frame to the host.

## 2. Physics System Interface

The public interface is centered in `Core/System/PhySystem.h` (implementation spread across `PhyInterface.cpp`, `PhyEngine.cpp`, `PhyObject.cpp`). Objects are referenced by handles: `RigidbodyHandle = Handle<Rigidbody>`, `ColliderHandle = Handle<Collider>`. Handles carry a generation, so old handles to destroyed objects mismatch and are treated as invalid. Do not call `Step` and queries concurrently on the same instance.

### 2.1 Lifecycle

| Interface | Description |
| --- | --- |
| `RigidbodyHandle CreateBody()` | Creates a rigid body (defaults: `mass=1`, `inertia=(1,1,1)`, `useGravity=true`, `linearDrag=0`, `angularDrag=0.05`); returns `null` on failure |
| `ColliderHandle CreateCollider(ColliderType type)` | `Box` / `Sphere` / `Capsule`; invalid types return `null` with a warning. New colliders default to `layer=LayerMask::Default` (=1), `collisionMode=Discrete`, with static/dynamic friction and restitution 0 |
| `bool DestroyBody(handle)` | Deletes the rigid body and cascades deletion to all colliders attached to it, along with their broad-phase / continuous-detection registrations |
| `bool DestroyCollider(handle)` | Deletes a single collider and clears its references in the broad phase, continuous detection, and the dirty set |
| `void SetColliderBody(collider, body)` | Attaches the collider to a rigid body (with the body's Transform as parent); if `body` is invalid or `null`, the collider degrades to a static collider |

### 2.2 Property Configuration

| Interface | Description |
| --- | --- |
| `SetBodyProperty(handle, mass, inertia, useGravity, lDrag, aDrag)` | `mass` / `inertia` are clamped to a lower bound of `Epsilon`; `lDrag` / `aDrag` are clamped to `[0, 1]` |
| `SetVelocity(handle, lv, av)` | Directly sets linear velocity and angular velocity |
| `SetColliderProperty(handle, sf, df, e)` | Static friction / dynamic friction ≥ 0, restitution clamped to `[0, 1]` |
| `SetColliderCollision(handle, layer, mode)` | Sets `LayerMask` and `CollisionMode` (`Discrete` / `Continuous`); marks dirty only when the value changes |
| `SetBoxCollider(handle, halfSize)` / `SetSphereCollider(handle, r)` / `SetCapsuleCollider(handle, r, h)` | Half extents / radius / radius and cylinder height; arguments take absolute values |
| `SetTransform(body, pos, rot, scale)` | Sets the rigid body's local pose and marks all attached colliders dirty |
| `SetLocalTransform(collider, pos, rot, scale)` | Sets the collider's local transform relative to its parent body (world pose if it has no parent) |
| `AddForce(handle, force, mode)` / `AddTorque(handle, torque, mode)` | `ForceMode::Impulse` changes velocity immediately; `ForceMode::Sustain` accumulates into force / torque, integrated over the next frame and cleared at the end of `Step` (call every frame for continuous force) |

### 2.3 Stepping and Synchronization

| Interface | Description |
| --- | --- |
| `void Step(float dt)` | Advances one frame; returns immediately if `dt <= 0`. In order: clear the dirty set and visibility flags → split into sub-steps by the constructor parameter `subStep` (CCD iteration + discrete collision + constraint solve) → reset forces → `SyncTransform()` → `DiffExitPairs()` |
| `void SyncTransform()` | Writes dirty colliders into the broad phase (discrete bounding-box updates; swept bounding-box refresh for continuous-detection colliders) and maintains the continuous-detection set; can be called standalone, and is also triggered inside `Step` |

### 2.4 Queries

| Interface | Description |
| --- | --- |
| `Raycast(origin, dir, maxDis, layer)` | Returns the closest hit `{ColliderHandle, RayHit}`; `{ColliderHandle::null, {}}` if no hit; returns empty directly if `dir` is a zero vector or `maxDis < 0` |
| `RayAll(origin, dir, maxDis, layer)` | Returns all hits sorted by `RayHit.distance` ascending |
| `Linecast(start, end, layer)` | Whether the segment `[start, end]` is blocked by any collider; returns `false` if start and end coincide |
| `OverlapBox(center, halfSize, rot, layer)` | Oriented-box overlap query; returns the list of hit collider handles |
| `OverlapSphere(center, radius, layer)` | Sphere overlap query |
| `OverlapCapsule(center, radius, height, rot, layer)` | Capsule overlap query |

Query interfaces are `const` and use `ThreadPool` internally to filter broad-phase candidates with narrow phase in parallel; when hits are equidistant, or for Overlap result lists, the ordering is unspecified.

### 2.5 Events and Read-back

| Interface | Description |
| --- | --- |
| `int DirtyBodyCount() const` | Number of rigid bodies that changed this frame |
| `ForeachDirtyBodies(func)` | Callback `(handle, position, rotation, linearV, angularV)` for the host to write back poses and velocities |
| `const CollisionPairBuffer& CollisionBuffer() const` | Collision event buffer, read via `EnterPairsCount/StayPairsCount/ExitPairsCount` and `ForeachEnterPairs/ForeachStayPairs/ForeachExitPairs`: Enter = newly appeared this frame, Stay = still present, Exit = disappeared |

### 2.6 Usage Notes

- **Static vs. dynamic**: A collider not attached to a rigid body is static (it only acts as the other side in solving and does not integrate); a rigid body has no separate "static" switch — attaching a collider to a body makes it driven by the body. `CollisionMode::Continuous` only takes effect for colliders attached to a rigid body; a static collider set to `Continuous` is still treated as discrete.
- **Invalid handles are silent**: `Set*` / `Add*` return immediately on invalid, destroyed, or type-mismatched handles; `Destroy*` returns `false`; no exceptions are thrown; out-of-range arguments are clamped by the interface (see 2.2).
- **When changes take effect**: Property and shape modifications write to the object immediately; modifications involving spatial position only mark dirty, and the broad phase updates on the next `Step()` or `SyncTransform()`. Therefore, calling `Raycast` / `Overlap*` immediately after moving objects will hit stale broad-phase data — sync first or complete a frame before querying.

### 2.7 Minimal Example

```cpp
using namespace SpaceZ_3D;

PhySystem sys(4, 8);                              // 4 sub-steps, 8 solver iterations

// Static ground: a collider not attached to a rigid body
ColliderHandle ground = sys.CreateCollider(ColliderType::Box);
sys.SetBoxCollider(ground, {50.0f, 1.0f, 50.0f});
sys.SetLocalTransform(ground, {0.0f, -1.0f, 0.0f}, Math::Quaternion::identity, {1.0f, 1.0f, 1.0f});
sys.SetColliderProperty(ground, 0.5f, 0.4f, 0.0f);

// Dynamic sphere
RigidbodyHandle ball = sys.CreateBody();
sys.SetTransform(ball, {0.0f, 5.0f, 0.0f}, Math::Quaternion::identity, {1.0f, 1.0f, 1.0f});
ColliderHandle ballCol = sys.CreateCollider(ColliderType::Sphere);
sys.SetSphereCollider(ballCol, 0.5f);
sys.SetColliderBody(ballCol, ball);

// Forces: Sustain accumulates per frame, Impulse changes velocity immediately
sys.AddForce(ball, {0.0f, 0.0f, 1.0f}, ForceMode::Sustain);
sys.AddForce(ball, {0.0f, 3.0f, 0.0f}, ForceMode::Impulse);

sys.Step(1.0f / 60.0f);                           // Step syncs the broad phase internally

// Read pose / velocity changes this frame and write back to host nodes
sys.ForeachDirtyBodies([](const RigidbodyHandle&, const Math::Vector3&,
                          const Math::Quaternion&, const Math::Vector3&, const Math::Vector3&) {});

// Collision events: Enter = new this frame, Stay = persistent, Exit = disappeared
const CollisionPairBuffer& events = sys.CollisionBuffer();
events.ForeachEnterPairs([](const Collision::CollisionObj&, const std::vector<Collision::CollisionInfo>&) {});

// Query
auto hit = sys.Raycast({0.0f, 10.0f, 0.0f}, {0.0f, -1.0f, 0.0f}, 100.0f, Collision::LayerMask::All);
```

## 3. Project Layout

```
SpaceZ-3D-Native/
├─ CMakeLists.txt          Top-level build: target definitions, common compile options, source collection
├─ cmake/
│  └─ SpaceZSimd.cmake     SIMD baseline selection and macro export (INTERFACE target SpaceZ_Simd)
├─ .tools/
│  └─ build.bat            Unified build entry (configure + build / clean / wipe)
├─ Core/                   Platform-independent core code -> static library SpaceZ_Core
│  ├─ Framework/           Infrastructure
│  │  ├─ Handle.h              Strongly-typed index handle (id + generation)
│  │  ├─ Container/            HandleMap / HandleSet / UnionFindSet / Pool (ObjectPool, PoolPtr)
│  │  ├─ Hash/                 HashCode / GetHashCode
│  │  ├─ Debug/                Debug logging, ToString
│  │  ├─ Math/                 Math, Vector3/4, Matrix4x4, Quaternion, SolidGeometry
│  │  ├─ Memory/               MemoryManager family (Header/Page/Node/Tree/TreePool/Interface), NativeAllocator, DynamicHeap
│  │  ├─ SIMD/                 SIMD.h dispatch, float4 / float4x4 vector wrappers
│  │  └─ Thread/               ThreadPool
│  ├─ Collision/           Collision and geometry
│  │  ├─ BroadPhase/           BVHTree / BVHNode / BVHObject / BVHTreeQuery
│  │  ├─ Convex/               Box / Sphere / Capsule / Convex solids
│  │  ├─ Geometry/             Bound / Polyhedron / Ray / Simplex
│  │  ├─ Info/                 CollisionInfo / CollisionPair / BroadCollisionPair / CollisionObj / LayerMask / RayHit
│  │  └─ NarrowPhase/          NarrowPhase (GJK/EPA), ContinuousDetect, Raycast, ConvexState / ContinuousConvexState
│  ├─ Object/              Scene objects
│  │  └─ Transform / Collider / ConvexCollider / Rigidbody / PhyObject and enums (ColliderType / CollisionMode / ForceMode)
│  ├─ Solver/              Solver
│  │  └─ IslandDivider / PhySolver / SolvePair / SolveCollisionPoint / SolverBody and request structs
│  └─ System/              Engine facade and system layer
│     └─ PhyEngine / PhyInterface / PhySystem / ObjectManager / CollisionPairBuffer
├─ Debug/                  Console debug entry point -> SpaceZ-3D-Native.exe
│  └─ Main.cpp
└─ .build/                 Build tree (GENERATED, not checked in)
```

### 3.1 Build Organization

- **Source collection**: `Core/` and `Debug/` each use recursive `GLOB_RECURSE` (`CONFIGURE_DEPENDS`), excluding any directory starting with a dot (so `.build`, `.tools`, `.vs` are never picked up). The two directories are collected and compiled independently, sharing no intermediate files.
- **Common options pushed down**: All compile definitions and options are attached to `INTERFACE` targets linked by both `SpaceZ_Core` and `SpaceZ-3D-Native`, so the library and its consumers use the same macros and SIMD baseline:
  - `SpaceZ_BuildOptions`: language standard, warnings, platform macros, Debug/Release macros, `SPACEZ_FAST_MATH` / `SPACEZ_WARNINGS_AS_ERRORS`, etc.
  - `SpaceZ_Simd`: created by `cmake/SpaceZSimd.cmake`, exporting flags such as `/arch:*`, `-mavx*` and macros `SPACEZ_SIMD_*` / `SPACEZ_HAS_*`.
- **Include base**: The project root is the include path; includes are always written as `#include <Core/Framework/SIMD/SIMD.h>`.
- **Output layout** (all under `.build/`; multi-config generators get a `<Config>` subdirectory):

  | Artifact | Path |
  | --- | --- |
  | Static library | `.build\lib\<Config>\SpaceZ_Core.lib` |
  | Executable | `.build\bin\<Config>\SpaceZ-3D-Native.exe` |
  | Object files / compile PDBs | `.build\CMakeFiles\...`, `.build\pdb` |

### 3.2 Building

```bat
.tools\build.bat [debug|release|relwithdebinfo|clean|wipe] [SIMD]
```

- Defaults to `debug` + the cached SIMD tier; `clean` deletes outputs while keeping the cache, `wipe` deletes the entire `.build`.
- `SIMD`: `NONE | SSE2 | AVX | AVX2 (default) | AVX512 | NATIVE`; if omitted, the cached value is kept; can also be overridden via the environment variables `SPACEZ_SIMD` and `SPACEZ_GENERATOR`.
- `build.bat` does not call `vcvars64.bat`/`vsdevcmd`; the Visual Studio generator injects the environment through MSBuild itself. The script is kept pure ASCII, with long comments placed in the CMake files.

### 3.3 CMake Options

| Option | Default | Purpose |
| --- | --- | --- |
| `SPACEZ_SIMD` | `AVX2` | Global SIMD baseline tier: `NONE/SSE2/AVX/AVX2/AVX512/NATIVE` |
| `SPACEZ_SIMD_ALLOW_FALLBACK` | `ON` | Fall back to a lower tier with a warning when the compiler does not support the requested tier; `OFF` makes it an error |
| `SPACEZ_FAST_MATH` | `OFF` | Enables `/fp:fast` (GCC: `-ffast-math`). Faster, but breaks IEEE semantics and bit-level determinism |
| `SPACEZ_WARNINGS_AS_ERRORS` | `OFF` | Warnings as errors: MSVC `/WX`, GCC/Clang `-Werror` |
| `SPACEZ_LTO` | `ON` | Enables `/GL + /LTCG` for optimized configurations (Release/RelWithDebInfo/MinSizeRel) to allow cross-TU inlining (Vector/Matrix operators are defined in `.cpp` files). Disabled in Debug to preserve breakpoints and call stacks |

### 3.4 Code Conventions

- Namespace `SpaceZ_3D` (submodules such as `SpaceZ_3D::SIMD`, `SpaceZ_3D::Memory`).
- Types/functions use PascalCase (`TryAdd`, `Contains`), private members are prefixed with `_`; template implementations live in same-named `.tpp` files included at the end of the corresponding `.h`.
- Sources are UTF-8 (with Chinese comments), compiled by MSVC with `/utf-8`; files are saved with CRLF.
- Unified tolerance `Math::Epsilon = 1e-5` (absolute tolerance, no scale normalization).
- Scale uses magnitude semantics only; negative-scale mirroring is out of scope.

## 4. Conditional Compilation Macros

The conditional compilation points are as follows (configuration macros are injected by CMake; in-code branches exist only in `SIMD.h`, `float4.h`, and `DynamicHeap.cpp`), grouped by source.

### 4.1 Configuration / Debug Heap

| Macro | Defined by | Condition | Effect and impact |
| --- | --- | --- | --- |
| `_DEBUG` | `CMakeLists.txt` (`SpaceZ_BuildOptions`) | `Debug` configuration only | Debug configuration marker macro. Not referenced directly in current sources; reserved for future use |
| `AUTO_ENABLE_DEBUG_HEAP` | `CMakeLists.txt` (`SpaceZ_BuildOptions`) | `Debug` configuration only | Controls in `DynamicHeap.cpp` whether `EnableDynamicHeap()` is called automatically during static initialization, so global `new/delete` go through the custom `MemoryManager` from program start (see §5.1) |
| `NDEBUG` | `CMakeLists.txt` (`SpaceZ_BuildOptions`) | Non-`Debug` (Release / RelWithDebInfo / MinSizeRel) | Controls whether the debug heap code in `DynamicHeap.cpp` is compiled (`#ifndef NDEBUG`); in Release and similar configurations the custom debug heap and allocator interception are **not compiled at all**, see §5.1 |

> `ENABLE_DEBUG_HEAP` itself is a `constexpr bool` inside the file (not a macro), derived from `NDEBUG`: `true` in Debug, `false` otherwise. `EnableDynamicHeap/DisableDynamicHeap` return immediately via `if constexpr` in non-Debug builds.

### 4.2 SIMD Baseline (exported by `cmake/SpaceZSimd.cmake`)

`SPACEZ_SIMD` is a CMake cache variable; after selecting a tier, the `SpaceZ_Simd` interface target converts it into the macros below. Tier values: `NONE=0`, `SSE2=10`, `AVX=20`, `AVX2=30`, `AVX512=40`.

| Macro | Value | Effect and impact |
| --- | --- | --- |
| `SPACEZ_SIMD_LEVEL` | 0 / 10 / 20 / 30 / 40 | Numeric representation of the current tier, usable for comparisons like `#if SPACEZ_SIMD_LEVEL >= ...`. **Not defined** for the non-MSVC `NATIVE` tier |
| `SPACEZ_SIMD_TOKEN` | Bare token (e.g. `AVX2`) | Name token of the current tier, for stringification (`SPACEZ_STR(SPACEZ_SIMD_TOKEN)` → `"AVX2"`). Deliberately not a quoted string, so MSBuild launching cl directly does not swallow the quotes |
| `SPACEZ_SIMD_NATIVE` | `1` | Defined only when non-MSVC selects `NATIVE` (`-march=native`): the tier is decided by the compiler from the host CPU and cannot be mapped back to a number |
| `SPACEZ_HAS_SSE2` / `SPACEZ_HAS_AVX` / `SPACEZ_HAS_AVX2` / `SPACEZ_HAS_AVX512` | `1` | Defined when the current tier ≥ the corresponding ISA (including all lower tiers). `float4.h` uses `SPACEZ_HAS_AVX2` to select FMA instructions |
| `SPACEZ_SIMD_LEVEL_AVX2` / `SPACEZ_SIMD_LEVEL_AVX512` | `30` / `40` | Tier constants for comparisons (e.g. `#if SPACEZ_SIMD_LEVEL >= SPACEZ_SIMD_LEVEL_AVX2`) |
| `__SSE__` | no value | MSVC x64 does not define this predefined macro, so `SpaceZSimd.cmake` explicitly supplies it (the x64 ABI already guarantees SSE2), making `SIMD.h`'s check hit the X86 path on MSVC, consistent with GCC/Clang |

Compiler flags per tier (MSVC / GCC):

| Tier | MSVC | GCC/Clang |
| --- | --- | --- |
| `NONE` | none | none |
| `SSE2` | none (x64 includes SSE2 by default; `/arch:SSE2` triggers cl error D9002) | `-msse2` |
| `AVX` | `/arch:AVX` | `-mavx` |
| `AVX2` (default) | `/arch:AVX2` | `-mavx2 -mfma` |
| `AVX512` | `/arch:AVX512` | `-mavx512f -mavx512dq -mavx512bw -mavx512vl` |
| `NATIVE` | `/arch:AVX2` (MSVC has no `/arch:native`; always resolved to AVX2) | `-march=native` |

Additional notes:
- Under MSVC, `NATIVE` resolves to `AVX2`, so numeric tier macros such as `SPACEZ_SIMD_LEVEL` are still defined; only non-MSVC `NATIVE` has "only `SPACEZ_SIMD_NATIVE`, no numeric tier".
- When the requested tier is unsupported by the compiler and `SPACEZ_SIMD_ALLOW_FALLBACK=ON`, it falls back step by step to an available tier and rewrites the `SPACEZ_SIMD` cache value to the actual tier.

### 4.3 In-code SIMD Dispatch (`Core/Framework/SIMD/SIMD.h`, `float4.h`)

`SIMD.h` defines a set of three-way dispatch macros based on **compiler-predefined ISA macros** (`__SSE__` / `__AVX__` / `__AVX2__` / `__ARM_NEON`), deciding which header to include and which implementation `float4.h` uses:

| Macro | Condition | Effect and impact |
| --- | --- | --- |
| `SIMD_X86` | Any of `__SSE__`, `__AVX__`, `__AVX2__` is defined | Includes `<immintrin.h>`; `float4` = `__m128`, using SSE intrinsics (`_mm_*`) |
| `SIMD_ARM` | `__ARM_NEON` is defined | Includes `<arm_neon.h>`; `float4` = `float32x4_t`, using NEON intrinsics (`vld1q_f32` etc.) |
| `SIMD_FALLBACK` | None of the above | `#pragma message` notes that SIMD is unsupported, includes `<cmath>`; `float4` uses a pure scalar struct implementation |

- MSVC `cl` defines `__AVX__` / `__AVX2__` only for `/arch:AVX` and above, and never defines `__SSE__`; at the `NONE`/`SSE2` tiers, the `__SSE__` supplied by CMake makes `SIMD_X86` hit.
- Third-party macros are uniformly prefixed `SPACEZ_*`; `#if` in code does not directly depend on MSVC-private macros (`_MSC_VER` is not used in the sources).

### 4.4 Platform Compatibility Macros (WIN32, injected by CMake)

| Macro | Purpose |
| --- | --- |
| `NOMINMAX` | Suppresses the `min` / `max` macros of `windows.h`, preventing pollution of `std::min` / `std::max` |
| `WIN32_LEAN_AND_MEAN` | Trims `windows.h` to exclude rarely-used headers (such as winsock) |
| `_CRT_SECURE_NO_WARNINGS` | Disables MSVC CRT warnings for "unsafe" functions such as `strcpy` |
| `UNICODE` / `_UNICODE` | Makes Win32 APIs and CRT use the wide-character versions uniformly |

## 5. Reserved Kernel Interfaces

The kernel exposes three host/platform-related behaviors as registrable reserved interfaces: **debug heap switch**, **memory allocation hooks**, and **log callbacks**. `Debug/Main.cpp` currently registers no callbacks; the default behavior is: Debug builds have the debug heap enabled automatically via the CMake-injected `AUTO_ENABLE_DEBUG_HEAP`, and all logs are silent. A real hook-up example for all three interfaces is the Unity integration ([README_unity.en.md](README_unity.en.md) §3.1, §5.1); the notes at the end of each subsection below point to it.

### 5.1 Debug Heap: Enable / Disable

Declared in `Core/Framework/Memory/MemoryInterface.h`, implemented in `Core/Framework/Memory/DynamicHeap.cpp`:

```cpp
namespace SpaceZ_3D::Memory
{
    void EnableDynamicHeap();
    void DisableDynamicHeap();
}
```

| Interface | Purpose |
| --- | --- |
| `EnableDynamicHeap()` | Constructs the singleton `MemoryManager` (`g_memoryManager`) in static storage; once set, all global `operator new / new[]` in Debug builds allocate from the custom debug heap. Repeated calls log a warning and return |
| `DisableDynamicHeap()` | Destroys and reclaims that `MemoryManager`, setting `g_memoryManager` to null. Repeated calls log a warning and return |

- **Scope**: Debug builds only (where `NDEBUG` is not defined). `DynamicHeap.cpp` wraps the replacements of global `operator new / new[] / delete / delete[]` (including `align_val_t` aligned overloads) in `#ifndef NDEBUG`; in Release / RelWithDebInfo / MinSizeRel these two functions are empty implementations, and global `new/delete` use the standard heap.
- **Auto-enable**: Debug builds get `AUTO_ENABLE_DEBUG_HEAP` injected by CMake by default, and the static-initialization lambda in `DynamicHeap.cpp` calls `EnableDynamicHeap()` before `main`. For full manual control, remove that macro at configure time.
- **Precondition**: The replaced `operator new` throws `std::bad_alloc` directly if it sees `g_memoryManager == nullptr`. In Debug builds, either keep the debug heap enabled (the default auto-enable) or call `EnableDynamicHeap()` manually before using `new`. After `DisableDynamicHeap()`, `new/delete` must not be used anymore; only paths that do not go through global `operator new` are allowed (`Memory::Alloc`, stack objects, `SpaceZ_3D::string`, etc.).
- **Not intercepted**: Stack and static storage are unaffected; `SpaceZ_3D::string` uses `NativeAllocator<char>` (`malloc/free`) and does not go through the debug heap, so log strings can safely be used inside the heap. `operator delete` wraps its body in `try/catch`, converting release exceptions into error logs (`LogErrorFormat` / `LogErrorNotAlloc`) so they never escape from `delete`.
- **Example**: In Debug builds the Unity integration calls `EnableDynamicHeap()` in `UnityPluginLoad` and `DisableDynamicHeap()` in `UnityPluginUnload`, see [README_unity.en.md](README_unity.en.md) §3.1, §5.1.

### 5.2 Debug Heap Memory Allocation Interfaces

Two layers, both under `Core/Framework/Memory/`.

**(1) Low-level allocation interface** (`MemoryInterface.h`, `SpaceZ_3D::Memory`)

```cpp
using AllocFunc = void*(*)(std::size_t);
using FreeFunc  = void(*)(void*);

inline AllocFunc g_allocFuncPtr = NativeAlloc;  // defaults to std::malloc
inline FreeFunc  g_freeFuncPtr  = NativeFree;   // defaults to std::free

inline void* Alloc(std::size_t size);  // throws std::bad_alloc if g_allocFuncPtr is null
inline void  Free(void* ptr);          // ignored if g_freeFuncPtr is null
```

- `Memory::Alloc / Free` are thin wrappers over the function pointers: `MemoryManager::AllocPage` requesting pages and `MemoryManager` destruction releasing pages both go through them (`MemoryManager.cpp`). The host may replace `g_allocFuncPtr` / `g_freeFuncPtr` to take over this layer (platform heap, statistics, etc.).
- These hooks are unaffected by the debug heap; when replacing them, allocations and frees must come in pairs from the same pair of hooks, and the replacement must be done before the first page request.
- **Example**: In Debug builds the Unity integration points `g_allocFuncPtr` / `g_freeFuncPtr` at the `IUnityMemoryManager` bridge functions already during DLL static initialization, so page requests go through the Unity allocator, see [README_unity.en.md](README_unity.en.md) §3.1.

**(2) Debug heap manager** (`MemoryManager.h`, `SpaceZ_3D::Memory::MemoryManager`)

```cpp
class MemoryManager
{
public:
    MemoryManager();                                      // Creates the free-tree pool (MemoryTreePool)
    ~MemoryManager();                                     // Releases all requested pages (returned via Memory::Free)

    void* Alloc(std::size_t size);                        // size == 0 is treated as 1
    void  Free(void* ptr);                                // returns immediately if ptr == nullptr
    void* Alloc(std::size_t size, std::align_val_t al);   // aligned allocation
    void  Free(void* ptr, std::align_val_t al);           // aligned free
};
```

- `Alloc(size)`: `HEADER_SIZE + size` is rounded up to a multiple of `ALIGNMENT` (the default `new` alignment; `HEADER_SIZE` is `MemoryHeader` rounded up to `ALIGNMENT`, 32 bytes on x64). Allocation prefers the free tree cached by the current thread (a `thread_local` `MemoryTreePool::Ptr`, claimed from `MemoryTreePool` on first use or when invalidated); when the tree has no fitting block, `AllocPage` (at least 1024 bytes) opens a new page via `Memory::Alloc`, cuts out the needed block, and returns the remainder to that tree for merging. The block header stores `MemoryHeader{ALLOC_FLAG, allocSize, from}` (`flag` / block size / owning free tree); the user address after the header is returned.
- `Free(ptr)`: returns immediately for `nullptr`; steps back `HEADER_SIZE` to the `MemoryHeader` and verifies it, throwing `std::invalid_argument("[MemoryManager] Invalid pointer")` when `flag != ALLOC_FLAG` or `from` is null; then clears the flag and returns the block to the `from` tree recorded in the header (adjacent free blocks are merged). The return target is recorded at allocation time, so cross-thread frees are safe as well.
- Aligned overloads: `al` must be a power of two ≥ `alignof(void*)` (otherwise `std::bad_alloc` is thrown); internally allocates `al - 1 + sizeof(void*)` extra bytes and stores the raw block address in the pointer slot right before the user address, which `Free(ptr, al)` uses to recover the raw block.
- Thread safety: each thread holds its own free tree claimed from `MemoryTreePool` (cached as `thread_local`, returned to the pool when the `Ptr` is destroyed); within a tree, `Alloc / Free / Clear` are guarded by its own `_mutex`. New page requests are guarded by `_allocatorMutex`, and claiming / returning trees in the pool by `MemoryTreePool::_mutex`. Can be called across threads.
- Usually not called directly: with the debug heap enabled, `new/delete` go through it automatically. The explicit interface is for hosts that own a `MemoryManager` themselves and bypass global `new` (see examples).

**Examples**

```cpp
using namespace SpaceZ_3D;

// 1) Optional: replace the low-level allocation hooks (must happen before the first page request)
Memory::g_allocFuncPtr = [](std::size_t n) -> void* { return std::malloc(n); };
Memory::g_freeFuncPtr  = [](void* p) { std::free(p); };

// 2) Enable the debug heap (Debug builds; already auto-enabled by AUTO_ENABLE_DEBUG_HEAP)
Memory::EnableDynamicHeap();

auto* arr = new int[16];   // this allocation goes to the debug heap
delete[] arr;

// 3) Disable before exit: new / delete must not be used afterwards
Memory::DisableDynamicHeap();
```

```cpp
// Holding a MemoryManager explicitly (independent of the global switch, thread-safe)
SpaceZ_3D::Memory::MemoryManager mgr;
void* raw = mgr.Alloc(64);                                       // for higher alignment:
void* aligned = mgr.Alloc(64, std::align_val_t{32});
mgr.Free(aligned, std::align_val_t{32});
mgr.Free(raw);
```

### 5.3 Logging Interface

Declared in `Core/Framework/Debug/Debug.h`, template implementations in `Debug.tpp`, formatting depends on `ToString.h / ToString.tpp`, namespace `SpaceZ_3D::Debug`.

**(1) Callback registration**

```cpp
using LogFunc = void(*)(const char* msg);
inline LogFunc g_log        = nullptr;   // normal log
inline LogFunc g_logWarning = nullptr;   // warning
inline LogFunc g_logError   = nullptr;   // error
```

- All three callbacks default to `nullptr`; when unregistered, logs at that level are silently dropped (only a single null check is performed).
- Callbacks must be plain functions or captureless lambdas, receiving a `'\0'`-terminated C string; the library appends neither newlines nor prefixes, and level differentiation is up to the host in its own callbacks.
- **Example**: In Debug builds the Unity integration points `g_log` / `g_logWarning` / `g_logError` at the functions that forward to `IUnityLog` in `UnityPluginLoad`, see [README_unity.en.md](README_unity.en.md) §3.1, §5.1.

```cpp
#include <Core/Framework/Debug/Debug.h>

int main()
{
    SpaceZ_3D::Debug::g_log        = [](const char* msg) { std::fputs(msg, stdout); std::fputc('\n', stdout); };
    SpaceZ_3D::Debug::g_logWarning = [](const char* msg) { std::fprintf(stderr, "[WARN] %s\n", msg); };
    SpaceZ_3D::Debug::g_logError   = [](const char* msg) { std::fprintf(stderr, "[ERROR] %s\n", msg); };
    // ...
}
```

**(2) Output interfaces**

| Interface | Description |
| --- | --- |
| `Log(msg)` / `LogWarning(msg)` / `LogError(msg)` | Converts a `ToStringable` argument into a `SpaceZ_3D::string` via `ToString` and dispatches it; `string` has a specialized overload (empty strings are not output); non-formattable types are `= delete`d on the template, causing a compile error |
| `LogFormat(args...)` / `LogWarningFormat(args...)` / `LogErrorFormat(args...)` | `ToString`s each argument and concatenates them directly into one message (no separator, no printf placeholders, at least 1 argument), then outputs it |
| `LogNotAlloc(msg)` / `LogWarningNotAlloc(msg)` / `LogErrorNotAlloc(msg)` | Passes the `const char*` directly to the callback with no allocation; intended for paths where allocation is unsafe, such as allocator internals and destructor exceptions |

**(3) Formattable types (`ToStringable`)**

- Integers and floating point (other than `bool`): converted via `std::to_chars`;
- `bool`: outputs `"true"` / `"false"`;
- `Handle<T>`: outputs `[id, generation]`;
- `Math::Vector3`, `Math::Vector4`, `Math::Matrix4x4`, `Math::Quaternion`: dedicated specializations;
- Any type constructible from `SpaceZ_3D::string` (e.g. `const char*` and other string literals / string types).

**(4) Notes**

- Log strings are allocated by `NativeAllocator` and do not go through global `operator new`, so they are safe to call inside the debug heap; the release-exception path in `DynamicHeap.cpp` uses `LogErrorFormat` / `LogErrorNotAlloc` precisely to avoid re-entering the allocator when it has already failed.
- Callbacks are held in global variables; replacing or nulling them is not thread-safe — in multi-threaded scenarios, set them once at startup.
- Logging interfaces only dispatch and never throw; kernel internals (`BVHTree`, `IslandDivider`, `PhySolver`, `ThreadPool`, `PhyObject`, etc.) report abnormal states via `LogError` / `LogErrorFormat` / `LogWarning`; if the host registers no callbacks, these messages are silently dropped.
