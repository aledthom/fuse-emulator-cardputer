include(ExternalProject)
find_package(PkgConfig REQUIRED)
pkg_check_modules(SPECTRUM REQUIRED IMPORTED_TARGET libspectrum>=1.5.0)
pkg_check_modules(GLIB REQUIRED IMPORTED_TARGET glib-2.0)
find_package(ALSA REQUIRED)
find_program(FUSE_MAKE make REQUIRED)
set(fuse_vendor "${PROJECT_SOURCE_DIR}/third_party/fuse")
set(fuse_adapter "${PROJECT_SOURCE_DIR}/src/emulator")
# A changed integration patch needs a fresh extraction. Never reapply it to
# an already patched source tree from a previous incremental build.
set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS "${fuse_vendor}/frontend.patch")
file(SHA256 "${fuse_vendor}/frontend.patch" fuse_patch_hash)
string(SUBSTRING "${fuse_patch_hash}" 0 12 fuse_revision)
set(fuse_prefix "${CMAKE_CURRENT_BINARY_DIR}/fuse-${fuse_revision}")
set(fuse_build "${fuse_prefix}/build")
# The Debian dfsg archive excludes ROMs and their automake fragment. Use the
# shipped configure/Makefile.in and only request source and object targets.
set(fuse_make_args -o Makefile -o config.status -o config.h -o stamp-h1
    -o <SOURCE_DIR>/Makefile.in -f "${fuse_vendor}/Core.mk")
set(fuse_compiler_env "CC=${CMAKE_C_COMPILER}")
if(CMAKE_CROSSCOMPILING)
    set(fuse_host --host=${CM0_MULTIARCH})
    list(APPEND fuse_compiler_env
        "CC=${CMAKE_C_COMPILER} --sysroot=${CMAKE_SYSROOT}"
        "PKG_CONFIG_LIBDIR=$ENV{PKG_CONFIG_LIBDIR}" "PKG_CONFIG_SYSROOT_DIR=${CMAKE_SYSROOT}")
endif()
ExternalProject_Add(fuse_upstream
    URL "${fuse_vendor}/fuse-emulator_1.6.0+dfsg1.orig.tar.xz"
    URL_HASH SHA256=a5db9f99049dc5502b74ab12821aaff40cf39eb89c7d403ef02296673dbbbf16
    DOWNLOAD_EXTRACT_TIMESTAMP FALSE
    PATCH_COMMAND patch -p1 -i "${fuse_vendor}/frontend.patch"
    PREFIX "${fuse_prefix}"
    BINARY_DIR "${fuse_build}"
    CONFIGURE_COMMAND ${CMAKE_COMMAND} -E env ${fuse_compiler_env}
        "CPPFLAGS=-I${fuse_adapter} $ENV{CPPFLAGS}"
        <SOURCE_DIR>/configure ${fuse_host} --with-null-ui --without-gtk --without-x --without-sdl
        --disable-sockets --without-joystick --without-libxml2 --without-png
        --with-audio-driver=alsa --with-roms-dir=/usr/share/spectrum-roms --prefix=/usr
    BUILD_COMMAND ${FUSE_MAKE} ${fuse_make_args} generated
        COMMAND ${FUSE_MAKE} -j4 ${fuse_make_args} libfuse-core.a
    BUILD_ALWAYS TRUE
    BUILD_BYPRODUCTS "${fuse_build}/libfuse-core.a"
    INSTALL_COMMAND "")
add_library(fuse_core STATIC IMPORTED)
set_target_properties(fuse_core PROPERTIES IMPORTED_LOCATION "${fuse_build}/libfuse-core.a"
    INTERFACE_INCLUDE_DIRECTORIES "${fuse_adapter}"
    INTERFACE_LINK_LIBRARIES "PkgConfig::SPECTRUM;PkgConfig::GLIB;ALSA::ALSA;ZLIB::ZLIB;m")
add_dependencies(fuse_core fuse_upstream)
