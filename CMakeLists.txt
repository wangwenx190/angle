# Windows SDK build of ANGLE. Use the same source groups as the GN D3D11 backend.
cmake_minimum_required(VERSION 3.24)
project(AngleQt LANGUAGES C CXX)
find_package(Python3 REQUIRED COMPONENTS Interpreter)
set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(zlib "${CMAKE_CURRENT_SOURCE_DIR}/../../qtbase/src/3rdparty/zlib/src")
set(d3d src/libANGLE/renderer/d3d)
function(angle_sources out manifest)
    set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS "${manifest}")
    file(READ "${manifest}" text)
    set(files "")
    foreach(group IN LISTS ARGN)
        string(REGEX MATCH "(^|\n)[ \t]*${group}[ \t]*=[^[]*\\[[^]]*\\]" block "${text}")
        if(NOT block)
            message(FATAL_ERROR "Missing ${group} in ${manifest}")
        endif()
        string(REGEX MATCHALL "[A-Za-z0-9_./-]+\\.(cpp|cc|c)\"" paths "${block}")
        string(REPLACE "\"" "" paths "${paths}")
        list(APPEND files ${paths})
    endforeach()
    set(${out} "${files}" PARENT_SCOPE)
endfunction()

angle_sources(core src/libGLESv2.gni libangle_common_sources libangle_common_shader_state_sources
    xxhash_sources libangle_image_util_sources libangle_gpu_info_util_sources
    libangle_gpu_info_util_win_sources libangle_sources libglesv2_entry_point_sources libglesv2_sources)
angle_sources(compiler src/compiler.gni angle_preprocessor_sources angle_translator_sources
    angle_translator_essl_symbol_table_sources angle_translator_hlsl_sources)
angle_sources(backend ${d3d}/d3d_backend.gni d3d_shared_sources d3d11_backend_sources)
list(TRANSFORM backend PREPEND "${d3d}/")
list(APPEND backend ${d3d}/d3d11/win32/NativeWindow11Win32.cpp
    src/libANGLE/renderer/dxgi_format_map_autogen.cpp
    src/libANGLE/renderer/dxgi_support_table_autogen.cpp)
list(APPEND core src/common/angle_version_info.cpp src/libANGLE/capture/FrameCapture_mock.cpp
    src/libANGLE/capture/serialize_mock.cpp src/common/backtrace_utils_noop.cpp src/common/system_utils_win.cpp
    src/common/system_utils_win32.cpp src/image_util/AstcDecompressorNoOp.cpp)

set(bin "${CMAKE_CURRENT_BINARY_DIR}")
string(REPLACE ";" " " inputs "${core};${backend};${compiler}")
file(WRITE "${bin}/program.rsp" "${inputs}")
execute_process(COMMAND "${Python3_EXECUTABLE}" src/commit_id.py gen "${bin}/angle_commit.h.tmp"
    WORKING_DIRECTORY "${CMAKE_CURRENT_SOURCE_DIR}" COMMAND_ERROR_IS_FATAL ANY)
execute_process(COMMAND "${Python3_EXECUTABLE}" src/program_serialize_data_version.py
    "${bin}/ANGLEShaderProgramVersion.h.tmp" "${bin}/program.rsp"
    WORKING_DIRECTORY "${CMAKE_CURRENT_SOURCE_DIR}" COMMAND_ERROR_IS_FATAL ANY)

foreach(header angle_commit.h ANGLEShaderProgramVersion.h)
    configure_file("${bin}/${header}.tmp" "${bin}/${header}" COPYONLY)
endforeach()

add_library(libGLESv2 ${core} ${compiler} ${backend})
set(zlib_sources src/libANGLE/angletypes.cpp src/libANGLE/MemoryProgramCache.cpp
    src/libANGLE/Program.cpp)
foreach(file adler32 crc32 deflate inflate inffast inftrees trees zutil compress)
    target_sources(libGLESv2 PRIVATE "${zlib}/${file}.c")
    list(APPEND zlib_sources "${zlib}/${file}.c")
endforeach()
set_source_files_properties(${zlib_sources} PROPERTIES COMPILE_DEFINITIONS QT_BUILD_STANDALONE_ZLIB)
add_library(libEGL src/libEGL/libEGL_autogen.cpp)
target_link_libraries(libGLESv2 PRIVATE dxguid d3d11 dxgi user32 gdi32 setupapi version synchronization)
target_link_libraries(libEGL PRIVATE libGLESv2)
foreach(target libGLESv2 libEGL)
    target_include_directories(${target} PRIVATE include src src/common/base src/common/third_party/xxhash/src "${bin}" "${zlib}")
    target_compile_definitions(${target} PRIVATE NOMINMAX WIN32_LEAN_AND_MEAN _CRT_SECURE_NO_WARNINGS
        ANGLE_ENABLE_D3D11 ANGLE_ENABLE_HLSL ANGLE_ENABLE_SHARE_CONTEXT_LOCK=1
        ANGLE_ENABLE_CONTEXT_MUTEX=1 GL_GLEXT_PROTOTYPES EGL_EGLEXT_PROTOTYPES
        GL_APICALL= EGLAPI=)
    target_compile_options(${target} PRIVATE /bigobj /utf-8)
    if(BUILD_SHARED_LIBS)
        target_sources(${target} PRIVATE src/${target}/${target}_autogen.def)
    else()
        target_compile_definitions(${target} PRIVATE ANGLE_EXPORT=)
    endif()
endforeach()
target_compile_definitions(libGLESv2 PRIVATE LIBGLESV2_IMPLEMENTATION LIBANGLE_IMPLEMENTATION)
install(TARGETS libEGL libGLESv2)
install(DIRECTORY include/ DESTINATION include)
