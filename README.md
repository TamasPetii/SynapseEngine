<div align="center">
  <picture>
    <source media="(prefers-color-scheme: dark)" srcset="Docs/Logo/synapse-engine-horizontal-white.svg" />
    <source media="(prefers-color-scheme: light)" srcset="Docs/Logo/synapse-engine-horizontal-black.svg" />
    <img src="Docs/Logo/synapse-engine-horizontal-black.svg" alt="Synapse Engine" width="450" />
  </picture>

  <h3>
    A high-performance, modern game engine built for research and education. 
    <br />
    Focusing on clean architecture, GPU-driven rendering and state-of-the-art graphics.
  </h3>

  <br />

  <p>
    <img src="https://img.shields.io/badge/C%2B%2B-00599C?style=flat-square&logo=cplusplus&logoColor=white" alt="C++" />
    <img src="https://img.shields.io/badge/Vulkan-AC162C?style=flat-square&logo=vulkan&logoColor=white" alt="Vulkan" />
    <img src="https://img.shields.io/badge/Windows%20%7C%20Linux-555?style=flat-square" alt="Windows | Linux" />
    <img src="https://img.shields.io/badge/AGPLv3%20%7C%20Commercial-blue?style=flat-square" alt="License" />
  </p>

  <p>
    <a href="https://synapseengine.dev"><b>Website</b></a>
    &nbsp;&nbsp;&nbsp;
    <a href="#i-philosophy">Philosophy</a>
    &nbsp;&nbsp;&nbsp;
    <a href="#ii-showcase">Showcase</a>
    &nbsp;&nbsp;&nbsp;
    <a href="#iii-techniques">Techniques</a>
    &nbsp;&nbsp;&nbsp;
    <a href="#iv-presentations">Presentations</a>
    &nbsp;&nbsp;&nbsp;
    <a href="#v-build">Build</a>
    &nbsp;&nbsp;&nbsp;
    <a href="#vi-ai-disclosure">AI Disclosure</a>
  </p>
</div>

<br />

<p align="center">
  <img src="Docs/Images/Home.png" alt="Synapse Engine rendering the NVIDIA Bistro scene" width="100%" />
  <b>Synapse Engine:</b> The main editor and scene
</p>

<br />

<p align="center">
  <a href="https://synapseengine.dev/Presentations/SynapseEnginePresentation.pdf">
    <img src="Docs/Images/PresentationCover.png" alt="Synapse Engine Presentation Preview" width="100%" />
  </a>
  <br />
  <b>Technical deep dive:</b> the full presentation is available <a href="https://synapseengine.dev/Presentations/SynapseEnginePresentation.pdf">here</a>.
  <br />
  <i>The source diagrams are also available as a <a href="Docs/Presentations/SynapseEnginePresentationFigures.drawio">.drawio file</a>, so you can export all the figures if needed.</i>
</p>

# I. Philosophy

**I'm not trying to compete with Unreal, Unity or Godot.** I'm one developer, and I know a single person will never build what those teams have built. That was never the point.

What I care about is **modern graphics and engine architecture**. I want to understand how these systems really work, down to the details, and then build and document them in a way that researchers and students can actually learn from. Most of this knowledge is scattered across conference talks and closed industry slides. I'd like Synapse Engine to be the place where it comes together, in code you can read and run.

A few decisions shape the whole engine:

- **Modern Vulkan and hardware:** It only targets modern hardware and Vulkan 1.4 with its newest extensions. Supporting older GPUs would make the code much harder to follow, and that's the opposite of what I want.
- **Fully GPU-driven:** Everything that can run on the GPU does. Culling, LOD selection, shadows and forward+ light assignment are all compute-driven, and the CPU mostly just schedules the work.
- **Data-oriented ECS:** The core is a data-oriented ECS that I designed specifically for GPU-driven rendering pipelines.
- **A full game engine:** It has physics, animation, audio and an editor, because I'm just as interested in how a whole engine fits together as in the rendering.
- **Clean architecture:** I spend a lot of time on structure. The codebase is around 100,000 lines, and I want it to be clean enough to serve as a reference for how an engine like this can be organized.

> [!WARNING]
> Synapse Engine is still under active development, and it has bugs. It works and it can handle very complex scenes, but I'm a student building this on my own, so it will take a long time before it's truly stable.

