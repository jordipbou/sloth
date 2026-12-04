cmake_minimum_required(VERSION 3.17...3.30)
project(sloth-repl LANGUAGES C)

# The Rom configuration embeds the Forth runtime in the
# executable. Debug and Release are host-file builds; only
# Rom compiles the image.
if(CMAKE_CONFIGURATION_TYPES)
	set(CMAKE_CONFIGURATION_TYPES
			"Debug;Release;RelWithDebInfo;Rom"
			CACHE STRING "" FORCE)
endif()
set(CMAKE_C_FLAGS_ROM
		"${CMAKE_C_FLAGS_RELEASE}"
		CACHE STRING "C flags for the Rom configuration")
set(CMAKE_CXX_FLAGS_ROM
		"${CMAKE_CXX_FLAGS_RELEASE}"
		CACHE STRING "C++ flags for the Rom configuration")
set(CMAKE_EXE_LINKER_FLAGS_ROM
		"${CMAKE_EXE_LINKER_FLAGS_RELEASE}"
		CACHE STRING "Linker flags for the Rom configuration")

enable_testing()

option(SLOTH_BUILD_CPP
			 "Build the C++ compatibility targets" OFF)

# Do not open host files at runtime: the Rom image is the
# only file source. Needs an image (SLOTH_ROM_FILES).
option(SLOTH_NO_HOST_FILES "Disable the host file backend"
			 OFF)

# Embed the self-checking test scripts in the image, so the
# Rom-only configuration can run them without host files.
option(SLOTH_ROM_TESTS
			 "Embed the test scripts in the image" OFF)
if(SLOTH_BUILD_CPP)
	enable_language(CXX)
endif()

# Apply strict C90 only to sloth's own targets:
function(sloth_strict_c target)
	set_target_properties(
		${target}
		PROPERTIES C_STANDARD 90
							 C_STANDARD_REQUIRED ON
							 C_EXTENSIONS OFF)
	if(CMAKE_C_COMPILER_ID MATCHES "GNU|Clang")
		target_compile_options(
			${target}
			PRIVATE $<$<COMPILE_LANGUAGE:C>:-pedantic-errors -Wall
							-Wextra -fno-common>)
	endif()
endfunction()

# Make compilation fail if the standard is not enforced
# (GCC/Clang-specific flag, not portable syntax).
if(CMAKE_C_COMPILER_ID MATCHES "GNU|Clang")
	add_compile_options(-pedantic-errors -Wall -Wextra)
endif()

# Not declaring a global variable as extern in the header
# gives a linker error if the -fcommon flag is not used.
# That flag was changed to -fno-common as default in GCC 10.
# As my current GCC is older than that, it uses -fcommon by
# default and does not report the error. Enforcing
# -fno-common to all builds to ensure this type of errors do
# not pass thru again.
if(CMAKE_C_COMPILER_ID MATCHES "GNU|Clang")
	add_compile_options(-fno-common)
endif()

# -- Required flags for Windows builds --------------------

# Must be before FetchContent to ensure CPNBI and Unity also
# use the correct flags on Windows.

if(WIN32)
	add_compile_definitions(_CRT_SECURE_NO_WARNINGS
													_CRT_NONSTDC_NO_DEPRECATE)

	if(CMAKE_SIZEOF_VOID_P EQUAL 8)
		add_compile_definitions(_AMD64_)
	else()
		add_compile_definitions(_X86_)
	endif()

	set(CMAKE_MSVC_RUNTIME_LIBRARY
			"MultiThreaded$<$<CONFIG:Debug>:Debug>"
			CACHE STRING "" FORCE)

	add_compile_definitions(_MT)
endif()

# -- Fetch all external dependencies ----------------------

include(FetchContent)

# ThrowTheSwitch/Unity is the test suite used by Sloth
fetchcontent_declare(
	unity
	GIT_REPOSITORY https://github.com/ThrowTheSwitch/Unity.git
	GIT_TAG bbf8f3728a937c7627b8094de7ae13559d220ed5)

fetchcontent_makeavailable(unity)

target_compile_definitions(unity
													 PUBLIC UNITY_INCLUDE_DOUBLE)
if(UNIX)
	target_link_libraries(unity m)
endif()

