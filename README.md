# SpaceZ-3D-Native

[English](README.en.md) | 简体中文

原生3D C++20 物理引擎核心：碰撞检测（宽相 BVH / 窄相 GJK-EPA / 连续检测 / 射线）、约束求解（分岛、求解对、接触点）、场景对象（Transform / Collider / Rigidbody）、内存管理与 SIMD 数学基础设施。

工程以两个目标构建：静态库 `SpaceZ_Core`（`Core/` 全部源码）和控制台可执行程序 `SpaceZ-3D-Native.exe`（`Debug/` 入口 + 链接 `SpaceZ_Core`）。仅支持 64 位构建，主要在 MSVC + CMake（CMake ≥ 3.25）下构建；CMake 脚本同时给出 GCC/Clang 对应的编译标志。

> **Unity 集成版本**：见 [README_unity.md](README_unity.md)（仓库 `unity` 分支：<https://github.com/Mono-Ling/SpaceZ-3D-Native/tree/unity>）。该文档描述 `UnityPlugin/` 如何把核心导出为 Unity 原生插件动态库 `SpaceZ_3D_Native.dll`，包含插件组织、导出接口、ABI 布局与生命周期约定；§5「内核预留接口」在该插件中的实际接入见 README_unity.md §3.1、§5.1。

## 1. 核心架构

SpaceZ-3D-Native 是一个对外单线程调用、内部多线程并行的刚体物理引擎核心，按「系统门面 → 对象 → 碰撞管线 → 求解器 → 基础设施」自顶向下分层，上层依赖下层，基础设施不反向依赖业务。

```
System        PhySystem（门面）/ PhyInterface（接口实现）
              持有：对象表、脏集合、宽相 BVHTree、碰撞对缓冲、求解器、线程池
    ↓
Object        Rigidbody / Collider(Box·Sphere·Capsule·Convex) / Transform
              纯数据 + 自身积分（Step / StepTransform）
    ↓
Collision     BroadPhase : BVHTree（AABB 增量树）
              NarrowPhase: GJK → EPA → ContactManifold；ContinuousDetect(TOI)；Raycast
              Convex / Geometry(Bound·Polyhedron·Ray·Simplex) / Info(LayerMask·CollisionInfo·RayHit)
    ↓
Solver        PhySolver : 碰撞请求 → IslandDivider（并查集连通分岛）
              → SolverBody 对象池 → SolvePair 多轮迭代求解 → 回写刚体
    ↓
Framework     Container(HandleMap/HandleSet/Pool/UnionFindSet) · Math · SIMD
              Memory(MemoryManager) · Thread(ThreadPool) · Debug · Handle
```

| 层 | 关键类型 | 职责 |
| --- | --- | --- |
| 系统门面 | `PhySystem` | 对外统一入口：创建/销毁刚体与碰撞体、设置属性、`Step(dt)`、查询（Raycast/RayAll/Linecast/Overlap*）、碰撞事件（Enter/Stay/Exit） |
| 对象 | `Rigidbody`、`Collider`、`Transform` | 刚体保存质量/惯性、速度、阻尼并做自身积分（显式欧拉，先位移后速度）；碰撞体保存形状与局部变换，`BakeConvexState()` 烘焙为窄相使用的凸体状态 |
| 宽相 | `Collision::BVHTree` | AABB 层次包围树，增量同步脏物体与连续检测物体，输出候选碰撞对 |
| 窄相 | `GJK` / `EPA` / `ContactManifold` / `ContinuousDetect` / `Raycast` | 凸体相交检测、穿透深度与接触流形；连续检测求 TOI；射线与重叠查询 |
| 求解 | `Solver::PhySolver` | 输入碰撞请求，把参与刚体拷贝成 `SolverBody`（对象池分配），按连通性分岛后多轮迭代求解接触约束，结束后统一回写刚体 |
| 基础设施 | `Framework/*` | 句柄容器、自定义堆内存管理、数学库、SIMD 封装、线程池、调试日志 |

### 一帧的流水线（`PhySystem::Step`）

1. 清空脏刚体集合与碰撞对缓冲的可见标记。
2. 将 `dt` 拆成 `subStep` 个子步，逐个执行：
   - **CCD 阶段**（最多 `MAX_CCD_ITERATION = 16` 轮）：筛出含连续检测体的候选对 → `ContinuousDetect` 求 TOI → `TransformStep` / `BodyStep` 推进到最早 TOI → 为该时刻的碰撞生成请求并求解；时间余额继续推进，直到耗尽。
   - **离散阶段**：`DiscreteCollisionStep` 同步宽相后并行执行「宽相候选 → `GJK` → `EPA` → `ContactManifold`」，随后统一求解。
   - 求解结果回写刚体的位置/旋转/速度，标记脏物体并同步其动态碰撞体。