# II. Showcase

<table>
  <tr><td align="center">
    <a href="Docs/Images/SceneWorkspace.png"><img src="Docs/Images/SceneWorkspace.png" alt="Scene Workspace" width="100%" /></a>
    <br /><i>↑ Scene Workspace</i>
  </td></tr>

  <tr><td align="center">
    <a href="Docs/Images/ModelWorkspace.png"><img src="Docs/Images/ModelWorkspace.png" alt="Model Workspace" width="100%" /></a>
    <br /><i>↑ Model Workspace</i>
  </td></tr>

  <tr><td align="center">
    <a href="Docs/Images/MaterialWorkspace.png"><img src="Docs/Images/MaterialWorkspace.png" alt="Material Workspace" width="100%" /></a>
    <br /><i>↑ Material Workspace</i>
  </td></tr>

  <tr><td align="center">
    <a href="Docs/Images/TextureWorkspace.png"><img src="Docs/Images/TextureWorkspace.png" alt="Texture Workspace" width="100%" /></a>
    <br /><i>↑ Texture Workspace</i>
  </td></tr>

  <tr><td align="center">
    <a href="Docs/Images/SponzaCourtyard.png"><img src="Docs/Images/SponzaCourtyard.png" alt="Intel Sponza courtyard" width="100%" /></a>
    <br /><i>↑ The Intel Sponza lit by hundreds of point and spot lights.</i>
  </td></tr>

  <tr><td align="center">
    <a href="Docs/Images/BistroNight.png"><img src="Docs/Images/BistroNight.png" alt="NVIDIA Bistro at night" width="100%" /></a>
    <br /><i>↑ NVIDIA Bistro at night, with lights and bloom.</i>
  </td></tr>

  <tr><td align="center">
    <a href="Docs/Images/SponzaDragon.png"><img src="Docs/Images/SponzaDragon.png" alt="Sponza as a high density scene" width="100%" /></a>
    <br /><i>↑ Sponza as a high density scene.</i>
  </td></tr>

  <tr><td align="center">
    <a href="Docs/Images/SponzaLights.png"><img src="Docs/Images/SponzaLights.png" alt="Sponza with more than 4000 lights" width="100%" /></a>
    <br /><i>↑ Sponza from above, with more than 4000 lights.</i>
  </td></tr>

  <tr><td align="center">
    <a href="Docs/Images/City.png"><img src="Docs/Images/City.png" alt="Large city scene" width="100%" /></a>
    <br /><i>↑ A large city scene.</i>
  </td></tr>

  <tr><td align="center">
    <a href="Docs/Images/Bloom.png"><img src="Docs/Images/Bloom.png" alt="High density scene interior" width="100%" /></a>
    <br /><i>↑ A lots of different transparent and opaque objects, with different materials.</i>
  </td></tr>

  <tr><td align="center">
    <a href="https://www.youtube.com/watch?v=btftJGd3JzA"><img src="https://img.youtube.com/vi/btftJGd3JzA/maxresdefault.jpg" alt="Synapse Engine high density scene performance test" width="100%" /></a>
    <br /><i>↑ 1,000,000 static objects and dynamic animations at low frame times. Click to watch on YouTube.</i>
  </td></tr>

  <tr><td align="center">
    <a href="https://www.youtube.com/watch?v=h64PygG19x4"><img src="https://img.youtube.com/vi/h64PygG19x4/maxresdefault.jpg" alt="Synapse Engine meshlet visualization and LOD in NVIDIA Bistro" width="100%" /></a>
    <br /><i>↑ Meshlet visualization and automatic LOD transitions in NVIDIA Bistro. Click to watch on YouTube.</i>
  </td></tr>

  <tr><td align="center">
    <a href="Docs/Images/MeshletColliders.png"><img src="Docs/Images/MeshletColliders.png" alt="Meshlet bounding volume debug view" width="100%" /></a>
    <br /><i>↑ Debug view of bounding volumes down to the meshlet level.</i>
  </td></tr>
</table>

# III. Techniques

## Mesh shaders, and meshlets