# CPNBI provides non-blocking console input for the desktop
# Facility adapter. Its demo and test suite are not part of
# Sloth's build.
if(NOT DEFINED SLOTH_WITHOUT_FACILITY_WORD_SET)
	set(CPNBI_BUILD_TESTS
			OFF
			CACHE BOOL "" FORCE)
	set(CPNBI_BUILD_DEMO
			OFF
			CACHE BOOL "" FORCE)

	fetchcontent_declare(
		cpnbi
		GIT_REPOSITORY https://github.com/jordipbou/cpnbi.git
		GIT_TAG c9331c5901a5ff40dd6c9f4a5007b44db377c15d)

	fetchcontent_makeavailable(cpnbi)
endif()

# The desktop build provides the POSIX/Windows host layer.
add_compile_definitions(SLOTH_DESKTOP)

# Files embedded in the Rom configuration, as name=path
# pairs. The names are the ones INCLUDED/REQUIRE use.
set(SLOTH_ROM_DIR ${CMAKE_CURRENT_SOURCE_DIR}/../../4th)
set(SLOTH_ROM_FILES_DEFAULT
		"ans.4th=${SLOTH_ROM_DIR}/ans.4th"
		"tools.4th=${SLOTH_ROM_DIR}/tools.4th"
		"strings.4th=${SLOTH_ROM_DIR}/strings.4th"
		"locals.4th=${SLOTH_ROM_DIR}/locals.4th"
		"double.4th=${SLOTH_ROM_DIR}/double.4th"
		"transient.4th=${SLOTH_ROM_DIR}/transient.4th"
		"debug.4th=${SLOTH_ROM_DIR}/debug.4th"
		"theforth.net/stack/1.0.0/Stack.4th=${SLOTH_ROM_DIR}/theforth.net/stack/1.0.0/Stack.4th"
)
set(SLOTH_ROM_FILES
		"${SLOTH_ROM_FILES_DEFAULT}"
		CACHE
			STRING
			"Files embedded in the Rom configuration (name=path;...)"
)

if(SLOTH_ROM_TESTS)
	list(
		APPEND
		SLOTH_ROM_FILES
		"rom_files.4th=${CMAKE_CURRENT_SOURCE_DIR}/tests/rom_files.4th"
		"marker.4th=${CMAKE_CURRENT_SOURCE_DIR}/tests/marker.4th"
	)
endif()
if(SLOTH_NO_HOST_FILES AND NOT SLOTH_ROM_FILES)
	message(
		FATAL_ERROR
			"SLOTH_NO_HOST_FILES needs an embedded image")
endif()

set(SLOTH_ROM_C ${CMAKE_CURRENT_BINARY_DIR}/sloth_rom.c)
set(SLOTH_ROM_MANIFEST
		${CMAKE_CURRENT_BINARY_DIR}/sloth-rom-manifest.txt)
set(_sloth_rom_manifest "")
set(_sloth_rom_paths "")
foreach(_entry IN LISTS SLOTH_ROM_FILES)
	string(FIND "${_entry}" "=" _eq)
	if(_eq LESS 0)
		message(
			FATAL_ERROR "SLOTH_ROM_FILES: bad entry '${_entry}'")
	endif()
	math(EXPR _start "${_eq} + 1")
	string(SUBSTRING "${_entry}" ${_start} -1 _path)
	if(NOT EXISTS "${_path}")
		message(
			FATAL_ERROR "SLOTH_ROM_FILES: missing '${_path}'")
	endif()
	list(APPEND _sloth_rom_paths "${_path}")
	string(APPEND _sloth_rom_manifest "${_entry}\n")
endforeach()
if(EXISTS ${SLOTH_ROM_MANIFEST})
	file(READ ${SLOTH_ROM_MANIFEST} _old)
else()
	set(_old "")
endif()
if(NOT _old STREQUAL _sloth_rom_manifest)
	file(WRITE ${SLOTH_ROM_MANIFEST} "${_sloth_rom_manifest}")
endif()
add_custom_command(
	OUTPUT ${SLOTH_ROM_C}
	COMMAND
		${CMAKE_COMMAND} -DMANIFEST=${SLOTH_ROM_MANIFEST}
		-DOUT=${SLOTH_ROM_C} -P
		${CMAKE_CURRENT_SOURCE_DIR}/gen_rom.cmake
	DEPENDS ${SLOTH_ROM_MANIFEST} ${_sloth_rom_paths}
					${CMAKE_CURRENT_SOURCE_DIR}/gen_rom.cmake
	COMMENT "Generating the Rom embedded image"
	VERBATIM)