3. 子步结束后重置力累加器，`SyncTransform()` 将脏物体同步进宽相（含连续检测结构刷新），`DiffExitPairs()` 依据本帧是否仍可见产出 Exit 事件。
4. 碰撞事件经 `CollisionPairBuffer` 对外暴露：本帧新出现为 Enter、持续存在为 Stay、消失为 Exit；`ForeachDirtyBodies` 把本帧变化的刚体位姿与速度交给宿主。

## 2. 物理系统接口

对外接口集中在 `Core/System/PhySystem.h`（实现分散在 `PhyInterface.cpp`、`PhyEngine.cpp`、`PhyObject.cpp`）。对象通过句柄引用：`RigidbodyHandle = Handle<Rigidbody>`、`ColliderHandle = Handle<Collider>`，句柄带 generation，已销毁对象的旧句柄会失配并被判为无效。同一实例上的 `Step` 与查询不要并发调用。

### 2.1 生命周期

| 接口 | 说明 |
| --- | --- |
| `RigidbodyHandle CreateBody()` | 创建刚体（默认 `mass=1`、`inertia=(1,1,1)`、`useGravity=true`、`linearDrag=0`、`angularDrag=0.05`）；失败返回 `null` |
| `ColliderHandle CreateCollider(ColliderType type)` | `Box` / `Sphere` / `Capsule`；非法类型返回 `null` 并告警。新碰撞体默认 `layer=LayerMask::Default`(=1)、`collisionMode=Discrete`、静/动摩擦与弹性为 0 |
| `bool DestroyBody(handle)` | 删除刚体，并级联删除挂在它上面的所有碰撞体及其宽相 / 连续检测登记 |
| `bool DestroyCollider(handle)` | 删除单个碰撞体并清掉它在宽相、连续检测、脏集中的引用 |
| `void SetColliderBody(collider, body)` | 把碰撞体挂到刚体（以刚体 Transform 为父）；`body` 无效或为 `null` 时降级为静态碰撞体 |

### 2.2 属性配置

| 接口 | 说明 |
| --- | --- |
| `SetBodyProperty(handle, mass, inertia, useGravity, lDrag, aDrag)` | `mass` / `inertia` 下限 `Epsilon`；`lDrag` / `aDrag` 钳到 `[0, 1]` |
| `SetVelocity(handle, lv, av)` | 直接设置线速度与角速度 |
| `SetColliderProperty(handle, sf, df, e)` | 静摩擦 / 动摩擦 ≥ 0，弹性钳到 `[0, 1]` |
| `SetColliderCollision(handle, layer, mode)` | 设置 `LayerMask` 与 `CollisionMode`（`Discrete` / `Continuous`），仅在值变化时标记脏 |
| `SetBoxCollider(handle, halfSize)` / `SetSphereCollider(handle, r)` / `SetCapsuleCollider(handle, r, h)` | 半尺寸 / 半径 / 半径与柱高；参数取绝对值 |
| `SetTransform(body, pos, rot, scale)` | 设置刚体本地位姿，并把挂接的碰撞体全部标记脏 |
| `SetLocalTransform(collider, pos, rot, scale)` | 设置碰撞体相对父刚体的局部变换（无父即世界位姿） |
| `AddForce(handle, force, mode)` / `AddTorque(handle, torque, mode)` | `ForceMode::Impulse` 立即改变速度；`ForceMode::Sustain` 累加到力 / 扭矩，随下一帧积分，`Step` 末尾统一清零（持续施力需每帧调用） |

### 2.3 步进与同步

| 接口 | 说明 |
| --- | --- |
| `void Step(float dt)` | 推进一帧，`dt <= 0` 直接返回。依次执行：清脏集与可见标记 → 按构造参数 `subStep` 拆分子步（CCD 迭代 + 离散碰撞 + 约束求解）→ 重置力 → `SyncTransform()` → `DiffExitPairs()` |
| `void SyncTransform()` | 把脏碰撞体写入宽相（离散包围盒更新；连续检测碰撞体刷新扫掠包围盒），并维护连续检测集合；可单独调用，`Step` 内部也会触发 |

### 2.4 查询

| 接口 | 说明 |
| --- | --- |
| `Raycast(origin, dir, maxDis, layer)` | 返回最近命中 `{ColliderHandle, RayHit}`；无命中为 `{ColliderHandle::null, {}}`；`dir` 为零向量或 `maxDis < 0` 直接返回空 |
| `RayAll(origin, dir, maxDis, layer)` | 返回全部命中，按 `RayHit.distance` 升序 |
| `Linecast(start, end, layer)` | 线段 `[start, end]` 是否被任何碰撞体阻挡；起终点重合返回 `false` |
| `OverlapBox(center, halfSize, rot, layer)` | 旋转盒重叠查询，返回命中的碰撞体句柄列表 |
| `OverlapSphere(center, radius, layer)` | 球重叠查询 |
| `OverlapCapsule(center, radius, height, rot, layer)` | 胶囊重叠查询 |

