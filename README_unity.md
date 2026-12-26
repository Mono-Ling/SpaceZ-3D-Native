# SpaceZ-3D-Native Unity 插件

简体中文 | [English](README_unity.en.md)

> 本文档属于仓库 `unity` 分支：<https://github.com/Mono-Ling/SpaceZ-3D-Native/tree/unity>；核心引擎文档见 [README.md](https://github.com/Mono-Ling/SpaceZ-3D-Native/blob/main/README.md)（内核预留接口见其 §5，本插件的实际接入见下文 §3.1、§5.1）。

`UnityPlugin/` 把 `Core/` 物理引擎以 C ABI 导出为 Unity 原生插件动态库 **`SpaceZ_3D_Native.dll`**（Windows x64），供 Unity 侧 C# 通过 P/Invoke 调用；并接入 Unity 的日志（`IUnityLog`）、Profiler（`IUnityProfiler`）与内存管理（`IUnityMemoryManager`）接口。核心物理语义（对象模型、步进管线、查询、参数钳制、无效句柄静默等）见 [README.md](README.md) §2，本文描述插件本身的组织、构建、生命周期约定、ABI 布局与导出接口。

导出面共 35 个符号：33 个引擎 / 对象 / 查询 / 缓冲接口 + `UnityPluginLoad` / `UnityPluginUnload`，全部 `extern "C"`、无 C++ 名称修饰；参数与返回值均为 POD 结构体、句柄或 `NativeArray`，不跨越 DLL 边界传递 STL 对象。仅支持 64 位构建，CMake 对 32 位直接报错。

## 1. 模块划分

```
C# (P/Invoke) ──► EXPORT_INTERFACE 导出函数（UnityPlugin/Export/） ──► g_phySystem（SpaceZ_3D::PhySystem） ──► SpaceZ_Core
                         │
                         └─ Buffer/  NativeArray 与 BufferSet 句柄池
Unity 宿主 ──► UnityPluginLoad / UnityPluginUnload ──► OnLoad / OnUnload 动作表（日志 / Profiler / 缓冲池 / Unity 内存管理）
```

