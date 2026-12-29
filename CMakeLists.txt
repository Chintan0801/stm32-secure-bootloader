cmake_minimum_required(VERSION 3.20)
project(stm32_secure_bootloader C ASM)

set(CMSIS_CORE   ${CMAKE_SOURCE_DIR}/third_party/CMSIS_5/CMSIS/Core/Include)
set(CMSIS_DEVICE ${CMAKE_SOURCE_DIR}/third_party/cmsis_device_f4/Include)
set(COMMON_SRC
    ${CMAKE_SOURCE_DIR}/common/startup_stm32f407xx.s
    ${CMAKE_SOURCE_DIR}/common/system_stm32f4xx.c
    ${CMAKE_SOURCE_DIR}/common/shared_ram.c
    ${CMAKE_SOURCE_DIR}/common/uart.c
    ${CMAKE_SOURCE_DIR}/common/log.c
    ${CMAKE_SOURCE_DIR}/common/flash.c)

# add_firmware(<name> <linker script> <source files...>) builds <name>.elf and <name>.bin
function(add_firmware name linker_script)
  add_executable(${name}.elf ${ARGN} ${COMMON_SRC})
  target_include_directories(${name}.elf PRIVATE ${CMSIS_CORE} ${CMSIS_DEVICE} ${CMAKE_SOURCE_DIR}/common)
  target_compile_definitions(${name}.elf PRIVATE STM32F407xx)
  target_link_options(${name}.elf PRIVATE -T${linker_script} -L${CMAKE_SOURCE_DIR}/common -Wl,-Map=${name}.map)
  add_custom_command(TARGET ${name}.elf POST_BUILD
    COMMAND ${CMAKE_OBJCOPY} -O binary ${name}.elf ${name}.bin
    COMMAND ${CMAKE_SIZE} ${name}.elf)
endfunction()

add_firmware(
  bootloader ${CMAKE_SOURCE_DIR}/bootloader/bootloader.ld
  bootloader/src/main.c
  bootloader/src/jump.c
  bootloader/src/flash_test.c
)
add_firmware(app_slot_a ${CMAKE_SOURCE_DIR}/app/app_slot_a.ld app/src/main.c)
add_firmware(app_slot_b ${CMAKE_SOURCE_DIR}/app/app_slot_b.ld app/src/main.c)