# Runs a self-checking Forth script and fails on any
# "not ok" line or when the sentinel is missing.
#
#   cmake -DSLOTH=<exe> -DTESTFILE=<file> -DSENTINEL=<text>
#         [-DWORKDIR=<dir>] [-DOUT=<name>] [-DRUN=0] \
#         -P check_script_tests.cmake

if(NOT DEFINED SLOTH)
	message(FATAL_ERROR "SLOTH (path to the sloth executable) is required")
endif()
if(NOT DEFINED TESTFILE)
	message(FATAL_ERROR "TESTFILE (path to the Forth script) is required")
endif()
if(NOT DEFINED SENTINEL)
	message(FATAL_ERROR "SENTINEL (text printed at the end) is required")
endif()
if(NOT DEFINED OUT)
	set(OUT "sloth-script-tests.out")
endif()
if(DEFINED RUN AND NOT RUN)
	message(STATUS "Test skipped for this configuration")
	return()
endif()
if(NOT DEFINED WORKDIR)
	get_filename_component(WORKDIR "${SLOTH}" DIRECTORY)
endif()

set(out "${WORKDIR}/${OUT}")
set(empty "${WORKDIR}/${OUT}.in")
file(WRITE "${empty}" "")

execute_process(
	COMMAND "${SLOTH}" "${TESTFILE}"
	WORKING_DIRECTORY "${WORKDIR}"
	INPUT_FILE "${empty}"
	OUTPUT_FILE "${out}"
	ERROR_QUIET)

file(READ "${out}" text)

string(FIND "${text}" "${SENTINEL}" sentinel)
if(sentinel LESS 0)
	message(FATAL_ERROR "The test file did not finish:\n${text}")
endif()

string(REGEX MATCHALL "not ok" failures "${text}")
list(LENGTH failures count)
if(count GREATER 0)
	message(FATAL_ERROR "Tests failed:\n${text}")
endif()