set_source_files_properties(${SLOTH_ROM_C}
														PROPERTIES GENERATED TRUE)

# Default dictionary size for sloth_new(), in bytes.
# Projects that keep data in the Forth dictionary can raise
# it; the default is 256 KiB for every other user.
set(SLOTH_DICTIONARY_SIZE
		262144
		CACHE
			STRING
			"Default Sloth dictionary size in bytes (sloth_new)")
add_compile_definitions(
	SLOTH_DICTIONARY_SIZE=${SLOTH_DICTIONARY_SIZE})

add_library(sloth_lib STATIC sloth.c sloth_file.c)
if(SLOTH_NO_HOST_FILES)
	target_sources(sloth_lib PRIVATE file_none.c)
else()
	target_sources(sloth_lib PRIVATE file_host.c)
endif()
# The image is generated for every configuration but only
# compiled in Rom: the generated file and file_rom.c are
# empty without SLOTH_ROM_IMAGE, so Debug and Release carry
# no image data.
target_sources(
	sloth_lib PRIVATE ${SLOTH_ROM_C}
										${CMAKE_CURRENT_SOURCE_DIR}/file_rom.c)
target_compile_definitions(
	sloth_lib PRIVATE $<$<CONFIG:Rom>:SLOTH_ROM_IMAGE>)
target_include_directories(
	sloth_lib
	PUBLIC $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/>
				 $<INSTALL_INTERFACE:>)
set_target_properties(
	sloth_lib
	PROPERTIES C_STANDARD 90
						 C_STANDARD_REQUIRED OFF
						 C_EXTENSIONS OFF)

if(DEFINED SLOTH_WITHOUT_FLOATING_POINT)
	target_compile_definitions(
		sloth_lib PRIVATE SLOTH_WITHOUT_FLOATING_POINT)
endif()

# The FILE word set (host filesystem or Rom image)

add_library(sloth_file_word_set STATIC file.c)
target_include_directories(
	sloth_file_word_set
	PUBLIC $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/>
				 $<INSTALL_INTERFACE:>)
set_target_properties(
	sloth_file_word_set
	PROPERTIES C_STANDARD 90
						 C_STANDARD_REQUIRED OFF
						 C_EXTENSIONS OFF)

target_link_libraries(sloth_lib sloth_file_word_set)

if(NOT DEFINED SLOTH_WITHOUT_MEMORY_WORD_SET)
	add_library(sloth_memory_word_set STATIC memory.c)
	target_include_directories(
		sloth_memory_word_set
		PUBLIC $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/>
					 $<INSTALL_INTERFACE:>)
	set_target_properties(
		sloth_memory_word_set
		PROPERTIES C_STANDARD 90
							 C_STANDARD_REQUIRED OFF
							 C_EXTENSIONS OFF)

	target_link_libraries(sloth_lib sloth_memory_word_set)
endif()

if(NOT DEFINED SLOTH_WITHOUT_FACILITY_WORD_SET)
	add_library(sloth_facility_word_set STATIC facility.c)
	target_include_directories(
		sloth_facility_word_set
		PUBLIC $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/>
					 $<INSTALL_INTERFACE:>)
	set_target_properties(
		sloth_facility_word_set
		PROPERTIES C_STANDARD 90
							 C_STANDARD_REQUIRED ON
							 C_EXTENSIONS OFF)

	target_link_libraries(sloth_lib sloth_facility_word_set)
endif()

# terminal SLOTH REPL

add_executable(sloth repl.c)

# Debug builds read 4th/ straight from the source tree, so
# editing the Forth sources doesn't require a rebuild.
# Release builds read 4th/ from next to the executable,
# where it gets copied to below. This depends on CONFIG, not
# on platform, so it works the same way on Linux and Windows
# for both single- and multi-config generators.
target_compile_definitions(
	sloth
	PRIVATE
		$<$<CONFIG:Debug>:ROOT_PATH="${CMAKE_CURRENT_SOURCE_DIR}/../../">
		$<$<NOT:$<CONFIG:Debug>>:ROOT_PATH="">)