查询接口为 `const`，内部用 `ThreadPool` 对宽相候选并行做窄相过滤；等距命中或 Overlap 列表的先后顺序不确定。

### 2.5 事件与回读

| 接口 | 说明 |
| --- | --- |
| `int DirtyBodyCount() const` | 本帧发生变化的刚体数量 |
| `ForeachDirtyBodies(func)` | 回调 `(handle, position, rotation, linearV, angularV)`，供宿主回写位姿与速度 |
| `const CollisionPairBuffer& CollisionBuffer() const` | 碰撞事件缓冲，通过 `EnterPairsCount/StayPairsCount/ExitPairsCount` 与 `ForeachEnterPairs/ForeachStayPairs/ForeachExitPairs` 读取：Enter 为本帧新出现、Stay 为持续存在、Exit 为消失 |

### 2.6 使用要点

- **静态 vs 动态**：没有挂到刚体的碰撞体是静态的（只作为求解另一端，不参与积分）；刚体没有单独的「静态」开关，把碰撞体挂上刚体即由刚体驱动。`CollisionMode::Continuous` 只对挂在刚体上的碰撞体生效，静态碰撞体设 `Continuous` 仍按离散处理。
- **无效句柄静默**：`Set*` / `Add*` 对无效、已销毁或类型不匹配的句柄直接返回，`Destroy*` 返回 `false`，不抛异常；参数越界由接口钳制（见 2.2）。
- **修改何时生效**：属性与形状修改立即写入对象；涉及空间位置的修改只标记脏，宽相在下次 `Step()` 或 `SyncTransform()` 时才更新。因此改完位置立刻做 `Raycast` / `Overlap*` 会命中旧宽相数据，查询前先同步或走完一帧。

### 2.7 最小示例

```cpp
using namespace SpaceZ_3D;

PhySystem sys(4, 8);                              // 4 个子步，求解迭代 8 次

// 静态地面：碰撞体不挂刚体
ColliderHandle ground = sys.CreateCollider(ColliderType::Box);
sys.SetBoxCollider(ground, {50.0f, 1.0f, 50.0f});
sys.SetLocalTransform(ground, {0.0f, -1.0f, 0.0f}, Math::Quaternion::identity, {1.0f, 1.0f, 1.0f});
sys.SetColliderProperty(ground, 0.5f, 0.4f, 0.0f);

// 动态球
RigidbodyHandle ball = sys.CreateBody();
sys.SetTransform(ball, {0.0f, 5.0f, 0.0f}, Math::Quaternion::identity, {1.0f, 1.0f, 1.0f});
ColliderHandle ballCol = sys.CreateCollider(ColliderType::Sphere);
sys.SetSphereCollider(ballCol, 0.5f);
sys.SetColliderBody(ballCol, ball);

// 施力：Sustain 每帧累加，Impulse 立即改速度
sys.AddForce(ball, {0.0f, 0.0f, 1.0f}, ForceMode::Sustain);
sys.AddForce(ball, {0.0f, 3.0f, 0.0f}, ForceMode::Impulse);

sys.Step(1.0f / 60.0f);                           // Step 内部已同步宽相

// 读取本帧位姿 / 速度变化，回写宿主节点
sys.ForeachDirtyBodies([](const RigidbodyHandle&, const Math::Vector3&,
                          const Math::Quaternion&, const Math::Vector3&, const Math::Vector3&) {});

// 碰撞事件：Enter 本帧新出现、Stay 持续、Exit 消失
const CollisionPairBuffer& events = sys.CollisionBuffer();
events.ForeachEnterPairs([](const Collision::CollisionObj&, const std::vector<Collision::CollisionInfo>&) {});

// 查询
auto hit = sys.Raycast({0.0f, 10.0f, 0.0f}, {0.0f, -1.0f, 0.0f}, 100.0f, Collision::LayerMask::All);
```

## 3. 工程骨架

