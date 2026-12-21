Saturnin is a Sega Saturn emulator

[![MSBuild](https://github.com/rtoumazet/saturnin/actions/workflows/cmake.yml/badge.svg)](https://github.com/rtoumazet/saturnin/actions/workflows/cmake.yml)
[![Reliability Rating](https://sonarcloud.io/api/project_badges/measure?project=rtoumazet_saturnin&metric=reliability_rating)](https://sonarcloud.io/summary/new_code?id=rtoumazet_saturnin)
[![Maintainability Rating](https://sonarcloud.io/api/project_badges/measure?project=rtoumazet_saturnin&metric=sqale_rating)](https://sonarcloud.io/summary/new_code?id=rtoumazet_saturnin)
[![Security Rating](https://sonarcloud.io/api/project_badges/measure?project=rtoumazet_saturnin&metric=security_rating)](https://sonarcloud.io/summary/new_code?id=rtoumazet_saturnin)

### How do I get set up? ###

  #### Configuration and build ####

  Saturnin requires Windows 10 or Windows 11 (x64 only), Visual Studio 2026 (18.10 or later), CMake 4.4 or later, and [vcpkg](https://github.com/Microsoft/vcpkg). Set `VCPKG_ROOT` to your vcpkg installation and make sure the Visual Studio C++ workload is installed.

  Visual Studio Code is also supported as an alternative IDE — install the [C++](https://marketplace.visualstudio.com/items?itemName=ms-vscode.cpptools) and [CMake Tools](https://marketplace.visualstudio.com/items?itemName=ms-vscode.cmake-tools) extensions, then use the provided CMake presets (`windows-x64-debug`, `windows-x64-relwithdebinfo`, `windows-x64-release`) to configure and build.

  From the repository root, configure the x64 static build with CMake:

  ```powershell
  cmake -S . -B build -G "Visual Studio 18 2026" -A x64 `
    -DCMAKE_TOOLCHAIN_FILE="$env:VCPKG_ROOT/scripts/buildsystems/vcpkg.cmake" `
    -DVCPKG_TARGET_TRIPLET=x64-windows-static `
    -DVCPKG_OVERLAY_PORTS="$PWD/saturnin/lib/vcpkg-overlays"
  ```

  The vcpkg manifest in `vcpkg.json` supplies the dependencies and they are installed during configuration. Build the desired configuration with:

  ```powershell
  cmake --build build --config Debug --parallel
  cmake --build build --config RelWithDebInfo --parallel
  cmake --build build --config Release --parallel
  ```

  `RelWithDebInfo` replaces the former `DebugFast` configuration. 32-bit configurations are no longer supported. The executable and runtime assets are written below `build/bin/<configuration>`. They are handled using [vcpkg](https://github.com/Microsoft/vcpkg).

  CMake presets are also available as `windows-x64-debug`, `windows-x64-relwithdebinfo`, and `windows-x64-release`, with matching build presets. They use the same x64 static vcpkg triplet. Set the `external-build-root.binaryDir` value in `CMakePresets.json` to a suitable local build directory before using them.

  #### vcpkg overlay: glbinding (faster links) ####

  The repository carries a [vcpkg overlay port](https://learn.microsoft.com/en-us/vcpkg/concepts/overlay-ports) for `glbinding` in `saturnin/lib/vcpkg-overlays/glbinding/`: a copy of the builtin port plus one extra patch (`0005_remove_gl_whole_program_optimization.patch`) that removes the `/GL` (whole program optimization) flag glbinding 3.1.0 hardcodes for its Release build.

  Why it matters: when the MSVC linker meets a static library containing `/GL` objects, it silently restarts the whole link with `/LTCG` and disables incremental linking. For Saturnin this turned every `RelWithDebInfo`/`Release` link into a multi-minute link-time code generation pass, even though none of Saturnin's own code is compiled with `/GL`. Removing the flag changes no functionality (`/GL` is a pure optimization of glbinding's own code, a thin OpenGL binding layer) and brought a one-file `RelWithDebInfo` rebuild from ~4 minutes down to ~5 seconds. Without the overlay, links still work, they are just slow.

  The overlay is enabled through the `VCPKG_OVERLAY_PORTS` cache variable, already set in the provided CMake presets; the manual configure command above passes it too. Do not delete or move `saturnin/lib/vcpkg-overlays/` away from its location.

  Notes for maintainers:

  * The first configure on a new machine builds glbinding from the overlay (a few minutes, one-time); later configures restore it from the vcpkg binary cache.
  * Keep the overlay in sync with the builtin port: when the `vcpkg.json` baseline moves `glbinding` to a new version, refresh `saturnin/lib/vcpkg-overlays/glbinding/` from `$env:VCPKG_ROOT/ports/glbinding` and re-apply the `/GL` removal patch.
  * Save patch files as UTF-8 **without BOM**: vcpkg applies them with `git apply`, which rejects UTF-16 files with "No valid patches in input".
    
  List of used libraries for reference:
    
* [argagg](https://github.com/vietjtnguyen/argagg) : A simple C++11 command line argument parser.
* [date](https://github.com/HowardHinnant/date) :  A date and time library based on the C++11/14/17 <chrono> header.
* [embed](https://github.com/MKlimenko/embed) : std::embed implementation for the poor (C++17).
* [glbinding](https://github.com/cginternals/glbinding) : A C++ binding for the OpenGL API, generated using the gl.xml specification.
* [glfw3](https://github.com/glfw/glfw) : A multi-platform library for OpenGL, OpenGL ES, Vulkan, window and input.
* [glm](https://github.com/g-truc/glm) : OpenGL Mathematics (GLM).
* [dear imgui](https://github.com/ocornut/imgui) : Bloat-free Graphical User interface for C++ with minimal dependencies.
* [libconfig](https://github.com/hyperrealm/libconfig) : C/C++ library for processing configuration files.
* [libzip](https://github.com/nih-at/libzip) : A C library for reading, creating, and modifying zip archives.
* [libzippp](https://github.com/ctabin/libzippp) : C++ wrapper for libzip.
* [lodepng](https://github.com/lvandeve/lodepng) : PNG encoder and decoder in C and C++.
* [spdlog](https://github.com/gabime/spdlog) : Fast C++ logging library.
* [thread-pool](https://github.com/bshoshany/thread-pool) : A fast, lightweight, and easy-to-use C++17 thread pool library
### Contribution guidelines ###

* [Saturnin Style Guide](https://github.com/rtoumazet/saturnin/wiki/Saturnin-style-guide)

### Who do I talk to? ###

  * Runik (Renaud Toumazet)

  [![ko-fi](https://ko-fi.com/img/githubbutton_sm.svg)](https://ko-fi.com/S6S2122MKA)
