set_project("SynapseEngine")
set_version("1.0.0")

set_config("vcpkg", os.projectdir() .. "/../External/vcpkg")

set_allowedmodes("debug", "release", "dist", "performance")
add_rules("mode.debug", "mode.release")
-- add_rules("plugin.compile_commands.autoupdate", {outputdir = ".vscode"})

set_languages("c17", "cxx23")
set_warnings("allextra")
set_policy("build.warning", true)

set_targetdir("Binaries/$(os)-$(arch)/$(mode)")
set_objectdir("Intermediates/$(os)-$(arch)/$(mode)/$(name)")

if is_plat("windows") then
    add_cxflags("/bigobj", "/GR-", "/arch:AVX2")
elseif is_plat("linux") then
    add_cxxflags(
        "-include cstdint", 
        "-fno-rtti", 
        "-std=c++23", 
        {force = true}
    )
    
    add_cxflags(
        "-mavx2", 
        "-mbmi", 
        "-mpopcnt", 
        "-mlzcnt", 
        "-mf16c", 
        "-mfma", 
        "-mfpmath=sse",
        {force = true}
    )

    local vcpkg_linux = os.projectdir() .. "/../External/vcpkg/installed/x64-linux/lib"
    local vcpkg_dynamic = os.projectdir() .. "/../External/vcpkg/installed/x64-linux-dynamic/lib"

    add_linkdirs(vcpkg_linux, vcpkg_dynamic)
    add_rpathdirs(vcpkg_linux, vcpkg_dynamic)
    
    add_ldflags(
        "-Wl,-rpath-link=" .. vcpkg_linux,
        "-Wl,-rpath-link=" .. vcpkg_dynamic,
        {force = true}
    )
end

add_includedirs(
    ".",
    "../External/vulkan_radix_sort/include",
    "../External/ImGuiFileDialog",
    "../External/imgui-node-editor",
    "../External/IconFontCppHeaders",
    "../External/ImGuizmo/src",
    "../External/im-neo-sequencer",
    "../External/LightUSD/src"
)

add_defines('SYN_PROJECT_ROOT="' .. os.projectdir():gsub('\\', '/') .. '"')

add_defines(
    "_SILENCE_CXX23_ALIGNED_STORAGE_DEPRECATION_WARNING",
    "USE_STD_FILESYSTEM",
    "VK_ENABLE_BETA_EXTENSIONS",
    "SPIRV_REFLECT_USE_SYSTEM_SPIRV_H",
    "GLM_FORCE_DEPTH_ZERO_TO_ONE",
    "NOMINMAX",
    "WIN32_LEAN_AND_MEAN",
    "_CRT_SECURE_NO_WARNINGS",
    "JPH_DEBUG_RENDERER",
    "JPH_OBJECT_STREAM",
    "JPH_USE_AVX2",
    "JPH_USE_AVX",
    "JPH_USE_SSE4_1",
    "JPH_USE_SSE4_2",
    "JPH_USE_LZCNT",
    "JPH_USE_TZCNT",
    "JPH_USE_F16C",
    "JPH_USE_FMADD",
    "KHRONOS_STATIC"
)

if is_plat("windows") then
    add_defines("JPH_FLOATING_POINT_EXCEPTIONS_ENABLED")
end

if is_mode("debug") then
    add_defines("SYN_DEBUG", "_DEBUG")
    if is_plat("windows") then set_runtimes("MDd") end
elseif is_mode("release") then
    add_defines("SYN_RELEASE", "NDEBUG")
    if is_plat("windows") then set_runtimes("MD") end
elseif is_mode("dist") then
    add_defines("SYN_DIST", "NDEBUG")
    if is_plat("windows") then set_runtimes("MD") end
    set_optimize("fastest")
    set_symbols("none")
    set_policy("build.optimization.lto", true)
elseif is_mode("performance") then
    add_defines("SYN_PERFORMANCE", "SYN_DIST", "NDEBUG")
    if is_plat("windows") then set_runtimes("MD") end
    set_optimize("fastest")
    set_symbols("none")
    set_policy("build.optimization.lto", true)