```
SpaceZ-3D-Native/
├─ CMakeLists.txt          顶层构建：目标定义、公共编译选项、源码收集
├─ cmake/
│  └─ SpaceZSimd.cmake     SIMD 基线选档与宏导出（INTERFACE 目标 SpaceZ_Simd）
├─ .tools/
│  └─ build.bat            统一构建入口（configure + build / clean / wipe）
├─ Core/                   平台无关核心代码 -> 静态库 SpaceZ_Core
│  ├─ Framework/           基础设施
│  │  ├─ Handle.h              强类型索引句柄（id + generation）
│  │  ├─ Container/            HandleMap / HandleSet / UnionFindSet / Pool（ObjectPool、PoolPtr）
│  │  ├─ Hash/                 HashCode / GetHashCode
│  │  ├─ Debug/                Debug 日志、ToString
│  │  ├─ Math/                 Math、Vector3/4、Matrix4x4、Quaternion、SolidGeometry
│  │  ├─ Memory/               MemoryManager 系（Header/Page/Node/Tree/TreePool/Interface）、NativeAllocator、DynamicHeap
│  │  ├─ SIMD/                 SIMD.h 分派、float4 / float4x4 向量封装
│  │  └─ Thread/               ThreadPool
│  ├─ Collision/           碰撞与几何
│  │  ├─ BroadPhase/           BVHTree / BVHNode / BVHObject / BVHTreeQuery
│  │  ├─ Convex/               Box / Sphere / Capsule / Convex 凸体
│  │  ├─ Geometry/             Bound / Polyhedron / Ray / Simplex
│  │  ├─ Info/                 CollisionInfo / CollisionPair / BroadCollisionPair / CollisionObj / LayerMask / RayHit
│  │  └─ NarrowPhase/          NarrowPhase（GJK/EPA）、ContinuousDetect、Raycast、ConvexState / ContinuousConvexState
│  ├─ Object/              场景对象
│  │  └─ Transform / Collider / ConvexCollider / Rigidbody / PhyObject 及枚举（ColliderType / CollisionMode / ForceMode）
│  ├─ Solver/              求解器
│  │  └─ IslandDivider / PhySolver / SolvePair / SolveCollisionPoint / SolverBody 及请求结构
│  └─ System/              引擎门面与系统层
│     └─ PhyEngine / PhyInterface / PhySystem / ObjectManager / CollisionPairBuffer
├─ Debug/                  控制台调试入口 -> SpaceZ-3D-Native.exe
│  └─ Main.cpp
└─ .build/                 构建树（GENERATED，不入库）
```

### 3.1 构建组织

- **源码收集**：`Core/` 与 `Debug/` 各自递归 `GLOB_RECURSE`（`CONFIGURE_DEPENDS`），排除任意以点开头的目录（避免吃进 `.build`、`.tools`、`.vs`）。两个目录独立收集、独立编译，互不共享中间文件。
- **公共选项下沉**：所有编译定义与编译选项挂在 `INTERFACE` 目标上，由 `SpaceZ_Core` 与 `SpaceZ-3D-Native` 同时链接，使库与调用方使用同一套宏和 SIMD 基线：
  - `SpaceZ_BuildOptions`：标准、警告、平台宏、Debug/Release 宏、`SPACEZ_FAST_MATH` / `SPACEZ_WARNINGS_AS_ERRORS` 等。
  - `SpaceZ_Simd`：由 `cmake/SpaceZSimd.cmake` 创建，导出 `/arch:*`、`-mavx*` 等标志与 `SPACEZ_SIMD_*` / `SPACEZ_HAS_*` 宏。
- **include 基准**：以工程根为 include 路径，统一写 `#include <Core/Framework/SIMD/SIMD.h>` 这种形式。
- **产物布局**（全部在 `.build/` 下，多配置生成器按 `<Config>` 分目录）：

  | 产物 | 路径 |
  | --- | --- |
  | 静态库 | `.build\lib\<Config>\SpaceZ_Core.lib` |
  | 可执行文件 | `.build\bin\<Config>\SpaceZ-3D-Native.exe` |
  | 目标文件 / 编译 PDB | `.build\CMakeFiles\...`、`.build\pdb` |

### 3.2 构建方法

```bat
.tools\build.bat [debug|release|relwithdebinfo|clean|wipe] [SIMD]
```

- 默认 `debug` + 已有缓存档位；`clean` 删输出保留缓存，`wipe` 删整个 `.build`。
- `SIMD`：`NONE | SSE2 | AVX | AVX2（默认）| AVX512 | NATIVE`，省略时沿用缓存值；也可用环境变量 `SPACEZ_SIMD`、`SPACEZ_GENERATOR` 覆盖。
- `build.bat` 不调用 `vcvars64.bat`/`vsdevcmd`，Visual Studio 生成器由 MSBuild 自行注入环境；脚本本身保持纯 ASCII，长注释放在 CMake 文件里。

### 3.3 CMake 选项

| 选项 | 默认 | 作用 |
| --- | --- | --- |
| `SPACEZ_SIMD` | `AVX2` | 全局 SIMD 基线档位：`NONE/SSE2/AVX/AVX2/AVX512/NATIVE` |
| `SPACEZ_SIMD_ALLOW_FALLBACK` | `ON` | 编译器不支持所请求档位时降级到更低档并告警；`OFF` 则直接报错 |
| `SPACEZ_FAST_MATH` | `OFF` | 开 `/fp:fast`（GCC 为 `-ffast-math`）。更快，但破坏 IEEE 语义与位级确定性 |
| `SPACEZ_WARNINGS_AS_ERRORS` | `OFF` | 警告即错误：MSVC `/WX`，GCC/Clang `-Werror` |
| `SPACEZ_LTO` | `ON` | 优化配置（Release/RelWithDebInfo/MinSizeRel）启 `/GL + /LTCG`，使跨翻译单元内联（Vector/Matrix 运算符定义在 `.cpp` 中）。Debug 配置关闭该选项，以保留断点与调用栈 |

### 3.4 代码约定

