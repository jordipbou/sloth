set(sloth_cpp_sources ${CMAKE_SOURCE_DIR}/sloth.c
											${CMAKE_SOURCE_DIR}/sloth_file.c
											${CMAKE_SOURCE_DIR}/file_host.c
											${CMAKE_SOURCE_DIR}/repl.c)

if(NOT DEFINED SLOTH_WITHOUT_FILE_WORD_SET)
	list(APPEND sloth_cpp_sources ${CMAKE_SOURCE_DIR}/file.c)
endif()
if(NOT DEFINED SLOTH_WITHOUT_MEMORY_WORD_SET)
	list(APPEND sloth_cpp_sources
			 ${CMAKE_SOURCE_DIR}/memory.c)
endif()
if(NOT DEFINED SLOTH_WITHOUT_FACILITY_WORD_SET)
	list(APPEND sloth_cpp_sources
			 ${CMAKE_SOURCE_DIR}/facility.c)
endif()

set_source_files_properties(${sloth_cpp_sources}
														PROPERTIES LANGUAGE CXX)

add_executable(sloth_cpp ${sloth_cpp_sources})
target_include_directories(sloth_cpp
													 PRIVATE ${CMAKE_SOURCE_DIR})
target_compile_definitions(
	sloth_cpp PRIVATE SLOTH_DESKTOP
										ROOT_PATH="${CMAKE_SOURCE_DIR}/../../")

if(DEFINED SLOTH_WITHOUT_FLOATING_POINT)
	target_compile_definitions(
		sloth_cpp PRIVATE SLOTH_WITHOUT_FLOATING_POINT)
endif()
if(DEFINED SLOTH_WITHOUT_FILE_WORD_SET)
	target_compile_definitions(
		sloth_cpp PRIVATE SLOTH_WITHOUT_FILE_WORD_SET)
endif()
if(DEFINED SLOTH_WITHOUT_MEMORY_WORD_SET)
	target_compile_definitions(
		sloth_cpp PRIVATE SLOTH_WITHOUT_MEMORY_WORD_SET)
endif()
if(DEFINED SLOTH_WITHOUT_FACILITY_WORD_SET)
	target_compile_definitions(
		sloth_cpp PRIVATE SLOTH_WITHOUT_FACILITY_WORD_SET)
else()
	target_link_libraries(sloth_cpp cpnbi_lib)
endif()

if(UNIX)
	target_link_libraries(sloth_cpp m)
endif()

set_target_properties(
	sloth_cpp
	PROPERTIES CXX_STANDARD 11
						 CXX_STANDARD_REQUIRED ON
						 CXX_EXTENSIONS OFF)
if(CMAKE_CXX_COMPILER_ID MATCHES "GNU|Clang")
	target_compile_options(
		sloth_cpp PRIVATE -pedantic-errors -Wall -Wextra
											-Wno-deprecated)
endif()

if(DEFINED SLOTH_WITHOUT_FLOATING_POINT)
	set(SLOTH_CPP_FORTH_BASELINE 0)
else()
	set(SLOTH_CPP_FORTH_BASELINE 1)
endif()

add_test(
	NAME sloth_cpp_forth
	COMMAND
		${CMAKE_COMMAND} -DSLOTH=$<TARGET_FILE:sloth_cpp>
		-DWORKDIR=$<TARGET_FILE_DIR:sloth_cpp>
		-DBASELINE=${SLOTH_CPP_FORTH_BASELINE} -P
		${CMAKE_SOURCE_DIR}/check_forth_tests.cmake)
