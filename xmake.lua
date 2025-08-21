-- set minimum xmake version
set_xmakever("2.8.2")

-- globals
PROJECT_NAME = "NiAddExtraDataFix"

-- includes
includes("lib/commonlibsse-ng")

-- set project
set_project(PROJECT_NAME)
set_version("0.0.1")
set_license("GPL-3.0")

-- set defaults
set_languages("c++23")
set_warnings("allextra")

-- set policies
set_policy("package.requires_lock", true)

-- add rules
add_rules("mode.debug", "mode.releasedbg")
add_rules("plugin.vsxmake.autoupdate")

add_requires("xbyak")
set_config("skse_xbyak", true)

-- targets
target(PROJECT_NAME)
    -- add dependencies to target
    add_deps("commonlibsse-ng")

    -- add commonlibsse-ng plugin
    add_rules("commonlibsse-ng.plugin", {
        name = PROJECT_NAME,
        author = "UaineMazoku",
        description = "Patch for mods built with broken NiObjectNET::AddExtraData function"
    })

    -- add src files
    add_files("src/**.cpp")
    add_headerfiles("src/**.h")
    add_includedirs("src")
    set_pcxxheader("src/pch.h")