- 命名空间 `SpaceZ_3D`（子模块如 `SpaceZ_3D::SIMD`、`SpaceZ_3D::Memory`）。
- 类型/函数大驼峰（`TryAdd`、`Contains`），私有成员前缀 `_`；模板实现放同名 `.tpp`，由对应 `.h` 末尾包含。
- 源码为 UTF-8（含中文注释），MSVC 以 `/utf-8` 编译；文件保存为 CRLF。
- 统一容差 `Math::Epsilon = 1e-5`（绝对容差，不做尺度归一化）。
- 缩放只取大小语义，负缩放的镜像语义不在支持范围。

## 4. 条件编译宏

条件编译点如下（配置宏由 CMake 注入，代码内分支只在 `SIMD.h`、`float4.h`、`DynamicHeap.cpp` 三处），按来源归类。

### 4.1 配置 / 调试堆

| 宏 | 定义来源 | 取值条件 | 作用与影响 |
| --- | --- | --- | --- |
| `_DEBUG` | `CMakeLists.txt`（`SpaceZ_BuildOptions`） | 仅 `Debug` 配置 | Debug 配置标识宏。当前源码中没有直接引用，留给后续代码使用 |
| `AUTO_ENABLE_DEBUG_HEAP` | `CMakeLists.txt`（`SpaceZ_BuildOptions`） | 仅 `Debug` 配置 | 在 `DynamicHeap.cpp` 中控制静态初始化期是否自动调用 `EnableDynamicHeap()`，使全局 `new/delete` 从程序启动起走自定义 `MemoryManager`（详见 §5.1） |
| `NDEBUG` | `CMakeLists.txt`（`SpaceZ_BuildOptions`） | 非 `Debug`（Release / RelWithDebInfo / MinSizeRel） | 控制 `DynamicHeap.cpp` 的调试堆代码是否参与编译（`#ifndef NDEBUG`）；Release 等配置下自定义调试堆与分配器拦截**完全不编译**，详见 §5.1 |

> `ENABLE_DEBUG_HEAP` 本身是文件内的 `constexpr bool`（不是宏），由 `NDEBUG` 派生：Debug 下为 `true`，其余为 `false`，`EnableDynamicHeap/DisableDynamicHeap` 在非 Debug 下经 `if constexpr` 直接返回。

### 4.2 SIMD 基线（`cmake/SpaceZSimd.cmake` 导出）

`SPACEZ_SIMD` 是 CMake 缓存变量，选档后由 `SpaceZ_Simd` 接口目标转换为下列宏；档位数值：`NONE=0`、`SSE2=10`、`AVX=20`、`AVX2=30`、`AVX512=40`。

| 宏 | 取值 | 作用与影响 |
| --- | --- | --- |
| `SPACEZ_SIMD_LEVEL` | 0 / 10 / 20 / 30 / 40 | 当前档位的数值表示，可用 `#if SPACEZ_SIMD_LEVEL >= ...` 做大小比较。非 MSVC 的 `NATIVE` 档下**不定义** |
| `SPACEZ_SIMD_TOKEN` | 裸 token（如 `AVX2`） | 当前档位的名称 token，供字符串化打印（`SPACEZ_STR(SPACEZ_SIMD_TOKEN)` → `"AVX2"`）。不写成带引号的字符串，避免 MSBuild 直启 cl 时引号被吞 |
| `SPACEZ_SIMD_NATIVE` | `1` | 仅在非 MSVC 选择 `NATIVE`（`-march=native`）时定义：档位由编译器按本机 CPU 决定，无法反推数值 |
| `SPACEZ_HAS_SSE2` / `SPACEZ_HAS_AVX` / `SPACEZ_HAS_AVX2` / `SPACEZ_HAS_AVX512` | `1` | 当前档位 ≥ 对应 ISA 时定义（含全部下级）。`float4.h` 用 `SPACEZ_HAS_AVX2` 选择 FMA 指令 |
| `SPACEZ_SIMD_LEVEL_AVX2` / `SPACEZ_SIMD_LEVEL_AVX512` | `30` / `40` | 供比较使用的档位常量（如 `#if SPACEZ_SIMD_LEVEL >= SPACEZ_SIMD_LEVEL_AVX2`） |
| `__SSE__` | 无值 | MSVC x64 不定义该预定义宏，由 `SpaceZSimd.cmake` 显式补齐（x64 ABI 本就保证 SSE2），使 `SIMD.h` 的判据在 MSVC 下命中 X86 路径，与 GCC/Clang 一致 |

各档位对应的编译标志（MSVC / GCC）：

| 档位 | MSVC | GCC/Clang |
| --- | --- | --- |
| `NONE` | 无 | 无 |
| `SSE2` | 无（x64 默认即含 SSE2，`/arch:SSE2` 会被 cl 报 D9002） | `-msse2` |
| `AVX` | `/arch:AVX` | `-mavx` |
| `AVX2`（默认） | `/arch:AVX2` | `-mavx2 -mfma` |
| `AVX512` | `/arch:AVX512` | `-mavx512f -mavx512dq -mavx512bw -mavx512vl` |
| `NATIVE` | `/arch:AVX2`（MSVC 无 `/arch:native`，固定解析为 AVX2） | `-march=native` |

