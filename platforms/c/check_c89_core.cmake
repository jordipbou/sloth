set(core_files
		sloth.h
		sloth.c
		sloth_types.h
		sloth_io.h
		file.h
		file.c
		memory.h
		memory.c
		facility.h
		facility.c
		repl.c)

set(c89_markers
		"<stdint.h>"
		"int8_t"
		"uint8_t"
		"int16_t"
		"uint16_t"
		"int32_t"
		"uint32_t"
		"int64_t"
		"uint64_t"
		"intptr_t"
		"uintptr_t"
		"uintmax_t")

foreach(file ${core_files})
	file(READ "${CMAKE_CURRENT_LIST_DIR}/${file}" content)
	foreach(marker ${c89_markers})
		string(FIND "${content}" "${marker}" found)
		if(NOT found EQUAL -1)
			message(
				FATAL_ERROR
					"${file} contains ${marker}; the C89 core must not use C99 headers or fixed-width types"
			)
		endif()
	endforeach()
endforeach()
