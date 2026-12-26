# SpaceZ-3D-Native Unity Plug-in

English | [简体中文](README_unity.md)

> This document belongs to the repository's `unity` branch: <https://github.com/Mono-Ling/SpaceZ-3D-Native/tree/unity>. For the core engine documentation see [README.en.md](https://github.com/Mono-Ling/SpaceZ-3D-Native/blob/main/README.en.md) (reserved kernel interfaces in its §5, real hook-ups in this plug-in in §3.1 and §5.1 below).

`UnityPlugin/` exports the `Core/` physics engine as a Unity native plug-in dynamic library **`SpaceZ_3D_Native.dll`** (Windows x64) via a C ABI, for Unity-side C# to call through P/Invoke; it also hooks into Unity's logging (`IUnityLog`), Profiler (`IUnityProfiler`) and memory management (`IUnityMemoryManager`) interfaces. Core physics semantics (object model, step pipeline, queries, parameter clamping, silent invalid handles, etc.) are described in [README.en.md](README.en.md) §2; this document covers the plug-in's organization, build, lifecycle conventions, ABI layout and exported interfaces.

The export surface has 35 symbols in total: 33 engine / object / query / buffer interfaces + `UnityPluginLoad` / `UnityPluginUnload`. All are `extern "C"` with no C++ name mangling; parameters and return values are all POD structs, handles or `NativeArray`, and no STL objects cross the DLL boundary. Only 64-bit builds are supported; CMake reports an error directly for 32-bit.

## 1. Module Layout

```
C# (P/Invoke) ──► EXPORT_INTERFACE exported functions (UnityPlugin/Export/) ──► g_phySystem (SpaceZ_3D::PhySystem) ──► SpaceZ_Core
                         │
                         └─ Buffer/  NativeArray and BufferSet handle pool
Unity host ──► UnityPluginLoad / UnityPluginUnload ──► OnLoad / OnUnload action tables (logging / Profiler / buffer pool / Unity memory management)
```

