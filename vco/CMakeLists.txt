cmake_minimum_required(VERSION 3.13)

# Pull in SDK (must be before project)
include(../picoSDK_import.cmake)

# Pull in FreeRTOS
include(FreeRTOS_Kernel_import.cmake)

project(vco C CXX ASM)
set(CMAKE_C_STANDARD 11)
set(CMAKE_CXX_STANDARD 17)

pico_sdk_init()

add_executable(vco
	main.c
	aux.c
)

target_include_directories(vco PRIVATE
	${CMAKE_CURRENT_LIST_DIR}
)

target_compile_options(vco PRIVATE -O3)

target_link_libraries(vco
	pico_stdlib
	hardware_dma
	hardware_pwm
	hardware_irq
	hardware_clocks
	FreeRTOS-Kernel
	FreeRTOS-Kernel-Heap1
)
pico_add_extra_outputs(vco)
pico_enable_stdio_usb(vco 1)
pico_enable_stdio_uart(vco 0)