end

local vulkan_loader_name = is_plat("linux") and "vcpkg::vulkan-loader[xcb,xlib,wayland]" or "vcpkg::vulkan-loader"

local vulkan_loader_cfg = {
    shared = false,
    debug = is_mode("debug"),
    runtimes = (is_plat("windows") and (is_mode("debug") and "MDd" or "MD")) or nil
}

add_requires(vulkan_loader_name, {configs = vulkan_loader_cfg})

local imgui_name = "vcpkg::imgui[docking-experimental,glfw-binding,vulkan-binding]"

local imgui_cfg = {
    shared = false,
    debug = is_mode("debug"),
    runtimes = (is_plat("windows") and (is_mode("debug") and "MDd" or "MD")) or nil
}

add_requires(imgui_name, {configs = imgui_cfg})

local ffmpeg_name = "vcpkg::ffmpeg"

local ffmpeg_cfg = {
    shared = is_plat("linux"),
    debug = is_mode("debug"),
    runtimes = (is_plat("windows") and (is_mode("debug") and "MDd" or "MD")) or nil
}

add_requires(ffmpeg_name, {configs = ffmpeg_cfg})

local vcpkg_packages = {
    "vcpkg::glm",
    "vcpkg::glfw3",
    "vcpkg::vulkan-headers",
    "vcpkg::vulkan-memory-allocator",
    "vcpkg::shaderc",
    "vcpkg::glslang",
    "vcpkg::spirv-tools",
    "vcpkg::volk",
    "vcpkg::assimp",
    "vcpkg::meshoptimizer",
    "vcpkg::stb",
    "vcpkg::nlohmann-json",
    "vcpkg::gli",
    "vcpkg::gtest",
    "vcpkg::spirv-reflect",
    "vcpkg::spirv-headers",
    "vcpkg::taskflow",
    "vcpkg::joltphysics[debugrenderer]",
    "vcpkg::tinyxml2",
    "vcpkg::yaml-cpp",
    "vcpkg::tomlplusplus",
    "vcpkg::nanosvg",
    "vcpkg::tinygltf",
    "vcpkg::box3d",
    "vcpkg::miniaudio",
    "vcpkg::shader-slang",
    "vcpkg::tinyexr",
    "vcpkg::tiff",
    "vcpkg::ktx"
}

for _, pkg in ipairs(vcpkg_packages) do
    local cfg = {shared = false}
    if is_mode("debug") then
        cfg.debug = true
        if is_plat("windows") then cfg.runtimes = "MDd" end
    else
        if is_plat("windows") then cfg.runtimes = "MD" end
    end
    add_requires(pkg, {configs = cfg})
end

add_packages(imgui_name, ffmpeg_name, vulkan_loader_name, table.unpack(vcpkg_packages))

if is_plat("windows") then
    add_syslinks(
        "ws2_32",
        "secur32",
        "bcrypt",
        "crypt32",
        "ncrypt",
        "mfuuid",
        "strmiids",
        "ole32",
        "user32",
        "gdi32",
        "shell32"
    )
elseif is_plat("linux") then
    add_syslinks("pthread", "dl", "m")
end

add_defines("nsel_CONFIG_SELECT_EXPECTED=1")