补充说明：
- MSVC 下 `NATIVE` 解析为 `AVX2`，因此 `SPACEZ_SIMD_LEVEL` 等数值档位宏仍会定义；只有非 MSVC 的 `NATIVE` 才是"只有 `SPACEZ_SIMD_NATIVE`、无数值档位"。
- 请求档位不被编译器支持且 `SPACEZ_SIMD_ALLOW_FALLBACK=ON` 时，逐级向下回退到可用档位，并把 `SPACEZ_SIMD` 缓存值改写为实际档位。

### 4.3 代码内 SIMD 分派（`Core/Framework/SIMD/SIMD.h`、`float4.h`）

`SIMD.h` 根据**编译器预定义 ISA 宏**（`__SSE__` / `__AVX__` / `__AVX2__` / `__ARM_NEON`）再定义一组三选一的分派宏，决定包含哪个头文件以及 `float4.h` 使用哪套实现：

| 宏 | 判定条件 | 作用与影响 |
| --- | --- | --- |
| `SIMD_X86` | 定义了 `__SSE__`、`__AVX__`、`__AVX2__` 之一 | 包含 `<immintrin.h>`；`float4` = `__m128`，走 SSE intrinsic 实现（`_mm_*`） |
| `SIMD_ARM` | 定义了 `__ARM_NEON` | 包含 `<arm_neon.h>`；`float4` = `float32x4_t`，走 NEON intrinsic 实现（`vld1q_f32` 等） |
| `SIMD_FALLBACK` | 以上均不满足 | `#pragma message` 提示无 SIMD 支持，包含 `<cmath>`；`float4` 走纯标量结构体实现 |

- MSVC 的 `cl` 只在 `/arch:AVX` 及以上才定义 `__AVX__` / `__AVX2__`，且从不定义 `__SSE__`；`NONE`/`SSE2` 档下靠 CMake 补齐的 `__SSE__` 命中 `SIMD_X86`。
- 第三方宏统一为 `SPACEZ_*`，代码里的 `#if` 不直接依赖 MSVC 私有宏（`_MSC_VER` 在源码中未使用）。

### 4.4 平台兼容宏（WIN32，由 CMake 注入）

| 宏 | 作用 |
| --- | --- |
| `NOMINMAX` | 抑制 `windows.h` 的 `min` / `max` 宏，避免污染 `std::min` / `std::max` |
| `WIN32_LEAN_AND_MEAN` | 裁剪 `windows.h`，不包含不常用的头（如 winsock） |
| `_CRT_SECURE_NO_WARNINGS` | 关闭 MSVC CRT 对 `strcpy` 等"不安全"函数的告警 |
| `UNICODE` / `_UNICODE` | Win32 API 与 CRT 统一走宽字符版本 |

## 5. 内核预留接口

内核把三处与宿主 / 平台相关的行为做成了可注册的预留接口：**调试堆开关**、**内存分配钩子**、**日志回调**。`Debug/Main.cpp` 目前未注册任何回调；默认行为是：Debug 构建由 CMake 注入 `AUTO_ENABLE_DEBUG_HEAP` 自动开启调试堆，日志全部静默。这三处接口的实际接入示例见 Unity 集成版本（[README_unity.md](README_unity.md) §3.1、§5.1），下文各小节末尾附有对应说明。

### 5.1 调试堆：启用 / 停用

声明在 `Core/Framework/Memory/MemoryInterface.h`，实现在 `Core/Framework/Memory/DynamicHeap.cpp`：

```cpp
namespace SpaceZ_3D::Memory
{
    void EnableDynamicHeap();
    void DisableDynamicHeap();
}
```

| 接口 | 作用 |
| --- | --- |
| `EnableDynamicHeap()` | 在静态存储上构造全局唯一的 `MemoryManager`（`g_memoryManager`）；置位后 Debug 构建里的全局 `operator new / new[]` 全部分配到自定义调试堆。重复调用输出警告并返回 |
| `DisableDynamicHeap()` | 析构并回收该 `MemoryManager`，`g_memoryManager` 置空。重复调用输出警告并返回 |

