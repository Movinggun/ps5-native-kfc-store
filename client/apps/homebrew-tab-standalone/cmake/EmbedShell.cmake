if(NOT DEFINED INPUT OR NOT EXISTS "${INPUT}")
  message(FATAL_ERROR "Shell ELF input is missing: ${INPUT}")
endif()
if(NOT DEFINED OUTPUT)
  message(FATAL_ERROR "Embedded assembly output path is missing")
endif()
file(TO_CMAKE_PATH "${INPUT}" _shell_path)
file(WRITE "${OUTPUT}"
  ".section .rodata\n"
  ".balign 16\n"
  ".global homebrew_tab_shell_elf_start\n"
  "homebrew_tab_shell_elf_start:\n"
  ".incbin \"${_shell_path}\"\n"
  ".global homebrew_tab_shell_elf_end\n"
  "homebrew_tab_shell_elf_end:\n")
