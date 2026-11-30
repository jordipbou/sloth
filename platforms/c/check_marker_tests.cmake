# Runs the self-checking MARKER test file and fails on any "not ok"
# line or when the file does not reach its sentinel, so an abort in the
# middle of the file is not mistaken for a pass. Invoked by CTest:
#
#   cmake -DSLOTH=<exe> -DTESTFILE=<file> [-DWORKDIR=<dir>] \
#         -P check_marker_tests.cmake

if(NOT DEFINED SLOTH)
	message(FATAL_ERROR "SLOTH (path to the sloth executable) is required")
endif()
if(NOT DEFINED TESTFILE)
	message(FATAL_ERROR "TESTFILE (path to the MARKER test file) is required")
endif()
if(NOT DEFINED WORKDIR)
	get_filename_component(WORKDIR "${SLOTH}" DIRECTORY)
endif()

set(out "${WORKDIR}/sloth-marker-tests.out")
set(empty "${WORKDIR}/sloth-marker-tests.in")
file(WRITE "${empty}" "")

execute_process(
	COMMAND "${SLOTH}" "${TESTFILE}"
	WORKING_DIRECTORY "${WORKDIR}"
	INPUT_FILE "${empty}"
	OUTPUT_FILE "${out}"
	ERROR_QUIET)

file(READ "${out}" text)

string(FIND "${text}" "MARKER-TEST-DONE" sentinel)
if(sentinel LESS 0)
	message(FATAL_ERROR "The MARKER test file did not finish:\n${text}")
endif()

string(REGEX MATCHALL "not ok" failures "${text}")
list(LENGTH failures count)
if(count GREATER 0)
	message(FATAL_ERROR "MARKER tests failed:\n${text}")
endif()