- **生效范围**：仅 Debug 构建（未定义 `NDEBUG`）。`DynamicHeap.cpp` 用 `#ifndef NDEBUG` 包住全局 `operator new / new[] / delete / delete[]`（含 `align_val_t` 对齐重载）的替换；Release / RelWithDebInfo / MinSizeRel 下这两个函数是空实现，全局 `new/delete` 就是标准堆。
- **自动启用**：Debug 构建由 CMake 默认注入 `AUTO_ENABLE_DEBUG_HEAP`，`DynamicHeap.cpp` 里的静态初始化 lambda 在 `main` 之前调用 `EnableDynamicHeap()`。需要完全手动控制时，在配置阶段去掉该宏即可。
- **前置条件**：替换后的 `operator new` 若看到 `g_memoryManager == nullptr` 会直接抛 `std::bad_alloc`。Debug 构建下要么让调试堆保持启用（默认自动启用），要么手动 `EnableDynamicHeap()` 后再 `new`。调用 `DisableDynamicHeap()` 之后不能再使用 `new/delete`，只能用不经过全局 `operator new` 的路径（`Memory::Alloc`、栈对象、`SpaceZ_3D::string` 等）。
- **未被接管的部分**：栈与静态存储不受影响；`SpaceZ_3D::string` 使用 `NativeAllocator<char>`（`malloc/free`），不经过调试堆，因此日志字符串可以安全地在堆内部使用。`operator delete` 内部包了 `try/catch`，释放异常会转成错误日志（`LogErrorFormat` / `LogErrorNotAlloc`），不会从 `delete` 逃逸。
- **接入示例**：Unity 集成版本在 Debug 构建下于 `UnityPluginLoad` 中调用 `EnableDynamicHeap()`、于 `UnityPluginUnload` 中调用 `DisableDynamicHeap()`，见 [README_unity.md](README_unity.md) §3.1、§5.1。

### 5.2 调试堆内存分配接口

分两层，均在 `Core/Framework/Memory/`。

**(1) 底层分配接口**（`MemoryInterface.h`，`SpaceZ_3D::Memory`）

```cpp
using AllocFunc = void*(*)(std::size_t);
using FreeFunc  = void(*)(void*);

inline AllocFunc g_allocFuncPtr = NativeAlloc;  // 默认 std::malloc
inline FreeFunc  g_freeFuncPtr  = NativeFree;   // 默认 std::free

inline void* Alloc(std::size_t size);  // g_allocFuncPtr 为空时抛 std::bad_alloc
inline void  Free(void* ptr);          // g_freeFuncPtr 为空时忽略
```

- `Memory::Alloc / Free` 是对函数指针的薄封装：`MemoryManager::AllocPage` 申请页、`MemoryManager` 析构释放页都走它（`MemoryManager.cpp`）。宿主可替换 `g_allocFuncPtr` / `g_freeFuncPtr` 接管这一层（接入平台堆、加统计等）。
- 这组钩子不受调试堆影响；替换时须保证分配与释放成对来自同一对钩子，并在首次申请页前完成替换。
- **接入示例**：Unity 集成版本（Debug）在 DLL 静态初始化阶段即把 `g_allocFuncPtr` / `g_freeFuncPtr` 替换为 `IUnityMemoryManager` 桥接函数，使页申请经 Unity 分配器走，见 [README_unity.md](README_unity.md) §3.1。

**(2) 调试堆管理器**（`MemoryManager.h`，`SpaceZ_3D::Memory::MemoryManager`）

```cpp
class MemoryManager
{
public:
    MemoryManager();                                      // 创建空闲树池（MemoryTreePool）
    ~MemoryManager();                                     // 释放全部已申请页（经 Memory::Free 归还）

    void* Alloc(std::size_t size);                        // size == 0 按 1 处理
    void  Free(void* ptr);                                // ptr == nullptr 直接返回
    void* Alloc(std::size_t size, std::align_val_t al);   // 对齐分配
    void  Free(void* ptr, std::align_val_t al);           // 对齐释放
};
```

- `Alloc(size)`：`HEADER_SIZE + size` 按 `ALIGNMENT`（默认 `new` 对齐）向上取整（`HEADER_SIZE` 为 `MemoryHeader` 向上对齐到 `ALIGNMENT`，x64 下 32 字节）。分配优先使用当前线程缓存的空闲树（`thread_local` 的 `MemoryTreePool::Ptr`，首次或失效时向 `MemoryTreePool` 领取）；树中无可用块时由 `AllocPage`（至少 1024 字节）经 `Memory::Alloc` 开新页，切出所需块后把剩余页交还该树合并。块头写入 `MemoryHeader{ALLOC_FLAG, allocSize, from}`（`flag` / 块大小 / 所属空闲树），返回头部之后的用户地址。
- `Free(ptr)`：`nullptr` 直接返回；回退 `HEADER_SIZE` 取 `MemoryHeader` 校验，`flag != ALLOC_FLAG` 或 `from` 为空时抛 `std::invalid_argument("[MemoryManager] Invalid pointer")`；随后清标志并把块归还到块头记录的 `from` 树（相邻空闲块合并）。归还目标在分配时记录，跨线程释放同样安全。
- 对齐重载：`al` 必须是 ≥ `alignof(void*)` 的 2 的幂（否则抛 `std::bad_alloc`）；内部多申请 `al - 1 + sizeof(void*)` 字节，把原始块地址存在用户地址前一个指针槽中，`Free(ptr, al)` 据此找回原始块。
- 线程安全：每个线程各自持有从 `MemoryTreePool` 领取的一棵空闲树（`thread_local` 缓存，`Ptr` 析构时归还池中），树内 `Alloc / Free / Clear` 由各自的 `_mutex` 保护；新页申请由 `_allocatorMutex` 保护，池的领取 / 归还由 `MemoryTreePool::_mutex` 保护。可跨线程调用。
- 通常不需要直接调用：调试堆启用后 `new/delete` 自动经过它。显式接口用于宿主自持 `MemoryManager`、绕开全局 `new` 的场景（见示例）。