| Path | Responsibility |
| --- | --- |
| `UnityPlugin/Export/ExportInterface.h` | Global singleton pointer `g_phySystem`, export macro `EXPORT_INTERFACE` (`extern "C" __declspec(dllexport)`), exception guard macro `TRY_CATCH_DEBUG` |
| `UnityPlugin/Export/PhyEngine.cpp` | Engine lifecycle and stepping (`Start` / `Stop` / `Step` / `SyncTransform`), frame data read-back (`DirtyBodies` / `EnterCollisions` / `StayCollisions` / `ExitCollisions`) |
| `UnityPlugin/Export/PhyObject.cpp` | Object lifecycle (create / destroy / attach) and batched property, transform, shape and force setters |
| `UnityPlugin/Export/SpaceQuery.cpp` | `Raycast` / `RayAll` / `Linecast` / `OverlapBox` / `OverlapSphere` / `OverlapCapsule` |
| `UnityPlugin/Export/NativeBuffer.cpp` | `CreateBuffer` / `DestroyBuffer` / `ContainsBuffer` |
| `UnityPlugin/Export/Data/` | Cross-ABI structs: `HandlePair`, `BodyProperty`, `BodyState`, `BodyVelocity`, `ColliderProperty`, `ColliderCollision`, `Force`, `Transform` |
| `UnityPlugin/Buffer/` | `NativeArray` (`_ptr` / `_size` / `_handle`) and the `BufferSet` native buffer handle pool |
| `UnityPlugin/Launcher/` | `UnityPluginLoad` / `UnityPluginUnload` entry points and the `Action` callback table that runs by priority and clears after a single invocation |
| `UnityPlugin/Memory/` | Debug only: `IUnityMemoryManager` bridge and `EnableDynamicHeap()` |
| `UnityPlugin/Debug/` | Debug only: forwards Core log callbacks to `IUnityLog` |
| `UnityPlugin/Profiler/` | Debug only: Unity Profiler marker wrapper, including deferred re-creation for markers that failed to be created before load |
| `UnityPlugin/IUnity*.h` | Unity native plug-in interface definitions (`IUnityInterface.h` / `IUnityLog.h` / `IUnityMemoryManager.h` / `IUnityProfiler.h`, original text under the Unity Companion License); see the [Native plug-in APIs](https://docs.unity3d.com/Manual/NativePluginInterface.html) docs ([Logging](https://docs.unity.com/en-us/engine/6000.7/manual/programming-environment/plug-ins/native-plugin-interface/low-level-native-plugin-logging), [Memory manager](https://docs.unity.com/en-us/engine/6000.7/manual/programming-environment/plug-ins/native-plugin-interface/low-level-native-plugin-memory-manager-api), [Profiling](https://docs.unity.com/en-us/engine/6000.7/manual/programming-environment/plug-ins/native-plugin-interface/low-level-native-plugin-profiler)) |

## 2. Exported Interfaces

Declarations are uniformly `EXPORT_INTERFACE return-type name(params)`, i.e. `extern "C" __declspec(dllexport)`; on x64 there is no name mangling, so they correspond one-to-one with the C# `[DllImport("SpaceZ_3D_Native")]` function names. The C signatures below omit the `SpaceZ_3D::` / `SpaceZ_3D::Collision::` / `SpaceZ_3D::Math::` namespace prefixes; `HandlePair<THandle, TData>` is defined in `UnityPlugin/Export/Data/HandlePair.h`, `TransformData<T>` is a local alias in `PhyObject.cpp`, equivalent to `HandlePair<T, Transform>`; `NativeArray` is defined in `UnityPlugin/Buffer/NativeArray.h`.

Core semantics follow [README.en.md](README.en.md) §2 (out-of-range arguments are clamped by the core, invalid or destroyed handles are silently ignored, the distinction between static colliders and dynamic rigid bodies, `Continuous` only takes effect on colliders attached to a rigid body, etc.); only the export layer's behavioral contracts are listed below. Template types in the C++ signatures (`HandlePair<...>`, `TransformData<T>`) are layout-equivalent only; the C# side declares its own non-generic mirror structs per §8.

### 2.1 Engine Control (`Export/PhyEngine.cpp`)

| Exported signature | Description |
| --- | --- |
| `void Start(int subStep, int iteration)` | Creates and stores the `PhySystem` (sub-step count, solver iteration count; the core clamps both to ≥ 1). If already started, logs a warning and keeps the existing instance; if allocation/construction fails, the system stays null. |
| `void Stop()` | Destroys the current `PhySystem`; a no-op if not started or called repeatedly. Does not affect the `NativeArray` buffer pool. |
| `void Step(float dt)` | Advances one frame; no-op if not started or `dt <= 0`. Carries the Profiler marker `SpaceZ-3D-Native Step`. |
| `void SyncTransform()` | Syncs dirty colliders into the broad phase and refreshes the continuous-detection structures; no-op if not started. Carries the marker `SpaceZ-3D-Native SyncTransform`. |
| `void DirtyBodies(NativeArray& arr)` | Outputs `DirtyBodyState[]` (NativeArray), element `HandlePair<Rigidbody, BodyState>` (rigid body handle + position / rotation / linear velocity / angular velocity): a snapshot of the rigid bodies that changed during the latest `Step`. `arr` is cleared first; outputs an empty array if there is no system / no changes / failure. |
| `void EnterCollisions(NativeArray& arr)` | Outputs `CollisionData[]` (NativeArray), element `{CollisionObj, NativeArray}` with the inner array being `CollisionInfo[]` (NativeArray): collision pairs newly appearing in the latest `Step`. |
| `void StayCollisions(NativeArray& arr)` | Outputs `CollisionData[]` (NativeArray): collision pairs still present in the latest `Step`. |
| `void ExitCollisions(NativeArray& arr)` | Outputs `CollisionObj[]` (NativeArray): collision pairs that disappeared in the latest `Step` (no contact point info). |

### 2.2 Object Lifecycle (`Export/PhyObject.cpp`)

| Exported signature | Description |
| --- | --- |
| `void CreateBody(RigidbodyHandle& handle)` | Outputs a new rigid body handle; outputs `Handle::null` (`id = -1, generation = 0`) if not started / on failure. |
| `void CreateCollider(ColliderType type, ColliderHandle& handle)` | Outputs a new collider handle (`Box` / `Sphere` / `Capsule`); an invalid type returns `null` from the core with a warning; outputs `null` if not started / on failure. |
| `bool DestroyBody(const RigidbodyHandle& handle)` | Deletes the rigid body and cascades deletion to attached colliders; returns `false` if not started or the handle is invalid. |
| `bool DestroyCollider(const ColliderHandle& handle)` | Deletes a single collider; returns `false` if not started or the handle is invalid. |
| `void SetColliderBody(const ColliderHandle& handle, const RigidbodyHandle& body)` | Attaches the collider to the rigid body; if `body` is invalid or `null`, the collider degrades to a static collider. |

### 2.3 Batched Property Setters (`Export/PhyObject.cpp`)

Common batching rules: return immediately when `g_phySystem` is null, `arr == nullptr` or `size == 0`; otherwise call the corresponding core interface element by element. If individual handles in the array are invalid, the core silently skips those elements without affecting the rest of the batch; an exception midway through the loop terminates the whole batch (remaining elements are not processed) and logs an error.

| Exported signature | Element layout / Description |
| --- | --- |
| `void SetBodiesProperty(BodyProperty* arr, unsigned long long size)` | Element: `{ handle, mass, inertia, useGravity, linearDrag, angularDrag }` → `SetBodyProperty`. |
| `void SetBodiesVelocity(BodyVelocity* arr, unsigned long long size)` | Element: `{ handle, linearVelocity, angularVelocity }` → `SetVelocity`. |
| `void SetCollidersProperty(ColliderProperty* arr, unsigned long long size)` | Element: `{ handle, staticFriction, dynamicFriction, elasticity }` → `SetColliderProperty`. |
| `void SetCollidersCollision(ColliderCollision* arr, unsigned long long size)` | Element: `{ handle, layer, collisionMode }` → `SetColliderCollision`. |
| `void SetBodiesTransform(TransformData<Rigidbody>* arr, unsigned long long size)` | Element: `{ handle, { position, rotation, scale } }` → `SetTransform` (rigid body local pose). |
| `void SetCollidersLocalTransform(TransformData<Collider>* arr, unsigned long long size)` | Element: `{ handle, { position, rotation, scale } }` → `SetLocalTransform` (local transform relative to the parent rigid body). |
| `void SetBoxColliders(HandlePair<Collider, Vector3>* arr, unsigned long long size)` | Element: `{ handle, halfSize }` → `SetBoxCollider`. |
| `void SetSphereColliders(HandlePair<Collider, float>* arr, unsigned long long size)` | Element: `{ handle, radius }` → `SetSphereCollider`. |
| `void SetCapsuleColliders(HandlePair<Collider, std::pair<float, float>>* arr, unsigned long long size)` | Element: `{ handle, { radius, height } }`, with `data.first` as radius and `data.second` as cylinder height → `SetCapsuleCollider`. |
| `void AddForces(Force* forces, unsigned long long size)` | Element: `{ handle, force, mode }` → `AddForce`. |
| `void AddTorques(Force* torques, unsigned long long size)` | Reuses the `Force` struct: the `force` field is the torque vector and `mode` is the same as in `AddForce` → `AddTorque`. |

### 2.4 Queries (`Export/SpaceQuery.cpp`)

All queries are `const`-semantics snapshots: the output `NativeArray` is a newly heap-allocated copy and `RayHitData` is written out by value; both are independent of the engine's internal data. Each function carries a Profiler marker of the same name (`SpaceZ-3D-Native Raycast`, etc.).

| Exported signature | Description |
| --- | --- |
| `bool Raycast(Vector3 origin, Vector3 dir, float maxDis, HandlePair<Collider, RayHit>& hit, LayerMask layer)` | Closest hit: on success writes `hit` (collider handle + `{ distance, point, normal }`) and returns `true`. Returns `false` with `hit` left at its defaults (null handle, `distance = -1`, `point` / `normal` zero) if no system / no hit / exception. **Note that `hit` precedes `layer`**. |
| `void RayAll(Vector3 origin, Vector3 dir, float maxDis, LayerMask layer, NativeArray& arr)` | Outputs `RayHitData[]` (NativeArray), element `HandlePair<Collider, RayHit>`, sorted by `RayHit.distance` ascending; outputs an empty array when nothing is hit. |
| `bool Linecast(Vector3 start, Vector3 end, LayerMask layer)` | Whether the segment `[start, end]` is blocked by any matching collider; returns `false` if not started / start and end coincide / nothing blocks. |
| `void OverlapBox(Vector3 center, Vector3 halfSize, Quaternion rot, LayerMask layer, NativeArray& arr)` | Outputs the `ColliderHandle[]` (NativeArray) overlapping the oriented box; outputs an empty array when nothing overlaps. |
| `void OverlapSphere(Vector3 center, float radius, LayerMask layer, NativeArray& arr)` | Outputs the `ColliderHandle[]` (NativeArray) overlapping the sphere. |
| `void OverlapCapsule(Vector3 center, float radius, float height, Quaternion rot, LayerMask layer, NativeArray& arr)` | Outputs the `ColliderHandle[]` (NativeArray) overlapping the capsule. |

The ordering of equidistant hits and of overlap lists is unspecified (same as README.en.md §2.4).

### 2.5 Native Buffers (`Export/NativeBuffer.cpp`)

| Exported signature | Description |
| --- | --- |
| `void CreateBuffer(unsigned long long bytes, NativeArray& buffer)` | Allocates a native buffer of `bytes` bytes; outputs an empty array (`buffer` is zeroed first) when `bytes == 0`, the plug-in is not loaded (`BufferSet` uninitialized) or allocation fails. On success `buffer._size == bytes` (**byte count**). |
| `void DestroyBuffer(NativeArray& buffer)` | Releases the buffer and removes its handle from the pool; a no-op for an empty array or an already released buffer. **Does not zero** the caller's `NativeArray` fields; the buffer must not be dereferenced after release. |
| `bool ContainsBuffer(const NativeArray& buffer)` | Whether the handle of `buffer` is currently still registered in the pool; returns `false` for an empty array, an already released buffer, or when the plug-in is not loaded. |

### 2.6 Unity Entry Points (`Launcher/Launcher.cpp`)

| Exported signature | Description |
| --- | --- |
| `void UnityPluginLoad(IUnityInterfaces* unityInterfaces)` | Called by Unity when loading the plug-in: invokes the `OnLoad()` callbacks by priority (see §5.1), then clears the callback table. |
| `void UnityPluginUnload()` | Called by Unity before unloading the plug-in: invokes the `OnUnload()` callbacks by priority, then clears the table. |

## 3. Deploying to Unity

- Place the `SpaceZ_3D_Native.dll` of the matching configuration into the Unity project; see the Unity documentation [Import and configure plug-ins](https://docs.unity3d.com/Manual/PluginInspector.html) for placement and import settings.
- For breakpoint debugging, copy `SpaceZ_3D_Native.pdb` from the same directory as well; to step into the core static library, you also need `UnityPlugin\build\temp\lib\Debug\SpaceZ_Core.pdb` from the build tree.
- **Debug DLLs use the debug CRT (`/MDd`) and enable `_DEBUG`-only behavior** (logging / Profiler / Unity memory hookup), requiring the debug VC++ runtime on the machine; suitable for local Editor debugging. **Release Players should use the Release DLL** (`/MD`, no debug CRT required, LTO inlining active).

### 3.1 Unity Integration and Where to View Performance Data in Debug Builds

Debug DLLs (`_DEBUG`) additionally hook logging, Profiler and memory into Unity; Release DLLs do not have the following capabilities:

| Capability | Debug build | Release build |
| --- | --- | --- |
| Logging | Core `Debug::g_log / g_logWarning / g_logError` point to the `UnityPlugin::Debug` forwarding functions and output via `IUnityLog->Log(type, message, file, line)`; dropped when `IUnityLog` cannot be obtained | Not registered, Core callbacks stay at their default `nullptr`; `UnityPlugin::Debug` functions are short-circuited to no-ops by `NDEBUG_RETURN`, all logs are silent |
| Memory | `Memory::g_allocFuncPtr / g_freeFuncPtr` point to the Unity bridge functions as early as the static initialization phase of DLL load; after `UnityPluginLoad` obtains `IUnityMemoryManager` it creates the allocator and calls `EnableDynamicHeap()`, so global `operator new/delete` and `NativeArray`'s `::operator new/delete` go through the debug heap to the Unity allocator | Allocation hooks are not replaced and the debug heap is not enabled; `Memory::` and global `new/delete` all use the original standard heap |
| Profiler | Enabled, markers below; valid until `UnityPluginUnload` | Not created, not sampled (short-circuited by `NDEBUG_RETURN`) |
| Exception logging | Exceptions caught by `TRY_CATCH_DEBUG` in the export layer are visible via error logs | The same catch chain is silent |

- **Memory**: the bridged area / object names are `SpaceZ-3D` / `Debug Heap`, with allocation/release going through `IUnityMemoryManager::Allocate / Deallocate`. If `IUnityMemoryManager` cannot be obtained at load time, the debug heap is not enabled while the allocation hooks still point to the bridge functions — in that case `Memory::Alloc` throws `std::bad_alloc` directly and `Memory::Free` is a no-op; if the manager is available but `CreateAllocator` returns null, the debug heap is enabled as usual, yet every `Memory::Alloc` still throws `std::bad_alloc` because the allocator is null. `NativeArray` allocates and releases through the debug heap too, so `UnityPluginLoad` must complete before creating buffers.
- **Profiler**: 8 fixed markers, category `kUnityProfilerCategoryPhysics`, flags `kUnityProfilerMarkerFlagDefault`:
  `SpaceZ-3D-Native Step`, `SpaceZ-3D-Native SyncTransform`, `SpaceZ-3D-Native Raycast`, `SpaceZ-3D-Native RayAll`, `SpaceZ-3D-Native Linecast`, `SpaceZ-3D-Native OverlapBox`, `SpaceZ-3D-Native OverlapSphere`, `SpaceZ-3D-Native OverlapCapsule`.
  Markers are created during static initialization; if `IUnityProfiler` is unavailable at that time or `IsAvailable()` is 0, the names are recorded and re-created together by `DelayCreate` in `UnityPluginLoad`. When the interface is unavailable or a marker is invalid, `BeginSample / EndSample` are skipped directly.
- **Profiler granularity**: `Step`, `SyncTransform` and the 6 query functions each wrap their function body in a `TempProfilerMarker` (RAII); the setter batch interfaces carry no markers.

Performance data is all viewed inside the Unity Editor; these data do not exist in Release builds:

| Data | Where to view | Notes |
| --- | --- | --- |
| CPU time | **CPU Usage** module of `Window > Analysis > Profiler`: filter the Hierarchy view by the `Physics` category, or search for `SpaceZ-3D-Native` directly | The 8 markers listed above; `Step` covers all core stepping time, each query gets its own span |
| Native memory | The Profiler's **Memory** module, or the Memory Profiler package; look up by allocator `SpaceZ-3D` (area) / `Debug Heap` (object) | Once the debug heap is enabled, allocations from `NativeArray` and global `operator new / delete` are attributed to this allocator; without the debug heap they go back to the standard heap |
| Logs / exceptions | Unity **Console** window | Core logs and exceptions caught by `TRY_CATCH_DEBUG` are output via `IUnityLog`, with prefixes such as `[Export PhyEngine]`, `[Buffer]` |

- Reference docs: [Profiler window](https://docs.unity3d.com/Manual/ProfilerWindow.html), [Memory Profiler package](https://docs.unity3d.com/Packages/com.unity.memoryprofiler@latest), [Native plug-in APIs (Profiling / memory management / logging)](https://docs.unity3d.com/Manual/NativePluginInterface.html).

## 4. Build and Artifacts

```powershell
powershell -ExecutionPolicy Bypass -File .tools\build-unity.ps1 -Config debug
powershell -ExecutionPolicy Bypass -File .tools\build-unity.ps1 -Config release
powershell -ExecutionPolicy Bypass -File .tools\build-unity.ps1 -Config release -Clean
```

- `-Config` defaults to `debug`, valid values `debug` / `release`; `-Clean` deletes `UnityPlugin\build\temp` before configure, performing a fresh configure and full rebuild.
- The script is only a thin shim over CMake: first `cmake -S <root> -B UnityPlugin\build\temp` (appending `-A x64` when the cache does not exist), then `cmake --build UnityPlugin\build\temp --config Debug|Release --target SpaceZ_3D_Native --parallel`. All compile/link options live in `CMakeLists.txt` and `cmake\SpaceZSimd.cmake`.

| Artifact | Path | Notes |
| --- | --- | --- |
| Debug DLL | `UnityPlugin\build\debug\SpaceZ_3D_Native.dll` | `/MDd` + `_DEBUG`; `SpaceZ_3D_Native.pdb` in the same directory |
| Release DLL | `UnityPlugin\build\release\SpaceZ_3D_Native.dll` | `/MD` + `NDEBUG`; optimized configurations enable LTO |
| Build tree | `UnityPlugin\build\temp\` | CMake cache, obj, import lib, `SpaceZ_Core` intermediates and pdb; GENERATED, not checked in |

CMake-side key points (target definition in the "UnityPlugin" section of `CMakeLists.txt`):

- **Source collection**: recursively collects `*.cpp` / `*.cc` / `*.cxx` under `UnityPlugin/`, excluding dot-prefixed directories and `UnityPlugin/build/`; `CONFIGURE_DEPENDS` is not enabled here (to avoid repeated reconfigure triggered by compiler-probe `.cpp` files in the build tree); added or removed source files are picked up because the script re-configures every time.
- **Target and linking**: `add_library(SpaceZ_3D_Native SHARED ...)`, PUBLIC dependencies `SpaceZ_BuildOptions` and `SpaceZ_Simd`, linking the static library via `$<LINK_LIBRARY:WHOLE_ARCHIVE,SpaceZ_Core>` — guaranteeing that all target files of `SpaceZ_Core` enter the DLL (Release's `/OPT:REF` still strips genuinely unreferenced functions).
- **Runtime library and macros**: global `CMAKE_MSVC_RUNTIME_LIBRARY` makes Debug use `/MDd` and other configurations `/MD`; `SpaceZ_BuildOptions` injects `_DEBUG` in Debug and `NDEBUG` in non-Debug.
- **LTO**: when `SPACEZ_LTO=ON` (default) and the toolchain supports IPO, `SpaceZ_Core`, the exe and the plug-in DLL are configured together: off in Debug, on in Release / RelWithDebInfo / MinSizeRel (`/GL` + `/LTCG`).
- **Other options as global**: `SPACEZ_SIMD` (default `AVX2`), `SPACEZ_SIMD_ALLOW_FALLBACK`, `SPACEZ_FAST_MATH`, `SPACEZ_WARNINGS_AS_ERRORS` apply to both the plug-in and the core, see [README.en.md](README.en.md) §3.3.
- **Output directory**: `RUNTIME_OUTPUT_DIRECTORY` / `LIBRARY_OUTPUT_DIRECTORY` use the generator expression `$<LOWER_CASE:$<CONFIG>>`, landing in `UnityPlugin\build\debug` and `UnityPlugin\build\release`; MSVC's link-time pdb sits in the same directory as the DLL.

## 5. Plug-in Lifecycle

### 5.1 Unity Entry Points and Callback Priority

`Launcher/Launcher.cpp` exports the two Unity-convention entry points: `UnityPluginLoad(IUnityInterfaces*)` and `UnityPluginUnload()`. The plug-in modules register actions in the two `Action` callback tables via `OnLoad() / OnUnload()`; actions are invoked in ascending `priority` order (`std::stable_sort`) and the table is **`Clear()`ed immediately after invocation**: each entry point takes effect only once per DLL load cycle, and repeated `UnityPluginLoad` calls will not initialize any module again.

| Module | Action | Priority | Builds | Behavior |
| --- | --- | --- | --- | --- |
| Memory | `LoadUnityMemory` | -10 | Debug | `Get<IUnityMemoryManager>()`, `CreateAllocator("SpaceZ-3D", "Debug Heap")`, and `EnableDynamicHeap()` |
| Debug | `LoadUnityLog` | 0 | Debug | `Get<IUnityLog>()`, point `SpaceZ_3D::Debug::g_log / g_logWarning / g_logError` to the Unity forwarding functions |
| Profiler | `LoadUnityProfiler` | 0 | Debug | `Get<IUnityProfiler>()` |
| Buffer | `InitBuffer` | 10 | All | Create `BufferSet` (`NativeArray` handle pool) |
| Profiler | `DelayCreate` | 10 | Debug | Re-create markers whose `CreateMarker` failed before load |
| Buffer | `DestroyBuffer` (unload hook) | -10 | All | If `BufferSet` is non-empty, logs the `[Buffer] 缓冲区泄露` error (visible via Unity logs in Debug), releases each residual buffer with `::operator delete`, then destroys the pool |
| Debug | `UnloadUnityLog` | 0 | Debug | Clears the `IUnityLog` pointer |
| Profiler | `UnloadUnityProfiler` | 0 | Debug | Clears the `IUnityProfiler` pointer |
| Memory | `UnloadUnityMemory` | 10 | Debug | `DisableDynamicHeap()`, `DestroyAllocator`, clears the pointer |

Execution order: on load Memory(-10) → Debug / Profiler(0) → Buffer / DelayCreate(10); on unload Buffer(-10) → Debug / Profiler(0) → Memory(10). Thus when residual buffers are reclaimed during unload, the logging interface and the debug heap are still valid, and the debug heap is shut down only at the very last step. Each module's load function returns immediately without initialization when `unityInterfaces == nullptr`, but the callback table is still cleared following the `Invoke` then `Clear` rule.

If the host loads the DLL outside Unity (`UnityPluginLoad` not called), `BufferSet` stays uninitialized: export functions requiring `NativeArray` output — `DirtyBodies / EnterCollisions / StayCollisions / ExitCollisions / RayAll / Overlap* / CreateBuffer` — fail while allocating buffers and keep empty arrays (in Debug builds `TRY_CATCH_DEBUG` catches `[Buffer] 缓冲区未初始化`, but `IUnityLog` has not been obtained yet at that point, so the log is discarded). Interfaces not depending on `NativeArray` behave differently by build configuration:

- **Release DLL**: global `operator new/delete` is not hooked; `Start / Step / SyncTransform` and the array-free `Raycast / Linecast` work as usual (object creation, property setters and `Raycast` are verified usable); only frame data and array queries that depend on `NativeArray` output get no results.
- **Debug DLL**: `g_memoryManager` is only established after `LoadUnityMemory` calls `EnableDynamicHeap()`, while the Debug build's global `operator new` has already been replaced by `DynamicHeap.cpp` — without `UnityPluginLoad`, `new PhySystem` inside `Start()` throws `std::bad_alloc`, which is caught by `TRY_CATCH_DEBUG`, leaving `g_phySystem` null, after which all engine and object interfaces are no-ops. Therefore the Debug DLL must have Unity call `UnityPluginLoad` before any exported interface is used.

### 5.2 Physics System Lifecycle

- There is only one global `g_phySystem`: `Start(subStep, iteration)` creates the `PhySystem` on the heap (`subStep` / `iteration` are clamped to ≥ 1 by the core), and `Stop()` destroys it and nulls it. Objects, their colliders, the broad phase, the solver and internal buffers are all released with the `PhySystem` destructor.
- Repeated `Start` (system already exists): logs the warning `[Export PhyEngine] 重复启动物理系统` and keeps the existing instance without rebuilding. `Stop` is a no-op when not started or called repeatedly.
- The `NativeArray` buffer pool is **not** created or destroyed by `Start / Stop`: it is initialized in `UnityPluginLoad` and only reclaimed by `DestroyBuffer` or plug-in unload. Reading frame data after `Stop` yields empty arrays (the system is null).
- `Step(dt)`: `dt <= 0` returns directly in the core (does not clear the dirty set or recompute collision events); otherwise a full frame is executed. `DirtyBodies` / `EnterCollisions` / `StayCollisions` / `ExitCollisions` read the **result of the latest `Step`**: at the start of `Step` the dirty rigid body set and collision visibility flags are cleared, changed objects are marked during the frame, and `SyncTransform()` and `DiffExitPairs()` complete at the end; reading repeatedly before the next `Step` returns the same snapshots. Calling `SyncTransform()` alone does not clear the dirty set or produce events.
- Property and shape modifications are written to the object immediately; modifications involving spatial position only mark dirty, and are visible to `Raycast / Overlap*` only after the broad phase is synced by `Step()` or `SyncTransform()` (same as README.en.md §2.6).

### 5.3 Exceptions and Threading Boundaries

- Every export function first empties its output parameters (or defaults to returning `false`), and wraps its body in `TRY_CATCH_DEBUG`: catches `std::exception` and `...`, logging via `SpaceZ_3D::Debug::LogErrorFormat("[", title, "]", description, e.what())` (titles such as `Export PhyEngine`, `Export PhyObject`, `Export SpaceQuery`, `Export Buffer`). **C++ exceptions never cross the C ABI into Unity**; the C# side receives no managed exceptions, only default return values / empty output.
- The export layer adds no locking, consistent with the core's "single-threaded external calls" convention: all export functions are called sequentially on the same (main) thread; do not query or modify objects concurrently while `Step` is executing. Parallelism inside `Step` is provided by the core's `ThreadPool`.
- Logging and Profiler callbacks are triggered synchronously by Unity on the calling thread.

## 6. Data Layout (ABI Contract)

Cross-boundary structs in `UnityPlugin/Export/Data/` and `Core/` are laid out in field declaration order. The tables give the `sizeof` / `alignof` measured under Windows x64 / MSVC (default 8-byte natural alignment); C# mirror structs must match the field order and width (explicit `[StructLayout(LayoutKind.Sequential)]` is recommended).

### 6.1 Primitive Types

| Type | Definition | Size / Alignment | Notes |
| --- | --- | --- | --- |
| `Handle<T>` | `int _id; unsigned int _generation;` | 8 / 4 | Default `_id = -1, _generation = 0` is null; `RigidbodyHandle` / `ColliderHandle` share the layout |
| `Vector3` | `float x, y, z` | 12 / 4 | |
| `Quaternion` | `float x, y, z, w` | 16 / 4 | Default `(0,0,0,1)` |
| `LayerMask` | `unsigned long long layer` | 8 / 8 | `Null = 0`, `Default = 1`, `All = ~0ULL` |
| `ColliderType` | `enum class : int` | 4 / 4 | `Box = 0`, `Sphere = 1`, `Capsule = 2` |
| `CollisionMode` | `enum class : int` | 4 / 4 | `Discrete = 0`, `Continuous = 1` |
| `ForceMode` | `enum class : int` | 4 / 4 | `Impulse = 0`, `Sustain = 1` |
| `NativeArray` | `void* _ptr; unsigned long long _size; Handle _handle;` | 24 / 8 | Field offsets 0 / 8 / 16; meaning of `_size` see §7 |

### 6.2 Structs

| Struct | Fields (offsets) | Size / Alignment |
| --- | --- | --- |
| `Transform` | `position`(0), `rotation`(12), `scale`(28) | 40 / 4 |
| `BodyProperty` | `handle`(0), `mass`(8), `inertia`(12), `useGravity`(24, 1-byte bool), `linearDrag`(28), `angularDrag`(32) | 36 / 4 |
| `BodyState` | `position`(0), `rotation`(12), `linearVelocity`(28), `angularVelocity`(40) | 52 / 4 |
| `BodyVelocity` | `handle`(0), `linearVelocity`(8), `angularVelocity`(20) | 32 / 4 |
| `ColliderCollision` | `handle`(0), `layer`(8), `collisionMode`(16) | 24 / 8 |
| `ColliderProperty` | `handle`(0), `staticFriction`(8), `dynamicFriction`(12), `elasticity`(16) | 20 / 4 |
| `Force` | `handle`(0), `force`(8), `mode`(20) | 24 / 4 |
| `RayHit` | `distance`(0), `point`(4), `normal`(16) | 28 / 4 |
| `CollisionInfo` | `depth`(0), `point`(4), `normal`(16) | 28 / 4 |
| `CollisionObj` | `colliders`(0, two `Handle`s = 16 bytes), `bodies`(16, two `Handle`s = 16 bytes) | 32 / 4 |
| `HandlePair<THandle, TData>` | `handle`(0), `data`(8) | `8 + sizeof(TData)` / 4 (every instantiation aligns to 4) |
| `std::pair<CollisionObj, NativeArray>` | `first`(0), `second`(32) | 56 / 8 |

`Transform` here (and in §2) always means `UnityPlugin::Export::Transform` (the 40-byte POD `{position, rotation, scale}`), not the core's `SpaceZ_3D::Transform` class; `BodyProperty`, `Force`, `ColliderCollision`, etc. are likewise cross-ABI structs in the `UnityPlugin::Export` namespace.

### 6.3 Array Element Aliases (all output containers are NativeArray)

| Element type | Expansion | Size / Alignment | Used by |
| --- | --- | --- | --- |
| `DirtyBodyState` | `HandlePair<Rigidbody, BodyState>` | 60 / 4 | `DirtyBodies` |
| `TransformData<Rigidbody>` / `TransformData<Collider>` | `HandlePair<T, Transform>` | 48 / 4 | `SetBodiesTransform` / `SetCollidersLocalTransform` |
| `BoxData` | `HandlePair<Collider, Vector3>` | 20 / 4 | `SetBoxColliders` |
| `SphereData` | `HandlePair<Collider, float>` | 12 / 4 | `SetSphereColliders` |
| `CapsuleData` | `HandlePair<Collider, std::pair<float, float>>` | 16 / 4 | `SetCapsuleColliders` |
| `RayHitData` | `HandlePair<Collider, RayHit>` | 36 / 4 | `hit` of `Raycast`, `RayAll` |
| `CollisionData` | `std::pair<CollisionObj, NativeArray>` | 56 / 8 | `EnterCollisions` / `StayCollisions` |
| `CollisionObj` | see 6.2 | 32 / 4 | `ExitCollisions` |
| `ColliderHandle` | `Handle` | 8 / 4 | every `Overlap*` |
| `CollisionInfo` | `depth` / `point` / `normal` | 28 / 4 | inner array of `CollisionData.second` |

The table above lists array element types; every output array written as `T[]` is carried by a `NativeArray` (`_size` is the element count) and read as `T*` on the C# side. C# cannot mirror these C++ template elements with generic structs (.NET P/Invoke does not support generic types), so a separate non-generic struct must be declared for each instantiation as in §8.

Default construction semantics: `RayHit.distance = -1`, `CollisionInfo.depth = -1` (less than 0 means no valid contact / miss; `CollisionInfo`'s `operator bool` is equivalent to `depth > 0`); `Vector3` defaults to all zeros; `Quaternion` defaults to the identity quaternion; `CollisionObj` defaults to null handles.

## 7. `NativeArray` and Memory Ownership

`NativeArray` is the only variable-length container crossing the boundary in the export layer; its fields are `_ptr` (native memory address), `_size`, and `_handle` (registration handle in `BufferSet`). It should only be filled by export functions; mirror it by layout on the C# side (see §8), and do not hand-construct values with non-zero fields to pass to export functions.

- **Two meanings of `_size`**: in `CreateBuffer(bytes, buffer)`, `_size` is the **byte count**; the arrays returned by `DirtyBodies / EnterCollisions / StayCollisions / ExitCollisions / RayAll / Overlap*` are allocated by `CreateNativeArray<T>`, where `_size` is the **element count**. When reading elements, compute offsets by the corresponding element type (§6.3).
- **Ownership**: every `NativeArray` returned by an export function is a newly allocated copy (snapshot), and the caller must call `DestroyBuffer` for each non-empty array. Buffers are allocated by the DLL's `::operator new` (via the Unity allocator when in Debug with the debug heap enabled) and can only be freed with `DestroyBuffer`; conversely, buffers requested through `CreateBuffer` must not be freed by any other allocator.
- **Nested arrays**: each element of the outer array returned by `EnterCollisions` / `StayCollisions` is a `CollisionData`, whose `second` (offset 32) is an independent `NativeArray` (`CollisionInfo[]` (NativeArray)). You must **release each element's inner `NativeArray` first, then the outer array**; `ExitCollisions` returns only a single-level `CollisionObj[]` (NativeArray), and `RayAll`, `Overlap*`, `DirtyBodies` are single-level too.
- **Empty arrays**: on failure or when there is no data, an empty `{}` is output (`_ptr = nullptr`, `_size = 0`, null handle); `DestroyBuffer` is a no-op for it, so it can be called safely without special checks.
- **Post-release semantics**: `DestroyBuffer` removes the buffer from the pool and frees the memory, but **does not zero** the fields of the passed struct; calling `DestroyBuffer` again is a safe no-op, and `ContainsBuffer` returns `false`. After release, the old `_ptr` is dangling and must not be read or written.
- **Consequences of not releasing**: at plug-in unload, `DestroyBuffer` (priority -10) of `UnityPluginUnload` checks whether the pool is empty; if non-empty it logs the `[Buffer] 缓冲区泄露` error and reclaims each buffer with `::operator delete` before destroying the pool (otherwise native memory would leak after the DLL is unloaded).
- **Custom native blocks**: `CreateBuffer` only provides create / validate / release; the export layer currently has no interface taking a `NativeArray` as input. To read or write such buffers, access them directly on the C# side by `_ptr` and byte count `_size` (`Marshal.Copy` or `unsafe` pointers), and call `DestroyBuffer` when done.

## 8. C# Integration (Overview)

- **Calling**: deploy `SpaceZ_3D_Native.dll` per §3 and declare the exported functions with `DllImport("SpaceZ_3D_Native")` on the C# side; on x64 Windows, `CallingConvention.Cdecl` is equivalent to the platform default convention.
- **Struct mirroring**: mirror the field order, width and offsets of §6 as blittable structs using `StructLayout(LayoutKind.Sequential)` (no reference fields, no managed objects); `NativeArray._ptr` maps to `IntPtr` and `_size` to `ulong`. C++ `bool` is 1 byte: use `byte` for fields, and exported functions returning `bool` need `[return: MarshalAs(UnmanagedType.I1)]`. Placing them in a separate namespace is recommended to avoid name clashes with `UnityEngine.Vector3` / `UnityEngine.Transform` etc.
- **Templates are not mirrored**: `HandlePair<THandle, TData>` / `TransformData<T>` are only layout aliases; P/Invoke does not support generic types, so a separate non-generic struct must be declared per instantiation as in §6.3.
- **Parameter mapping**: `T&` → `out` / `ref`, `const T&` → `in`, `T* arr, unsigned long long size` → `unsafe` `T*` + `ulong`; enabling `unsafe` requires checking Allow 'unsafe' Code in the Assembly Definition.
- **Buffers and lifetime**: `NativeArray` is only filled by export functions; returned arrays are released by the caller with `DestroyBuffer` (including the nested-array rules, see §7); Unity calls `UnityPluginLoad` automatically before `Start`, so put `Step` at a single stepping point (e.g. `FixedUpdate`) and do not step repeatedly in the same frame or mix inconsistent `dt` values.

Official documentation:

- Microsoft Learn: [Platform Invoke (P/Invoke) overview](https://learn.microsoft.com/en-us/dotnet/standard/native-interop/pinvoke), [DllImportAttribute](https://learn.microsoft.com/en-us/dotnet/api/system.runtime.interopservices.dllimportattribute), [MarshalAsAttribute](https://learn.microsoft.com/en-us/dotnet/api/system.runtime.interopservices.marshalasattribute), [StructLayoutAttribute](https://learn.microsoft.com/en-us/dotnet/api/system.runtime.interopservices.structlayoutattribute), [unsafe keyword](https://learn.microsoft.com/en-us/dotnet/csharp/language-reference/keywords/unsafe)
- Unity documentation: [Native plug-ins](https://docs.unity3d.com/Manual/NativePlugins.html) (includes `DllImport` and managed / unmanaged data marshaling), [Native plug-in APIs](https://docs.unity3d.com/Manual/NativePluginInterface.html) (low-level native plug-in interfaces: Profiling / memory management / logging)