<table>
  <tr><td align="center">
    <a href="Docs/Images/Meshlet1.png"><img src="Docs/Images/Meshlet1.png" alt="Intel Sponza, final render" width="100%" /></a>
    <br /><i>↑ Intel Sponza, final render.</i>
  </td></tr>

  <tr><td align="center">
    <a href="Docs/Images/Meshlet2.png"><img src="Docs/Images/Meshlet2.png" alt="Meshlet visualization" width="100%" /></a>
    <br /><i>↑ <b>Meshlet view:</b> every meshlet has its own color.</i>
  </td></tr>

  <tr><td align="center">
    <a href="Docs/Images/Meshlet3.png"><img src="Docs/Images/Meshlet3.png" alt="Triangle visualization" width="100%" /></a>
    <br /><i>↑ <b>Triangle view:</b> every triangle has its own color.</i>
  </td></tr>
</table>

## GPU-Driven Rendering

The whole scene is rendered in a fully GPU-driven way, using **indirect rendering** and **compute shader based culling**. For each material type, every model, mesh and LOD level is drawn with a single render call. The culling pipeline can also be switched to CPU-driven mode at runtime.

<table>
  <tr><td align="center">
    <a href="Docs/Images/GpuDriven1.png"><img src="Docs/Images/GpuDriven1.png" alt="Culling overview from an external debug camera" width="100%" /></a>
    <br /><i>↑ NVIDIA Bistro and 1,000,000 objects, seen from the <b>MAIN camera</b></i>
  </td></tr>

  <tr><td align="center">
    <a href="Docs/Images/GpuDriven2.png"><img src="Docs/Images/GpuDriven2.png" alt="Culling overview from an external debug camera" width="100%" /></a>
    <br /><i>↑ The same scene from a <b>DEBUG camera</b>, without any geometry culling, natively rendered.</i>
  </td></tr>
</table>

## GPU-Driven Culling Tests

<table>
  <tr><td align="center">
    <a href="Docs/Images/Frustum.png"><img src="Docs/Images/GpuDriven3.png" alt="Frustum culling" width="100%" /></a>
    <br /><i>↑ <b>Frustum culling:</b> everything outside the camera's view is discarded before it reaches the rasterizer.</i>
  </td></tr>

  <tr><td align="center">
    <a href="Docs/Images/Occlusion.png"><img src="Docs/Images/GpuDriven4.png" alt="Occlusion culling" width="100%" /></a>
    <br /><i>↑ <b>Occlusion culling:</b> objects hidden behind other geometry are rejected with Hi-Z depth tests, which greatly reduces overdraw.</i>
  </td></tr>

  <tr><td align="center">
    <a href="Docs/Images/ConeCulling.png"><img src="Docs/Images/GpuDriven5.png" alt="Cone culling" width="100%" /></a>
    <br /><i>↑ <b>Cone culling:</b> meshlets facing away from the camera are rejected early with normal cone tests.</i>
  </td></tr>
</table>

## GPU-Driven Culling Hierarchy

Culling goes from coarse to fine. Each level only tests what survived the previous one.

<table>
  <tr><td align="center">
    <a href="Docs/Images/ModelCulling.png"><img src="Docs/Images/GpuDriven6.png" alt="Model culling result" width="100%" /></a>
    <br /><i>↑ <b>Model culling:</b> whole objects are tested first. NVIDIA Bistro is a single model built from many meshes, so here it is kept or dropped as one unit.</i>
  </td></tr>

  <tr><td align="center">
    <a href="Docs/Images/MeshCulling.png"><img src="Docs/Images/GpuDriven7.png" alt="Mesh culling result" width="100%" /></a>
    <br /><i>↑ <b>Mesh culling:</b> every mesh inside a visible model is tested on its own, so only the visible parts of Bistro remain.</i>
  </td></tr>

  <tr><td align="center">
    <a href="Docs/Images/MeshletCulling.png"><img src="Docs/Images/GpuDriven8.png" alt="Meshlet culling result" width="100%" /></a>
    <br /><i>↑ <b>Meshlet culling:</b> the task shader tests every meshlet of the remaining meshes, the finest level of the hierarchy.</i>
  </td></tr>
</table>

## GPU-Driven BVH building and culling

The fourth level sits above the models. Models are grouped into spatial chunks organized in a BVH, so large parts of the scene can be rejected with a single test.