**使用示例**

```cpp
using namespace SpaceZ_3D;

// 1) 可选：替换底层分配钩子（须在首次申请页之前）
Memory::g_allocFuncPtr = [](std::size_t n) -> void* { return std::malloc(n); };
Memory::g_freeFuncPtr  = [](void* p) { std::free(p); };

// 2) 开启调试堆（Debug 构建；默认已由 AUTO_ENABLE_DEBUG_HEAP 自动开启）
Memory::EnableDynamicHeap();

auto* arr = new int[16];   // 这次分配进入调试堆
delete[] arr;

// 3) 退出前停用：此后不能再 new / delete
Memory::DisableDynamicHeap();
```

```cpp
// 显式持有 MemoryManager（不依赖全局开关，可跨线程调用）
SpaceZ_3D::Memory::MemoryManager mgr;
void* raw = mgr.Alloc(64);                                       // 需要更高对齐时：
void* aligned = mgr.Alloc(64, std::align_val_t{32});
mgr.Free(aligned, std::align_val_t{32});
mgr.Free(raw);
```

### 5.3 日志接口

声明在 `Core/Framework/Debug/Debug.h`，模板实现在 `Debug.tpp`，格式化依赖 `ToString.h / ToString.tpp`，命名空间 `SpaceZ_3D::Debug`。

**(1) 回调注册**

```cpp
using LogFunc = void(*)(const char* msg);
inline LogFunc g_log        = nullptr;   // 普通日志
inline LogFunc g_logWarning = nullptr;   // 警告
inline LogFunc g_logError   = nullptr;   // 错误
```

- 三个回调默认 `nullptr`，未注册时对应级别的日志被静默丢弃（只做一次空指针判断）。
- 回调须为普通函数或无捕获 lambda，接收以 `'\0'` 结尾的 C 字符串；库不追加换行、不加前缀，级别区分由宿主在各自回调里完成。
- **接入示例**：Unity 集成版本（Debug）在 `UnityPluginLoad` 中把 `g_log` / `g_logWarning` / `g_logError` 指向转发到 `IUnityLog` 的函数，见 [README_unity.md](README_unity.md) §3.1、§5.1。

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

**(2) 输出接口**

| 接口 | 说明 |
| --- | --- |
| `Log(msg)` / `LogWarning(msg)` / `LogError(msg)` | 把 `ToStringable` 参数经 `ToString` 转成 `SpaceZ_3D::string` 后投递；`string` 有特化重载（空串不输出）；不可格式化的类型在模板上 `= delete`，编译期报错 |
| `LogFormat(args...)` / `LogWarningFormat(args...)` / `LogErrorFormat(args...)` | 对每个参数 `ToString` 后直接拼接成一条消息（无分隔符、无 printf 占位符，至少 1 个参数）再输出 |
| `LogNotAlloc(msg)` / `LogWarningNotAlloc(msg)` / `LogErrorNotAlloc(msg)` | 直接把 `const char*` 交给回调，不做任何分配；供分配器内部、析构异常等不能安全分配内存的路径使用 |

**(3) 可格式化类型（`ToStringable`）**

- 整数与浮点（非 `bool`）：经 `std::to_chars` 转换；
- `bool`：输出 `"true"` / `"false"`；
- `Handle<T>`：输出 `[id, generation]`；
- `Math::Vector3`、`Math::Vector4`、`Math::Matrix4x4`、`Math::Quaternion`：有专门特化；
- 任何能由 `SpaceZ_3D::string` 构造的类型（如 `const char*` 等字符串字面量 / 字符串类型）。

**(4) 备注**

- 日志字符串由 `NativeAllocator` 分配，不经过全局 `operator new`，可在调试堆内部安全调用；`DynamicHeap.cpp` 的释放异常路径即用 `LogErrorFormat` / `LogErrorNotAlloc`，避免在分配器出错时再次进入分配器。
- 回调通过全局变量持有，替换或置空不是线程安全的；多线程场景建议只在启动阶段设置一次。
- 日志接口只投递、不抛异常；内核内部（`BVHTree`、`IslandDivider`、`PhySolver`、`ThreadPool`、`PhyObject` 等）通过 `LogError` / `LogErrorFormat` / `LogWarning` 报告异常状态，宿主不注册回调时这些信息会被静默丢弃。