# Make sure 4th/ is available next to the executable for
# release (and any non-Debug) builds. Debug builds read
# straight from the source tree (see ROOT_PATH above), so
# this copy is skipped there.
add_custom_command(
	TARGET sloth
	POST_BUILD
	COMMAND
		${CMAKE_COMMAND} -E
		$<IF:$<CONFIG:Debug>,echo,copy_directory>
		$<$<NOT:$<CONFIG:Debug>>:${CMAKE_CURRENT_SOURCE_DIR}/../../4th>
		$<$<NOT:$<CONFIG:Debug>>:$<TARGET_FILE_DIR:sloth>/4th>
	COMMENT
		"Copying 4th/ next to the sloth executable (release only)"
)

# The Forth 2012 suite is also read from next to the
# executable in non-Debug builds (Debug reads it straight
# from the source tree via ROOT_PATH), so `ctest` finds it
# in both configs.
add_custom_command(
	TARGET sloth
	POST_BUILD
	COMMAND
		${CMAKE_COMMAND} -E
		$<IF:$<CONFIG:Debug>,echo,copy_directory>
		$<$<NOT:$<CONFIG:Debug>>:${CMAKE_CURRENT_SOURCE_DIR}/../../forth2012-test-suite>
		$<$<NOT:$<CONFIG:Debug>>:$<TARGET_FILE_DIR:sloth>/forth2012-test-suite>
	COMMENT
		"Copying forth2012-test-suite/ next to the sloth executable (release only)"
)