package("lightusd")
    set_sourcedir(path.join(os.scriptdir(), "../External/LightUSD"))
    add_deps("cmake")
    add_links("lightusd_static")

    if is_plat("linux") then
        add_syslinks("dl", "pthread")
    end

    on_install(function (package)
        local configs = {
            "-DBUILD_SHARED_LIBS=OFF",
            "-DLIGHTUSD_BUILD_SHARED_LIBS=OFF",
            "-DLIGHTUSD_BUILD_TESTS=OFF",
            "-DLIGHTUSD_BUILD_EXAMPLES=OFF",
            "-DLIGHTUSD_BUILD_BENCHMARKS=OFF",
            "-DLIGHTUSD_BUILD_TOOLS=OFF",
            "-DLIGHTUSD_BUILD_GUI_VIEWER=OFF",
            "-DLIGHTUSD_WITH_C_API=OFF",
            "-DLIGHTUSD_WITH_USD_TO_GLTF=OFF",
            "-DLIGHTUSD_WITH_TEXTOOLS=OFF",
            "-DLIGHTUSD_WITH_EXR=OFF",
            "-DLIGHTUSD_USE_CCACHE=OFF",
            "-DLIGHTUSD_NO_WERROR=ON",
            "-DLIGHTUSD_NO_STB_IMAGE_IMPLEMENTATION=OFF",
            "-DLIGHTUSD_NO_STB_IMAGE_WRITE_IMPLEMENTATION=ON"
        }


        table.insert(configs, "-DCMAKE_BUILD_TYPE=" .. (package:is_debug() and "Debug" or "Release"))

        local builddir = path.join(package:cachedir(), "cmake-build")
        import("package.tools.cmake").build(package, configs, {builddir = builddir, target = "lightusd_static"})

        local libname = package:is_plat("windows") and "lightusd_static.lib" or "liblightusd_static.a"
        local libs = os.files(path.join(builddir, "**" .. libname))
        assert(#libs > 0, "lightusd_static library not found in " .. builddir)
        for _, f in ipairs(libs) do
            os.cp(f, package:installdir("lib"))
        end
    end)
package_end()

add_requires("lightusd", {configs = {
    debug = is_mode("debug"),
    runtimes = (is_plat("windows") and (is_mode("debug") and "MDd" or "MD")) or nil
}})
    
target("Engine")
    set_kind("shared")

    add_files("Engine/**.cpp")

    add_headerfiles(
        "Engine/**.h",
        "Engine/**.hpp",
        "Engine/**.glsl",
        "Engine/**.vert",
        "Engine/**.frag",
        "Engine/**.comp",
        "Engine/**.geom",
        "Engine/**.mesh",
        "Engine/**.task",
        "Engine/**.json"
    )

    add_packages("lightusd")
    
    add_defines("SYN_BUILD_DLL", "VK_NO_PROTOTYPES")

target("EditorCore")
    set_kind("static")
    add_files("EditorCore/**.cpp")
    add_headerfiles("EditorCore/**.h", "EditorCore/**.hpp")
    add_deps("Engine")

target("Editor")
    set_kind("binary")

    before_build(function (target)
        import("locgen", { rootdir = path.join(os.projectdir(), "Tools", "LocGen") })
        locgen.generate(os.projectdir())
    end)

    add_files(
        "Editor/**.cpp", 
        "../External/ImGuiFileDialog/*.cpp", 
        "../External/imgui-node-editor/*.cpp",
        "../External/ImGuizmo/src/*.cpp",
        "../External/im-neo-sequencer/*.cpp"
    )
    add_headerfiles("Editor/**.h", "Editor/**.hpp")
    add_deps("Engine", "EditorCore")
    if is_plat("linux") then
        add_syslinks("X11")
    end
    set_rundir("$(projectdir)")

    on_load(function (target)
        local asset_dir = path.join(os.projectdir(), "Assets")
        
        if not os.isdir(asset_dir) then
            import("net.http")
            import("utils.archive.extract")

            local zip_path = path.join(os.projectdir(), "Assets.zip")
            local url = "https://github.com/TamasPetii/SynapseEngine/releases/latest/download/Assets.zip"

            http.download(url, zip_path)

            print(" Download complete! Extracting to: " .. os.projectdir())
            
            extract(zip_path, os.projectdir())

            os.rm(zip_path)
            
            print("=================================================")
            print(" Assets successfully downloaded and installed!")
            print("=================================================")
        end
    end)

target("UnitTests")
    set_kind("binary")
    add_files("UnitTests/**.cpp")
    add_headerfiles("UnitTests/**.h", "UnitTests/**.hpp")
    add_deps("Engine")

task("locgen")
    set_menu {
        usage = "xmake locgen",
        description = "Generate C++ localization key tree from Editor/Localization/Languages/en.json"
    }
    on_run(function ()
        import("locgen", { rootdir = path.join(os.projectdir(), "Tools", "LocGen") })
        locgen.generate(os.projectdir())
    end)