| 路径 | 职责 |
| --- | --- |
| `UnityPlugin/Export/ExportInterface.h` | 全局单例指针 `g_phySystem`、导出宏 `EXPORT_INTERFACE`（`extern "C" __declspec(dllexport)`）、异常护栏宏 `TRY_CATCH_DEBUG` |
| `UnityPlugin/Export/PhyEngine.cpp` | 引擎生命周期与步进（`Start` / `Stop` / `Step` / `SyncTransform`）、帧数据回读（`DirtyBodies` / `EnterCollisions` / `StayCollisions` / `ExitCollisions`） |
| `UnityPlugin/Export/PhyObject.cpp` | 对象生命周期（创建 / 销毁 / 挂接）与批量属性、变换、形状、加力设置 |
| `UnityPlugin/Export/SpaceQuery.cpp` | `Raycast` / `RayAll` / `Linecast` / `OverlapBox` / `OverlapSphere` / `OverlapCapsule` |
| `UnityPlugin/Export/NativeBuffer.cpp` | `CreateBuffer` / `DestroyBuffer` / `ContainsBuffer` |
| `UnityPlugin/Export/Data/` | 跨 ABI 结构体：`HandlePair`、`BodyProperty`、`BodyState`、`BodyVelocity`、`ColliderProperty`、`ColliderCollision`、`Force`、`Transform` |
| `UnityPlugin/Buffer/` | `NativeArray`（`_ptr` / `_size` / `_handle`）与 `BufferSet` 原生缓冲句柄池 |
| `UnityPlugin/Launcher/` | `UnityPluginLoad` / `UnityPluginUnload` 入口与按优先级执行、一次性清空的 `Action` 回调表 |
| `UnityPlugin/Memory/` | 仅 Debug：`IUnityMemoryManager` 桥接与 `EnableDynamicHeap()` |
| `UnityPlugin/Debug/` | 仅 Debug：把 Core 日志回调转到 `IUnityLog` |
| `UnityPlugin/Profiler/` | 仅 Debug：Unity Profiler marker 封装，含加载前创建失败的延迟补建 |
| `UnityPlugin/IUnity*.h` | Unity 原生插件接口定义（`IUnityInterface.h` / `IUnityLog.h` / `IUnityMemoryManager.h` / `IUnityProfiler.h`，Unity Companion License 原文）；接口文档见 [Native plug-in APIs](https://docs.unity3d.com/Manual/NativePluginInterface.html)（[日志](https://docs.unity.com/en-us/engine/6000.7/manual/programming-environment/plug-ins/native-plugin-interface/low-level-native-plugin-logging)、[内存管理](https://docs.unity.com/en-us/engine/6000.7/manual/programming-environment/plug-ins/native-plugin-interface/low-level-native-plugin-memory-manager-api)、[Profiling](https://docs.unity.com/en-us/engine/6000.7/manual/programming-environment/plug-ins/native-plugin-interface/low-level-native-plugin-profiler)） |

## 2. 导出接口

声明统一为 `EXPORT_INTERFACE 返回类型 名称(参数)`，即 `extern "C" __declspec(dllexport)`；x64 下无符号修饰，与 C# `[DllImport("SpaceZ_3D_Native")]` 的函数名一一对应。下列 C 签名省略了 `SpaceZ_3D::` / `SpaceZ_3D::Collision::` / `SpaceZ_3D::Math::` 命名空间前缀；`HandlePair<THandle, TData>` 定义在 `UnityPlugin/Export/Data/HandlePair.h`，`TransformData<T>` 是 `PhyObject.cpp` 中的局部别名，等价于 `HandlePair<T, Transform>`；`NativeArray` 定义在 `UnityPlugin/Buffer/NativeArray.h`。

核心语义沿用 README §2（越界参数由核心钳制、无效或已销毁句柄静默忽略、静态碰撞体与动态刚体的区别、`Continuous` 只对挂在刚体上的碰撞体生效等），以下只列导出层的行为约定。C++ 签名中的模板类型（`HandlePair<...>`、`TransformData<T>`）只是布局等价；C# 侧按 §8 声明各自独立的非泛型镜像结构体。

### 2.1 引擎控制（`Export/PhyEngine.cpp`）

| 导出签名 | 说明 |
| --- | --- |
| `void Start(int subStep, int iteration)` | 创建并保存 `PhySystem`（子步数、求解迭代次数，核心钳制到 ≥ 1）。已启动时写警告日志并保留原实例；分配/构造失败时系统保持为空。 |
| `void Stop()` | 销毁当前 `PhySystem`；未启动或重复调用为空操作。不影响 `NativeArray` 缓冲池。 |
| `void Step(float dt)` | 推进一帧；未启动或 `dt <= 0` 无动作。带 Profiler marker `SpaceZ-3D-Native Step`。 |
| `void SyncTransform()` | 把脏碰撞体同步到宽相并刷新连续检测结构；未启动为空操作。带 marker `SpaceZ-3D-Native SyncTransform`。 |
| `void DirtyBodies(NativeArray& arr)` | 输出 `DirtyBodyState[]` (NativeArray)，元素 `HandlePair<Rigidbody, BodyState>`（刚体句柄 + 位置 / 旋转 / 线速度 / 角速度），为最近一次 `Step` 中发生变化的刚体快照。`arr` 先清空；无系统 / 无变化 / 失败时输出空数组。 |
| `void EnterCollisions(NativeArray& arr)` | 输出 `CollisionData[]` (NativeArray)，元素 `{CollisionObj, NativeArray}`，内层为 `CollisionInfo[]` (NativeArray)，最近一次 `Step` 新出现的碰撞对。 |
| `void StayCollisions(NativeArray& arr)` | 输出 `CollisionData[]` (NativeArray)，最近一次 `Step` 持续存在的碰撞对。 |
| `void ExitCollisions(NativeArray& arr)` | 输出 `CollisionObj[]` (NativeArray)，最近一次 `Step` 消失的碰撞对（无接触点信息）。 |

### 2.2 对象生命周期（`Export/PhyObject.cpp`）

| 导出签名 | 说明 |
| --- | --- |
| `void CreateBody(RigidbodyHandle& handle)` | 输出新刚体句柄；未启动 / 失败输出 `Handle::null`（`id = -1, generation = 0`）。 |
| `void CreateCollider(ColliderType type, ColliderHandle& handle)` | 输出新碰撞体句柄（`Box` / `Sphere` / `Capsule`）；非法类型由核心返回 `null` 并告警；未启动 / 失败输出 `null`。 |
| `bool DestroyBody(const RigidbodyHandle& handle)` | 删除刚体并级联删除挂接的碰撞体；未启动或无效句柄返回 `false`。 |
| `bool DestroyCollider(const ColliderHandle& handle)` | 删除单个碰撞体；未启动或无效句柄返回 `false`。 |
| `void SetColliderBody(const ColliderHandle& handle, const RigidbodyHandle& body)` | 把碰撞体挂到刚体；`body` 无效或为 `null` 时降级为静态碰撞体。 |

### 2.3 批量属性设置（`Export/PhyObject.cpp`）

批处理通用约定：`g_phySystem` 为空、`arr == nullptr` 或 `size == 0` 时直接返回；否则逐元素调用对应的核心接口。数组中个别句柄无效时由核心静默跳过该元素，不影响同批其他元素；循环中途出现异常会终止整批（剩余元素不处理）并记录错误。

| 导出签名 | 元素结构 / 说明 |
| --- | --- |
| `void SetBodiesProperty(BodyProperty* arr, unsigned long long size)` | 元素：`{ handle, mass, inertia, useGravity, linearDrag, angularDrag }` → `SetBodyProperty`。 |
| `void SetBodiesVelocity(BodyVelocity* arr, unsigned long long size)` | 元素：`{ handle, linearVelocity, angularVelocity }` → `SetVelocity`。 |
| `void SetCollidersProperty(ColliderProperty* arr, unsigned long long size)` | 元素：`{ handle, staticFriction, dynamicFriction, elasticity }` → `SetColliderProperty`。 |
| `void SetCollidersCollision(ColliderCollision* arr, unsigned long long size)` | 元素：`{ handle, layer, collisionMode }` → `SetColliderCollision`。 |
| `void SetBodiesTransform(TransformData<Rigidbody>* arr, unsigned long long size)` | 元素：`{ handle, { position, rotation, scale } }` → `SetTransform`（刚体本地位姿）。 |
| `void SetCollidersLocalTransform(TransformData<Collider>* arr, unsigned long long size)` | 元素：`{ handle, { position, rotation, scale } }` → `SetLocalTransform`（相对父刚体的局部变换）。 |
| `void SetBoxColliders(HandlePair<Collider, Vector3>* arr, unsigned long long size)` | 元素：`{ handle, halfSize }` → `SetBoxCollider`。 |
| `void SetSphereColliders(HandlePair<Collider, float>* arr, unsigned long long size)` | 元素：`{ handle, radius }` → `SetSphereCollider`。 |
| `void SetCapsuleColliders(HandlePair<Collider, std::pair<float, float>>* arr, unsigned long long size)` | 元素：`{ handle, { radius, height } }`，`data.first` 为半径、`data.second` 为柱高 → `SetCapsuleCollider`。 |
| `void AddForces(Force* forces, unsigned long long size)` | 元素：`{ handle, force, mode }` → `AddForce`。 |
| `void AddTorques(Force* torques, unsigned long long size)` | 复用 `Force` 结构，`force` 字段作为扭矩向量、`mode` 同 `AddForce` → `AddTorque`。 |

### 2.4 查询（`Export/SpaceQuery.cpp`）

查询均为 `const` 语义的快照：输出的 `NativeArray` 是堆上新分配的拷贝，`RayHitData` 按值写出，二者都与引擎内部数据独立；各函数带同名 Profiler marker（`SpaceZ-3D-Native Raycast` 等）。

| 导出签名 | 说明 |
| --- | --- |
| `bool Raycast(Vector3 origin, Vector3 dir, float maxDis, HandlePair<Collider, RayHit>& hit, LayerMask layer)` | 最近命中：成功写 `hit`（碰撞体句柄 + `{ distance, point, normal }`）并返回 `true`。无系统 / 无命中 / 异常返回 `false`，`hit` 为默认值（句柄 `null`、`distance = -1`、`point` / `normal` 为零）。**注意 `hit` 在 `layer` 之前**。 |
| `void RayAll(Vector3 origin, Vector3 dir, float maxDis, LayerMask layer, NativeArray& arr)` | 输出 `RayHitData[]` (NativeArray)，元素 `HandlePair<Collider, RayHit>`，按 `RayHit.distance` 升序；无命中输出空数组。 |
| `bool Linecast(Vector3 start, Vector3 end, LayerMask layer)` | 线段 `[start, end]` 是否被任何匹配碰撞体阻挡；未启动 / 起终点重合 / 无阻挡返回 `false`。 |
| `void OverlapBox(Vector3 center, Vector3 halfSize, Quaternion rot, LayerMask layer, NativeArray& arr)` | 输出旋转盒重叠的 `ColliderHandle[]` (NativeArray)；无命中输出空数组。 |
| `void OverlapSphere(Vector3 center, float radius, LayerMask layer, NativeArray& arr)` | 输出球重叠的 `ColliderHandle[]` (NativeArray)。 |
| `void OverlapCapsule(Vector3 center, float radius, float height, Quaternion rot, LayerMask layer, NativeArray& arr)` | 输出胶囊重叠的 `ColliderHandle[]` (NativeArray)。 |

等距命中与重叠列表的先后顺序不确定（同 README §2.4）。

### 2.5 原生缓冲（`Export/NativeBuffer.cpp`）

| 导出签名 | 说明 |
| --- | --- |
| `void CreateBuffer(unsigned long long bytes, NativeArray& buffer)` | 申请 `bytes` 字节原生缓冲；`bytes == 0`、插件未加载（`BufferSet` 未初始化）或分配失败时输出空数组（`buffer` 先清零）。成功后 `buffer._size == bytes`（**字节数**）。 |
| `void DestroyBuffer(NativeArray& buffer)` | 释放缓冲并把句柄从池中移除；空数组或已释放的缓冲为空操作。**不清零**调用方的 `NativeArray` 字段，释放后不可再解引用。 |
| `bool ContainsBuffer(const NativeArray& buffer)` | 判断 `buffer` 的句柄当前是否仍登记在池中；空数组、已释放、插件未加载返回 `false`。 |

### 2.6 Unity 入口（`Launcher/Launcher.cpp`）

| 导出签名 | 说明 |
| --- | --- |
| `void UnityPluginLoad(IUnityInterfaces* unityInterfaces)` | Unity 加载插件时调用：按优先级执行 `OnLoad()` 回调（见 §5.1），执行完清空回调表。 |
| `void UnityPluginUnload()` | Unity 卸载插件前调用：按优先级执行 `OnUnload()` 回调，执行完清空。 |

## 3. 部署到 Unity

- 把对应配置的 `SpaceZ_3D_Native.dll` 放入 Unity 工程，放置位置与导入配置见 Unity 文档 [Import and configure plug-ins](https://docs.unity3d.com/Manual/PluginInspector.html)。
- 需要断点调试时把同目录的 `SpaceZ_3D_Native.pdb` 一并拷入；要深入断点到核心静态库，还需构建树中的 `UnityPlugin\build\temp\lib\Debug\SpaceZ_Core.pdb`。
- **Debug DLL 使用调试 CRT（`/MDd`）并启用 `_DEBUG` 专属行为**（日志 / Profiler / Unity 内存接入），要求机器上有调试版 VC++ 运行库，适合本机 Editor 调试；**发布 Player 使用 Release DLL**（`/MD`，无需调试 CRT，LTO 内联生效）。

### 3.1 Debug 构建的 Unity 接入与性能数据查看位置

Debug DLL（`_DEBUG`）在 Unity 中额外执行日志、Profiler 与内存接入；Release DLL 不具备下列能力：

| 能力 | Debug 构建 | Release 构建 |
| --- | --- | --- |
| 日志 | Core `Debug::g_log / g_logWarning / g_logError` 指向 `UnityPlugin::Debug` 转发函数，经 `IUnityLog->Log(type, message, file, line)` 输出；取不到 `IUnityLog` 时丢弃 | 不注册，Core 回调保持默认 `nullptr`；`UnityPlugin::Debug` 的函数被 `NDEBUG_RETURN` 短路为空操作，日志全部静默 |
| 内存 | `Memory::g_allocFuncPtr / g_freeFuncPtr` 在 DLL 加载的静态初始化阶段即指向 Unity 桥接函数；`UnityPluginLoad` 取到 `IUnityMemoryManager` 后创建 allocator 并 `EnableDynamicHeap()`，全局 `operator new/delete` 及 `NativeArray` 的 `::operator new/delete` 经调试堆走 Unity allocator | 不替换分配钩子，不启用调试堆；`Memory::` 与全局 `new/delete` 均为原标准堆 |
| Profiler | 启用，marker 见下；`UnityPluginUnload` 前有效 | 不创建、不采样（`NDEBUG_RETURN` 短路） |
| 异常日志 | 导出层 `TRY_CATCH_DEBUG` 捕获的异常经错误日志可见 | 同一捕获链路静默 |

- **内存**：桥接的 area / object 名称为 `SpaceZ-3D` / `Debug Heap`，分配/释放通过 `IUnityMemoryManager::Allocate / Deallocate`。若加载时取不到 `IUnityMemoryManager`，调试堆不会启用，而分配钩子仍指向桥接函数——此时 `Memory::Alloc` 直接抛 `std::bad_alloc`，`Memory::Free` 为空操作；若管理器可用但 `CreateAllocator` 返回空，调试堆照常启用，但每次 `Memory::Alloc` 仍因 allocator 为空抛 `std::bad_alloc`。`NativeArray` 的分配与释放同走调试堆，所以必须先完成 `UnityPluginLoad` 再创建缓冲。
- **Profiler**：固定 8 个 marker，类别 `kUnityProfilerCategoryPhysics`、flags `kUnityProfilerMarkerFlagDefault`：
  `SpaceZ-3D-Native Step`、`SpaceZ-3D-Native SyncTransform`、`SpaceZ-3D-Native Raycast`、`SpaceZ-3D-Native RayAll`、`SpaceZ-3D-Native Linecast`、`SpaceZ-3D-Native OverlapBox`、`SpaceZ-3D-Native OverlapSphere`、`SpaceZ-3D-Native OverlapCapsule`。
  marker 在静态初始化阶段创建；若当时 `IUnityProfiler` 不可用或 `IsAvailable()` 为 0，则记下名字，等 `UnityPluginLoad` 的 `DelayCreate` 统一补建。接口不可用或 marker 无效时 `BeginSample / EndSample` 直接跳过。
- **Profiler 粒度**：`Step`、`SyncTransform` 与 6 个查询函数各自用 `TempProfilerMarker`（RAII）包住函数体；设置类批量接口不设 marker。

性能数据都在 Unity Editor 内查看，Release 构建不存在这些数据：

| 数据 | 查看位置 | 说明 |
| --- | --- | --- |
| CPU 耗时 | `Window > Analysis > Profiler` 的 **CPU Usage** 模块：Hierarchy 视图按 `Physics` 类别筛选，或直接搜索 `SpaceZ-3D-Native` | 即上列 8 个 marker；`Step` 覆盖核心步进全部耗时，查询各自一段 |
| 原生内存 | Profiler 的 **Memory** 模块，或 Memory Profiler 包；按分配器 `SpaceZ-3D`（area）/ `Debug Heap`（object）查找 | 调试堆启用后 `NativeArray` 与全局 `operator new / delete` 的分配量记在该分配器名下；未启用调试堆时回到标准堆 |
| 日志 / 异常 | Unity **Console** 窗口 | Core 日志与 `TRY_CATCH_DEBUG` 捕获的异常经 `IUnityLog` 输出，带 `[Export PhyEngine]`、`[Buffer]` 等前缀 |

- 参考文档：[Profiler 窗口](https://docs.unity3d.com/Manual/ProfilerWindow.html)、[Memory Profiler 包](https://docs.unity3d.com/Packages/com.unity.memoryprofiler@latest)、[原生插件 API（Profiling / 内存管理 / 日志）](https://docs.unity3d.com/Manual/NativePluginInterface.html)。

## 4. 构建与产物

```powershell
powershell -ExecutionPolicy Bypass -File .tools\build-unity.ps1 -Config debug
powershell -ExecutionPolicy Bypass -File .tools\build-unity.ps1 -Config release
powershell -ExecutionPolicy Bypass -File .tools\build-unity.ps1 -Config release -Clean
```

- `-Config` 默认 `debug`，取值 `debug` / `release`；`-Clean` 在 configure 前删除 `UnityPlugin\build\temp`，做一次全新配置与全量重编。
- 脚本只是 CMake 的薄壳：先 `cmake -S <根> -B UnityPlugin\build\temp`（缓存不存在时附加 `-A x64`），再 `cmake --build UnityPlugin\build\temp --config Debug|Release --target SpaceZ_3D_Native --parallel`。所有编译/链接选项都在 `CMakeLists.txt` 与 `cmake\SpaceZSimd.cmake` 中。

| 产物 | 路径 | 说明 |
| --- | --- | --- |
| Debug DLL | `UnityPlugin\build\debug\SpaceZ_3D_Native.dll` | `/MDd` + `_DEBUG`；同目录 `SpaceZ_3D_Native.pdb` |
| Release DLL | `UnityPlugin\build\release\SpaceZ_3D_Native.dll` | `/MD` + `NDEBUG`；优化配置启用 LTO |
| 构建树 | `UnityPlugin\build\temp\` | CMake 缓存、obj、import lib、`SpaceZ_Core` 中间文件与 pdb；GENERATED，不入库 |

CMake 侧要点（目标定义见 `CMakeLists.txt` 的「UnityPlugin」段）：

- **源码收集**：递归收集 `UnityPlugin/` 下的 `*.cpp` / `*.cc` / `*.cxx`，排除点号目录与 `UnityPlugin/build/`；此处不启用 `CONFIGURE_DEPENDS`（避免构建树里的编译器探测 `.cpp` 触发反复 reconfigure），新增/删除源文件由脚本每次重新 configure 收集。
- **目标与链接**：`add_library(SpaceZ_3D_Native SHARED ...)`，PUBLIC 依赖 `SpaceZ_BuildOptions`、`SpaceZ_Simd`，并以 `$<LINK_LIBRARY:WHOLE_ARCHIVE,SpaceZ_Core>` 链接静态库——保证 `SpaceZ_Core` 的全部目标文件进入 DLL（Release 下 `/OPT:REF` 仍会裁掉真正未引用的函数）。
- **运行库与宏**：全局 `CMAKE_MSVC_RUNTIME_LIBRARY` 令 Debug 用 `/MDd`、其余配置用 `/MD`；`SpaceZ_BuildOptions` 在 Debug 注入 `_DEBUG`、非 Debug 注入 `NDEBUG`。
- **LTO**：`SPACEZ_LTO=ON`（默认）且工具链支持 IPO 时，`SpaceZ_Core`、exe 与插件 DLL 一起设置：Debug 关闭，Release / RelWithDebInfo / MinSizeRel 开启（`/GL` + `/LTCG`）。
- **其余选项同全局**：`SPACEZ_SIMD`（默认 `AVX2`）、`SPACEZ_SIMD_ALLOW_FALLBACK`、`SPACEZ_FAST_MATH`、`SPACEZ_WARNINGS_AS_ERRORS` 同时作用于插件与核心，见 [README.md](README.md) §3.3。
- **输出目录**：`RUNTIME_OUTPUT_DIRECTORY` / `LIBRARY_OUTPUT_DIRECTORY` 使用生成器表达式 `$<LOWER_CASE:$<CONFIG>>`，落到 `UnityPlugin\build\debug` 与 `UnityPlugin\build\release`；MSVC 的链接期 pdb 与 DLL 同目录。

## 5. 插件生命周期

### 5.1 Unity 入口与回调优先级

`Launcher/Launcher.cpp` 导出两个 Unity 约定的入口：`UnityPluginLoad(IUnityInterfaces*)` 与 `UnityPluginUnload()`。插件各模块通过 `OnLoad() / OnUnload()` 两个 `Action` 回调表登记动作，`Action` 按 `priority` 升序（`std::stable_sort`）调用，**调用后立即 `Clear()`**：每个入口在一次 DLL 加载周期内只生效一次，重复调用 `UnityPluginLoad` 不会再初始化任何模块。

| 模块 | 动作 | 优先级 | 生效构建 | 行为 |
| --- | --- | --- | --- | --- |
| Memory | `LoadUnityMemory` | -10 | Debug | `Get<IUnityMemoryManager>()`，`CreateAllocator("SpaceZ-3D", "Debug Heap")`，并 `EnableDynamicHeap()` |
| Debug | `LoadUnityLog` | 0 | Debug | `Get<IUnityLog>()`，把 `SpaceZ_3D::Debug::g_log / g_logWarning / g_logError` 指向 Unity 转发函数 |
| Profiler | `LoadUnityProfiler` | 0 | Debug | `Get<IUnityProfiler>()` |
| Buffer | `InitBuffer` | 10 | 全部 | 创建 `BufferSet`（`NativeArray` 句柄池） |
| Profiler | `DelayCreate` | 10 | Debug | 为加载前 `CreateMarker` 失败的 marker 补建 |
| Buffer | `DestroyBuffer`（卸载钩子） | -10 | 全部 | `BufferSet` 非空时记录 `[Buffer] 缓冲区泄露` 错误日志（Debug 下经 Unity 日志可见），逐个 `::operator delete` 残留缓冲后销毁池 |
| Debug | `UnloadUnityLog` | 0 | Debug | 清空 `IUnityLog` 指针 |
| Profiler | `UnloadUnityProfiler` | 0 | Debug | 清空 `IUnityProfiler` 指针 |
| Memory | `UnloadUnityMemory` | 10 | Debug | `DisableDynamicHeap()`、`DestroyAllocator`、清空指针 |

执行顺序：加载时 Memory(-10) → Debug / Profiler(0) → Buffer / DelayCreate(10)；卸载时 Buffer(-10) → Debug / Profiler(0) → Memory(10)。因此卸载阶段回收残留缓冲时，日志接口与调试堆仍然有效，最后一步才关闭调试堆。各模块的加载函数遇到 `unityInterfaces == nullptr` 会直接返回不做初始化，但回调表仍按 `Invoke` 后 `Clear` 的规则清空。

若宿主不通过 Unity 加载（未调用 `UnityPluginLoad`），`BufferSet` 保持未初始化：`DirtyBodies / EnterCollisions / StayCollisions / ExitCollisions / RayAll / Overlap* / CreateBuffer` 等需要 `NativeArray` 输出的导出函数会在分配缓冲时失败并保持空数组（Debug 构建经 `TRY_CATCH_DEBUG` 捕获 `[Buffer] 缓冲区未初始化`，但此时 `IUnityLog` 尚未取得，日志被丢弃）。不依赖 `NativeArray` 的接口按构建配置不同：

- **Release DLL**：未接管全局 `operator new/delete`，`Start / Step / SyncTransform` 与不返回数组的 `Raycast / Linecast` 照常工作（对象创建、属性设置与 `Raycast` 实测可用），只有依赖 `NativeArray` 输出的帧数据与数组查询拿不到结果。
- **Debug DLL**：`g_memoryManager` 只在 `LoadUnityMemory` 调用 `EnableDynamicHeap()` 后才建立，而 Debug 构建的全局 `operator new` 已由 `DynamicHeap.cpp` 替换——未调用 `UnityPluginLoad` 时 `Start()` 内的 `new PhySystem` 抛 `std::bad_alloc`，被 `TRY_CATCH_DEBUG` 捕获后 `g_phySystem` 保持为空，此后所有引擎与对象接口均为空操作。因此 Debug DLL 必须先由 Unity 调用 `UnityPluginLoad` 再使用任何导出接口。

### 5.2 物理系统生命周期

- 全局只有一个 `g_phySystem`：`Start(subStep, iteration)` 在堆上创建 `PhySystem`（`subStep` / `iteration` 由核心钳制到 ≥ 1），`Stop()` 销毁并置空。对象及其碰撞体、宽相、求解器、内部缓冲都随 `PhySystem` 析构释放。
- 重复 `Start`（系统已存在）：写警告日志 `[Export PhyEngine] 重复启动物理系统`，保留原实例不重建。`Stop` 在未启动或重复调用时为空操作。
- `NativeArray` 缓冲池**不随** `Start / Stop` 创建或销毁：它在 `UnityPluginLoad` 初始化，只有 `DestroyBuffer` 或插件卸载才会回收。`Stop` 之后再取帧数据会得到空数组（系统为空）。
- `Step(dt)`：`dt <= 0` 在核心直接返回（不清脏集、不重算碰撞事件）；否则执行完整一帧。`DirtyBodies` / `EnterCollisions` / `StayCollisions` / `ExitCollisions` 读取的是**最近一次 `Step` 的结果**：`Step` 开头清空脏刚体集与碰撞可见标记，帧内标记变化对象，末尾 `SyncTransform()` 与 `DiffExitPairs()` 完成；在下一次 `Step` 之前重复读取会得到同一批快照。`SyncTransform()` 单独调用不清脏集、不产生事件。
- 属性与形状修改立即写入对象；涉及空间位置的修改只标脏，要等 `Step()` 或 `SyncTransform()` 同步宽相后才能被 `Raycast / Overlap*` 看到（同 README §2.6）。

### 5.3 异常与线程边界

- 每个导出函数入口先把输出参数置空（或默认返回 `false`），主体包在 `TRY_CATCH_DEBUG` 中：捕获 `std::exception` 与 `...`，以 `SpaceZ_3D::Debug::LogErrorFormat("[", 标题, "]", 说明, e.what())` 记录（标题如 `Export PhyEngine`、`Export PhyObject`、`Export SpaceQuery`、`Export Buffer`）。**C++ 异常不会跨越 C ABI 抛给 Unity**，C# 侧不会收到托管异常，只会看到默认返回值 / 空输出。
- 导出层不加锁，与核心「对外单线程调用」的约定一致：所有导出函数集中在同一（主）线程依次调用，不要在 `Step` 执行期间并发查询或修改对象。`Step` 内部的并行由核心的 `ThreadPool` 完成。
- 日志与 Profiler 回调由 Unity 在调用线程同步触发。

## 6. 数据布局（ABI 契约）

`UnityPlugin/Export/Data/` 与 `Core/` 中的跨边界结构体按字段声明顺序布局。下表为 Windows x64 / MSVC（默认 8 字节自然对齐）下实测的 `sizeof` / `alignof`，C# 侧镜像结构体时必须与字段顺序、宽度一致（建议显式 `[StructLayout(LayoutKind.Sequential)]`）。

### 6.1 基础类型

| 类型 | 定义 | 大小 / 对齐 | 备注 |
| --- | --- | --- | --- |
| `Handle<T>` | `int _id; unsigned int _generation;` | 8 / 4 | 默认 `_id = -1, _generation = 0` 为 null；`RigidbodyHandle` / `ColliderHandle` 同布局 |
| `Vector3` | `float x, y, z` | 12 / 4 | |
| `Quaternion` | `float x, y, z, w` | 16 / 4 | 默认 `(0,0,0,1)` |
| `LayerMask` | `unsigned long long layer` | 8 / 8 | `Null = 0`、`Default = 1`、`All = ~0ULL` |
| `ColliderType` | `enum class : int` | 4 / 4 | `Box = 0`、`Sphere = 1`、`Capsule = 2` |
| `CollisionMode` | `enum class : int` | 4 / 4 | `Discrete = 0`、`Continuous = 1` |
| `ForceMode` | `enum class : int` | 4 / 4 | `Impulse = 0`、`Sustain = 1` |
| `NativeArray` | `void* _ptr; unsigned long long _size; Handle _handle;` | 24 / 8 | 字段偏移 0 / 8 / 16；`_size` 含义见 §7 |

### 6.2 结构体

| 结构体 | 字段（偏移） | 大小 / 对齐 |
| --- | --- | --- |
| `Transform` | `position`(0)、`rotation`(12)、`scale`(28) | 40 / 4 |
| `BodyProperty` | `handle`(0)、`mass`(8)、`inertia`(12)、`useGravity`(24, 1 字节 bool)、`linearDrag`(28)、`angularDrag`(32) | 36 / 4 |
| `BodyState` | `position`(0)、`rotation`(12)、`linearVelocity`(28)、`angularVelocity`(40) | 52 / 4 |
| `BodyVelocity` | `handle`(0)、`linearVelocity`(8)、`angularVelocity`(20) | 32 / 4 |
| `ColliderCollision` | `handle`(0)、`layer`(8)、`collisionMode`(16) | 24 / 8 |
| `ColliderProperty` | `handle`(0)、`staticFriction`(8)、`dynamicFriction`(12)、`elasticity`(16) | 20 / 4 |
| `Force` | `handle`(0)、`force`(8)、`mode`(20) | 24 / 4 |
| `RayHit` | `distance`(0)、`point`(4)、`normal`(16) | 28 / 4 |
| `CollisionInfo` | `depth`(0)、`point`(4)、`normal`(16) | 28 / 4 |
| `CollisionObj` | `colliders`(0，两个 `Handle` = 16 字节)、`bodies`(16，两个 `Handle` = 16 字节) | 32 / 4 |
| `HandlePair<THandle, TData>` | `handle`(0)、`data`(8) | `8 + sizeof(TData)` / 4（各实例化均对齐到 4） |
| `std::pair<CollisionObj, NativeArray>` | `first`(0)、`second`(32) | 56 / 8 |

这里（以及 §2）的 `Transform` 均指 `UnityPlugin::Export::Transform`（`{position, rotation, scale}` 的 40 字节 POD），不是核心的 `SpaceZ_3D::Transform` 类；`BodyProperty`、`Force`、`ColliderCollision` 等同样是 `UnityPlugin::Export` 命名空间里的跨 ABI 结构。

### 6.3 数组元素别名（输出容器均为 NativeArray）

| 元素类型 | 展开 | 大小 / 对齐 | 出现位置 |
| --- | --- | --- | --- |
| `DirtyBodyState` | `HandlePair<Rigidbody, BodyState>` | 60 / 4 | `DirtyBodies` |
| `TransformData<Rigidbody>` / `TransformData<Collider>` | `HandlePair<T, Transform>` | 48 / 4 | `SetBodiesTransform` / `SetCollidersLocalTransform` |
| `BoxData` | `HandlePair<Collider, Vector3>` | 20 / 4 | `SetBoxColliders` |
| `SphereData` | `HandlePair<Collider, float>` | 12 / 4 | `SetSphereColliders` |
| `CapsuleData` | `HandlePair<Collider, std::pair<float, float>>` | 16 / 4 | `SetCapsuleColliders` |
| `RayHitData` | `HandlePair<Collider, RayHit>` | 36 / 4 | `Raycast` 的 `hit`、`RayAll` |
| `CollisionData` | `std::pair<CollisionObj, NativeArray>` | 56 / 8 | `EnterCollisions` / `StayCollisions` |
| `CollisionObj` | 见 6.2 | 32 / 4 | `ExitCollisions` |
| `ColliderHandle` | `Handle` | 8 / 4 | 各 `Overlap*` |
| `CollisionInfo` | `depth` / `point` / `normal` | 28 / 4 | `CollisionData.second` 内层数组 |

上表是数组元素类型；凡写作 `T[]` 的输出数组均由 `NativeArray` 承载（`_size` 为元素个数），C# 侧按 `T*` 读取。C# 不能用泛型结构体镜像这些 C++ 模板元素（.NET P/Invoke 不支持泛型类型），需按 §8 为每个实例化声明独立的非泛型结构体。

默认构造语义：`RayHit.distance = -1`、`CollisionInfo.depth = -1`（小于 0 表示无有效接触 / 未命中，`CollisionInfo` 的 `operator bool` 等价于 `depth > 0`）；`Vector3` 默认全零；`Quaternion` 默认单位四元数；`CollisionObj` 默认各句柄为 null。

## 7. `NativeArray` 与内存所有权

`NativeArray` 是导出层唯一跨边界的可变长容器，字段为 `_ptr`（原生内存地址）、`_size`、`_handle`（`BufferSet` 中的登记句柄）。它只应由导出函数填写，C# 侧按布局镜像（见 §8），不要手工构造带非零字段的值再传给导出函数。

- **_size 的两种含义**：`CreateBuffer(bytes, buffer)` 中 `_size` 是**字节数**；`DirtyBodies / EnterCollisions / StayCollisions / ExitCollisions / RayAll / Overlap*` 返回的数组由 `CreateNativeArray<T>` 分配，`_size` 是**元素个数**。读取元素时按对应元素类型（§6.3）计算偏移。
- **所有权**：所有由导出函数返回的 `NativeArray` 都是新分配的拷贝（快照），调用方必须对每个非空数组调用 `DestroyBuffer`。缓冲由 DLL 内的 `::operator new` 分配（Debug 且调试堆启用时走 Unity allocator），只能用 `DestroyBuffer` 释放；反之 `CreateBuffer` 申请的缓冲也不要交给其他分配器释放。
- **嵌套数组**：`EnterCollisions` / `StayCollisions` 返回的外层数组每个元素是 `CollisionData`，其 `second`（偏移 32）是一个独立的 `NativeArray`（`CollisionInfo[]` (NativeArray)）。释放时必须**先释放每个元素的内层 `NativeArray`，再释放外层数组**；`ExitCollisions` 只返回单层 `CollisionObj[]` (NativeArray)，`RayAll`、`Overlap*`、`DirtyBodies` 也都是单层。
- **空数组**：失败或没有数据时输出 `{}`（`_ptr = nullptr`、`_size = 0`、句柄为 null），`DestroyBuffer` 对其为空操作，无需特殊判断即可安全调用。
- **释放后语义**：`DestroyBuffer` 会把缓冲从池中移除并释放内存，但**不清零**传入结构体的字段；再次 `DestroyBuffer` 是安全空操作，`ContainsBuffer` 返回 `false`。释放后原 `_ptr` 即悬空，不得再读写。
- **未释放的后果**：插件卸载时 `UnityPluginUnload` 的 `DestroyBuffer`（优先级 -10）会检查池是否为空，非空则记录 `[Buffer] 缓冲区泄露` 错误日志，并用 `::operator delete` 逐个回收后再销毁池（不这样做会在 DLL 卸载后泄漏原生内存）。
- **自定义原生块**：`CreateBuffer` 只提供创建 / 校验 / 释放，导出层目前没有以 `NativeArray` 作为输入的接口。需要读写这类缓冲时，在 C# 侧直接按 `_ptr` 与字节数 `_size` 访问（`Marshal.Copy` 或 `unsafe` 指针），并在用完时 `DestroyBuffer`。

## 8. C# 接入（概述）

- **调用方式**：按 §3 部署 `SpaceZ_3D_Native.dll`，C# 侧用 `DllImport("SpaceZ_3D_Native")` 声明导出函数；x64 Windows 下 `CallingConvention.Cdecl` 与平台默认约定等价。
- **结构体镜像**：按 §6 的字段顺序、宽度与偏移，用 `StructLayout(LayoutKind.Sequential)` 镜像为 blittable 结构体（无引用字段、无托管对象）；`NativeArray` 的 `_ptr` 对应 `IntPtr`、`_size` 对应 `ulong`。C++ `bool` 是 1 字节：字段用 `byte`，返回 `bool` 的导出函数需 `[return: MarshalAs(UnmanagedType.I1)]`。建议放在独立命名空间，避免与 `UnityEngine.Vector3` / `UnityEngine.Transform` 等同名。
- **模板不参与镜像**：`HandlePair<THandle, TData>` / `TransformData<T>` 只是布局别名；P/Invoke 不支持泛型类型，需按 §6.3 为每个实例化声明独立的非泛型结构体。
- **参数映射**：`T&` → `out` / `ref`，`const T&` → `in`，`T* arr, unsigned long long size` → `unsafe` 的 `T*` + `ulong`；启用 `unsafe` 需在 Assembly Definition 中勾选 Allow 'unsafe' Code。
- **缓冲与生命周期**：`NativeArray` 只由导出函数填写，返回的数组由调用方 `DestroyBuffer` 释放（含嵌套数组规则，见 §7）；Unity 自动调用 `UnityPluginLoad` 后再 `Start`，`Step` 放在统一步进点（如 `FixedUpdate`），不要同帧重复步进或混用不一致的 `dt`。

官方文档：

- Microsoft Learn：[平台调用（P/Invoke）概述](https://learn.microsoft.com/zh-cn/dotnet/standard/native-interop/pinvoke)、[DllImportAttribute](https://learn.microsoft.com/zh-cn/dotnet/api/system.runtime.interopservices.dllimportattribute)、[MarshalAsAttribute](https://learn.microsoft.com/zh-cn/dotnet/api/system.runtime.interopservices.marshalasattribute)、[StructLayoutAttribute](https://learn.microsoft.com/zh-cn/dotnet/api/system.runtime.interopservices.structlayoutattribute)、[unsafe 关键字](https://learn.microsoft.com/zh-cn/dotnet/csharp/language-reference/keywords/unsafe)
- Unity 文档：[Native plug-ins](https://docs.unity3d.com/Manual/NativePlugins.html)（含 `DllImport` 与托管 / 非托管数据传递）、[Native plug-in APIs](https://docs.unity3d.com/Manual/NativePluginInterface.html)（低层原生插件接口：Profiling / 内存管理 / 日志）