# Both copies above are POST_BUILD, so they only run when
# sloth is relinked. Making the copied files link
# dependencies means editing the Forth sources or the suite
# relinks sloth and refreshes them, instead of leaving a
# stale runtime next to the executable.
file(
	GLOB_RECURSE
	SLOTH_RUNTIME_FILES
	CONFIGURE_DEPENDS
	${CMAKE_CURRENT_SOURCE_DIR}/../../4th/*
	${CMAKE_CURRENT_SOURCE_DIR}/../../forth2012-test-suite/*)
set_property(
	TARGET sloth
	APPEND
	PROPERTY LINK_DEPENDS ${SLOTH_RUNTIME_FILES})

if(DEFINED SLOTH_WITHOUT_FLOATING_POINT)
	target_compile_definitions(
		sloth PRIVATE SLOTH_WITHOUT_FLOATING_POINT)
endif()

if(DEFINED SLOTH_WITHOUT_MEMORY_WORD_SET)
	target_compile_definitions(
		sloth PRIVATE SLOTH_WITHOUT_MEMORY_WORD_SET)
endif()

if(DEFINED SLOTH_WITHOUT_FACILITY_WORD_SET)
	target_compile_definitions(
		sloth PRIVATE SLOTH_WITHOUT_FACILITY_WORD_SET)
endif()

target_link_libraries(sloth sloth_lib)

if(NOT DEFINED SLOTH_WITHOUT_FACILITY_WORD_SET)
	target_link_libraries(sloth cpnbi_lib)
endif()

# Unit tests

add_executable(test_sloth tests/test_sloth.c sloth.c)
target_link_libraries(test_sloth sloth_lib unity::framework)

if(DEFINED SLOTH_WITHOUT_FACILITY_WORD_SET)
	target_compile_definitions(
		test_sloth PRIVATE SLOTH_WITHOUT_FACILITY_WORD_SET)
endif()

if(NOT DEFINED SLOTH_WITHOUT_FLOATING_POINT)
	add_executable(test_sloth_fp tests/test_sloth_fp.c
															 sloth.c)
	target_link_libraries(test_sloth_fp sloth_lib
												unity::framework)
	if(UNIX)
		target_link_libraries(sloth_lib m)
		target_link_libraries(sloth m)
		target_link_libraries(test_sloth m)
		target_link_libraries(test_sloth_fp m)
	endif()
endif()

# Apply strict C90 to sloth's targets
sloth_strict_c(sloth)
sloth_strict_c(sloth_lib)
if(NOT DEFINED SLOTH_WITHOUT_MEMORY_WORD_SET)
	sloth_strict_c(sloth_memory_word_set)
endif()
sloth_strict_c(sloth_file_word_set)
if(NOT DEFINED SLOTH_WITHOUT_FACILITY_WORD_SET)
	sloth_strict_c(sloth_facility_word_set)
endif()

# -- CTest -------------------------------------------------
# Single entry point for all C tests, on Linux and Windows:
# ctest --test-dir build -C <config> --output-on-failure The
# Forth suite runs next to the executable so relative paths
# resolve in every config.

# The unit tests use host temporary files, so they only run
# when the host backend is available.
if(NOT SLOTH_NO_HOST_FILES)
	add_test(NAME sloth_unit COMMAND test_sloth)

	if(NOT DEFINED SLOTH_WITHOUT_FLOATING_POINT)
		add_test(NAME sloth_unit_fp COMMAND test_sloth_fp)
	endif()
endif()

# With no host files the self-checking scripts must be
# loaded from the image, so their names are passed as-is.
if(SLOTH_NO_HOST_FILES)
	set(SLOTH_MARKER_TESTFILE marker.4th)
	set(SLOTH_ROM_TESTFILE rom_files.4th)
else()
	set(SLOTH_MARKER_TESTFILE
			${CMAKE_CURRENT_SOURCE_DIR}/tests/marker.4th)
	set(SLOTH_ROM_TESTFILE
			${CMAKE_CURRENT_SOURCE_DIR}/tests/rom_files.4th)
endif()

# The Forth suite writes binary data, so it is checked by a
# small CMake script that counts the reported failures (see
# the script for the baseline). Without the FP word set
# there are no failures left.
if(DEFINED SLOTH_WITHOUT_FLOATING_POINT)
	set(SLOTH_FORTH_BASELINE 0)
else()
	set(SLOTH_FORTH_BASELINE 1)
endif()

if(NOT SLOTH_NO_HOST_FILES)
	add_test(
		NAME sloth_forth
		COMMAND
			${CMAKE_COMMAND} -DSLOTH=$<TARGET_FILE:sloth>
			-DWORKDIR=$<TARGET_FILE_DIR:sloth>
			-DBASELINE=${SLOTH_FORTH_BASELINE} -P
			${CMAKE_CURRENT_SOURCE_DIR}/check_forth_tests.cmake)
endif()

add_test(
	NAME c89_core
	COMMAND ${CMAKE_COMMAND} -P
					${CMAKE_CURRENT_SOURCE_DIR}/check_c89_core.cmake)

add_test(
	NAME sloth_marker
	COMMAND
		${CMAKE_COMMAND} -DSLOTH=$<TARGET_FILE:sloth>
		-DWORKDIR=$<TARGET_FILE_DIR:sloth>
		-DTESTFILE=${SLOTH_MARKER_TESTFILE}
		-DSENTINEL=MARKER-TEST-DONE
		-DOUT=sloth-marker-tests.out -P
		${CMAKE_CURRENT_SOURCE_DIR}/check_script_tests.cmake)

add_test(
	NAME sloth_rom
	COMMAND
		${CMAKE_COMMAND} -DSLOTH=$<TARGET_FILE:sloth>
		-DWORKDIR=$<TARGET_FILE_DIR:sloth>
		-DTESTFILE=${SLOTH_ROM_TESTFILE}
		-DSENTINEL=ROM-TEST-DONE -DOUT=sloth-rom-tests.out
		-DRUN=$<IF:$<CONFIG:Rom>,1,0> -P
		${CMAKE_CURRENT_SOURCE_DIR}/check_script_tests.cmake)

if(SLOTH_BUILD_CPP)
	add_executable(test_cpp_link tests/test_cpp_link.cpp)
	target_include_directories(
		test_cpp_link PRIVATE ${CMAKE_CURRENT_SOURCE_DIR})
	target_compile_definitions(test_cpp_link
														 PRIVATE SLOTH_DESKTOP)
	target_link_libraries(test_cpp_link sloth_lib)
	set_target_properties(
		test_cpp_link
		PROPERTIES CXX_STANDARD 11
							 CXX_STANDARD_REQUIRED ON
							 CXX_EXTENSIONS OFF)
	if(CMAKE_CXX_COMPILER_ID MATCHES "GNU|Clang")
		target_compile_options(
			test_cpp_link PRIVATE -pedantic-errors -Wall -Wextra)
	endif()
	add_test(NAME cpp_link COMMAND test_cpp_link)
	add_subdirectory(cpp)
endif()
