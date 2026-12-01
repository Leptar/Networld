#!/usr/bin/env python
import os
import sys

env = SConscript("godot-cpp/SConstruct")

VariantDir("build/src", "src", duplicate=0)
VariantDir("build/thirdparty", "thirdparty", duplicate=0)

def collect_cpp_sources(root_dir, build_dir):
    files = []
    for root, _, filenames in os.walk(root_dir):
        for filename in sorted(filenames):
            if filename.endswith(".cpp"):
                rel_path = os.path.relpath(os.path.join(root, filename), root_dir)
                files.append(os.path.join(build_dir, rel_path).replace("\\", "/"))
    return files


env.Append(CPPPATH=["src/", "src/core/", "src/godot/"])
sources = collect_cpp_sources("src", "build/src")

env.Append(CPPPATH=["thirdparty/flecs"])
sources.append("build/thirdparty/flecs/flecs.c")

if env["platform"] == "windows":
    env.Append(LIBS=["ws2_32"])
    env.Append(CXXFLAGS=["/std:c++20"])
else:
   env.Append(CXXFLAGS=["-std=c++20"])
   
if env["platform"] == "macos":
    library = env.SharedLibrary(
        "demo/bin/Networld.{}.{}.framework/Networld.{}.{}".format(
            env["platform"], env["target"], env["platform"], env["target"]
        ),
        source=sources,
    )
elif env["platform"] == "ios":
    if env["ios_simulator"]:
        library = env.StaticLibrary(
            "demo/bin/Networld.{}.{}.simulator.a".format(env["platform"], env["target"]),
            source=sources,
        )
    else:
        library = env.StaticLibrary(
            "demo/bin/Networld.{}.{}.a".format(env["platform"], env["target"]),
            source=sources,
        )
else:
    library = env.SharedLibrary(
        "demo/bin/Networld{}{}".format(env["suffix"], env["SHLIBSUFFIX"]),
        source=sources,
    )



Default(library)