<table>
  <tr><td align="center">
    <a href="Docs/Images/ChunkGPU.png"><img src="Docs/Images/GpuDriven9.png" alt="GPU-generated Morton BVH" width="100%" /></a>
    <br /><i>↑ <b>GPU-generated BVH</b> built from Morton codes, used for static entities.</i>
  </td></tr>

  <tr><td align="center">
    <a href="Docs/Images/ChunkCPU.png"><img src="Docs/Images/GpuDriven10.png" alt="CPU-generated BVH" width="100%" /></a>
    <br /><i>↑ <b>CPU-generated BVH</b> used for static entities. (Takes too much time to generate...)</i>
  </td></tr>
</table>

## Virtualized Shadow Mapping

Shadows use the same GPU-driven approach as the main view. Every shadow caster goes through the same four-level culling hierarchy (Chunk → Model → Mesh → Meshlet), and only what survives is rendered with indirect draw calls. All shadow maps live in one 4K atlas, and each light gets its own region in it. Like the rest of the pipeline, shadows can be switched to CPU-driven mode at runtime.

### Directional Lights (Cascades)
Directional lights use cascades, each with its own region in the atlas.

![Directional Light Atlas](Docs/Images/DirLightAtlas.png)
![Directional Light Simulation](Docs/Images/DirLightShadow.png)

### Point Lights (Omnidirectional)
Omnidirectional shadows are mapped by allocating 3x2 chunks for the cube faces and projecting them flattened into the virtual 4K shadow map.

![Point Light Atlas](Docs/Images/PointLightAtlas.png)
![Point Light Simulation](Docs/Images/PointLightShadow.png)

### Spot Lights
Similar to the other light types, each spot light manages its own localized atlas region within the virtualized shadow map.

![Spot Light Atlas](Docs/Images/SpotLightAtlas.png)
![Spot Light Simulation](Docs/Images/SpotLightShadow.png)

## Forward+ Lighting

The engine includes several Forward+ techniques that can be switched at runtime: **Harada**, **Wicked**, **Doom** and **DHAC**, my own Dual-HiZ Adaptive Clustered Forward+ ([Budapest Graphics Forum 2026 talk](https://synapseengine.dev/Presentations/Budapest_Graphics_Forum_2026_DHAC.pdf)). Every parameter, from tile size and depth slicing to the light culling path, can be changed live.

<table>
  <tr><td align="center">
    <a href="Docs/Images/Forward1.png"><img src="Docs/Images/Forward1.png" alt="Intel Sponza lit with Forward+" width="100%" /></a>
    <br /><i>↑ Intel Sponza lit by 4096 point + 4096 spot lights with Forward+.</i>
  </td></tr>

  <tr><td align="center">
    <a href="Docs/Images/Forward2.png"><img src="Docs/Images/Forward2.png" alt="Light count heatmap" width="100%" /></a>
    <br /><i>↑ <b>Light heatmap:</b> the number of lights affecting each tile, from blue (few) to red (many).</i>
  </td></tr>

  <tr><td align="center">
    <a href="Docs/Images/Forward3.png"><img src="Docs/Images/Forward3.png" alt="DHAC cluster visualization" width="100%" /></a>
    <br /><i>↑ <b>DHAC clusters</b> seen from a debug camera. Clusters adapt to the Hi-Z depth data and fit tightly around the geometry.</i>
  </td></tr>

  <tr><td align="center">
    <a href="Docs/Images/Forward4.png"><img src="Docs/Images/Forward4.png" alt="Harada cluster visualization" width="100%" /></a>
    <br /><i>↑ <b>Harada clusters</b> of the same view, for comparison.</i>
  </td></tr>
</table>

# IV. PRESENTATIONS

| Date | Title | Type | Venue | Lang |
| :--- | :--- | :--- | :--- | :---: |
| Dec 2026 | Master’s thesis *(coming soon)* | MSc thesis | BME VIK | `HU` |
| Nov 2026 | High-performance GPU-driven rendering techniques on next-generation graphics hardware *(coming soon)* | Thesis | Scientific Students’ Association (TDK), BME VIK | `HU` |
| Nov 2026 | Synapse Engine, a high-performance open-source engine for research and education *(coming soon)* | Thesis | Innovation TDK (IDK), BME VIK | `HU` |
| Oct 2026 | [**Dual-HiZ Adaptive Clustered Forward+**](https://synapseengine.dev/Presentations/Budapest_Graphics_Forum_2026_DHAC.pdf) | Talk | Budapest Graphics Forum 2026, October 14 | `EN` |
| Aug 2026 | [**Synapse Engine technical deep dive**](https://synapseengine.dev/Presentations/SynapseEnginePresentation.pdf) | Deep dive | 250 pages | `EN` |
| May 2026 | [**High-Performance GPU-Driven Rendering**](https://synapseengine.dev/Presentations/Grafgeo_High_Performance_Gpu_Driven_Rendering.pdf) | Paper | GRAFGEO, Hungarian Conference on Computer Graphics and Geometry | `EN` |
| May 2026 | [**High-Performance GPU-Driven Rendering**](https://synapseengine.dev/Presentations/BEMUTATO_GRAFGEO_TAMAS_PETER.pdf) | Talk | GRAFGEO conference presentation | `HU` |
| Earlier | [**Synapse Engine v1.1**](https://synapseengine.dev/Presentations/SynapseEngine_v1.1.pdf) | Slides | University Project Laboratory 2, BME | `HU` |
| Earlier | [**Synapse Engine v1.0**](https://synapseengine.dev/Presentations/SynapseEngine_v1.0.pdf) | Slides | University Project Laboratory, BME | `HU` |

# V. BUILD

We use **xmake** for seamless cross-platform building on Windows and Linux.

> Unless stated otherwise, all `xmake` commands should be executed from the `SynapseEngine` directory (the repository root), where the `xmake.lua` file is located.

---

### Windows Setup

#### 1. Install Xmake

You can install **xmake** using PowerShell via **winget** or **Chocolatey**.

```powershell
winget install xmake

# or

choco install xmake
```

#### 2. Clone the Repository

Clone the repository along with its submodules.

```bash
git clone --recursive https://github.com/TamasPetii/SynapseEngine.git
```

If the repository has already been cloned, initialize or update the submodules:

```bash
git submodule update --init --recursive
```

#### 3. Bootstrap vcpkg

```powershell
cd External/vcpkg
.\bootstrap-vcpkg.bat
cd ..\..
cd SynapseEngine/
```

---

### IDE Integration (Windows)

#### Visual Studio Code

Install the **Xmake** extension for Visual Studio Code.

The extension provides:

- Xmake Explorer
- Target Editor
- Build Mode selector (Debug / Release / Dist / Performance)
- Build & Run buttons

![Xmake Visual Studio Code](Docs/Images/XmakeVsCode.png)

#### Visual Studio 2026 (.sln)

Generate a native Visual Studio solution:

```bash
xmake project -k vsxmake -m "debug,release,dist,performance" .
```

#### CMake + Visual Studio 2026

Generate a `CMakeLists.txt` for traditional CMake workflows:

```bash
xmake project -k cmake -m "debug,release,dist,performance" .
```

#### CLion

SynapseEngine integrates perfectly with CLion using the official Xmake plugin.

1. **Install the Plugin:** Open CLion, navigate to Settings > Plugins, search for **Xmake**, and install it from the marketplace.
2. **Xmake Tool Window:** After opening the project, you will find the Xmake tool window situated in the bottom-left corner of the IDE. You can use this panel to manage the project, select your build targets, switch build modes, and compile the engine directly.

![CLion Xmake Tool Window](Docs/Images/ClionXmakePlugin.png)
*The Xmake tool window located at the bottom left for building the project.*

3. **Run & Debug Configurations:** While the plugin seamlessly handles the build process, the launch and debug options must be configured manually. Go to the **Run/Debug Configurations** menu, create a new configuration, and manually set the executable path pointing to the binary compiled by xmake.

![CLion Run/Debug Configuration](Docs/Images/ClionRunConfig.png)
*Manual setup for Run and Debug configurations in CLion.*

---

### Linux Setup (Ubuntu)

> **Important**
>
> SynapseEngine requires **GCC 14**. Both **vcpkg** and the engine **must** be built using the exact same compiler (`gcc-14` / `g++-14`) to guarantee ABI compatibility and consistent standard library behavior.

#### 1. Install Dependencies

```bash
sudo apt-get update

sudo apt-get install -y \
    gcc-14 \
    g++-14 \
    build-essential \
    pkg-config \
    autoconf \
    autoconf-archive \
    automake \
    libtool \
    m4 \
    zip \
    unzip \
    curl \
    nasm \
    yasm \
    libx11-dev \
    libxcursor-dev \
    libxrandr-dev \
    libxinerama-dev \
    libxi-dev \
    libxext-dev \
    libxrender-dev \
    libxtst-dev \
    libxcb1-dev \
    libx11-xcb-dev \
    libgl1-mesa-dev \
    libxxf86vm-dev \
    libwayland-dev \
    libxkbcommon-dev
```

#### 2. Install Xmake

```bash
curl -fsSL https://xmake.io/shget.text | bash

source ~/.xmake/profile
```

#### 3. Clone the Repository

```bash
git clone --recursive https://github.com/TamasPetii/SynapseEngine.git

cd SynapseEngine
```

#### 4. Configure the Compiler

Ensure that **both vcpkg and SynapseEngine use GCC 14**.

```bash
export CC=gcc-14
export CXX=g++-14
```

#### 5. Bootstrap vcpkg

```bash
cd External/vcpkg

./bootstrap-vcpkg.sh

cd ../..
```

#### 6. Configure & Build

Configure the project using the GCC 14 toolchain and build it.

```bash
cd SynapseEngine

xmake f -p linux -a x64 -m release --cc=gcc-14 --cxx=g++-14 -y

xmake
```

> The **Visual Studio Code Xmake extension** works on Linux exactly the same way as on Windows, providing a seamless graphical workflow for configuring, building, and running the engine.

# VI. AI Disclosure

> [!IMPORTANT]
> Not a single line of code or idea went into this engine that I have not reviewed, that I don't understand, or that I couldn't explain.

I have been building engines for **three to four** years, and I learned computer graphics the hard way, long before AI existed.

| Project | AI usage |
| :--- | :--- |
| [**Dendrite Engine**](https://github.com/TamasPetii/DendriteEngine) (BSc thesis) | Written before AI existed |
| [**Synapse Engine v1**](https://github.com/TamasPetii/SynapseEngine/tree/v1-engine-old) | Written almost entirely without AI |
| [**Synapse Engine v2**](https://github.com/TamasPetii/SynapseEngine/tree/v2-engine-old) (MSc thesis) | AI-assisted, mainly with Gemini Pro 3.1 |
| **Today** | Gemini Neon High and AI agents, always as assistants |

### How a feature is made

Take Nanite-style virtualized geometry, the next big feature I am working on.

1. **Start from what I know:** The current engine, the hierarchical culling and everything around rendering and model representation are already in my head.
2. **Understand the idea:** I learn the core concepts from talks and videos, and I discuss them back and forth with AI, the way I would with a mentor or a thesis consultant.
3. **Let it settle:** I go through it in several rounds. Even if I think I understand it, I step away for a while and then come back to discuss it again. (This is what I call building a mental model... :D)
4. **Connect it to the engine:** Sometimes I ask for sample code to see an idea more clearly. I always map it to what I have already written, so I can build in my head how it would fit into the engine.
5. **Know it will work:** I only move on when the whole topic has come together in my head, I am sure it will work, and I know exactly what needs to change and where.
6. **Assisted coding:** This is the first point where AI writes code. Before it starts, I describe what to write, where it goes and how it connects to the rest. The code always starts from my own design.
7. **Make it clean:** The goal is not just to have Nanite working in the engine. It has to be well thought out, modular and easy to read and understand. The Forward+ pipeline is a good example of this.

### Why it matters

> [!NOTE]
> With AI, anyone can write code today, and with enough effort anyone can put together a high-performance GPU-driven engine. That is not my goal. I want an engine that is deeply thought through and cleanly built, one that researchers and university students can use to learn from, and also for real research and prototyping.

# VII. Licensing

SynapseEngine is dual-licensed:

- GNU Affero General Public License v3.0 (AGPLv3) for open-source and
  other uses where the AGPLv3 terms are acceptable.
- Commercial License for proprietary and closed-source products.

The AGPLv3 license does not restrict commercial use. However, if you
incorporate SynapseEngine into a proprietary or closed-source product
and do not wish to comply with the AGPLv3 copyleft requirements, you
must obtain a commercial license.

For commercial licensing inquiries: **contact@synapseengine.dev**















