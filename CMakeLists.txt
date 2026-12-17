cmake_minimum_required(VERSION 3.12.4)
project(lvgl C CXX)
include_directories(/usr/include/freetype2)
# Set the correct FreeRTOS port for your system (e.g., Posix for WSL)
set(FREERTOS_PORT GCC_POSIX CACHE STRING "Port for FreeRTOS on Posix environment")

option(USE_FREERTOS "Enable FreeRTOS" OFF) # Turn this on to enable FreeRTOS

if(USE_FREERTOS)
    message(STATUS "FreeRTOS is enabled")

    # FreeRTOS integration when USE_FREERTOS is enabled
    add_library(freertos_config INTERFACE)
    target_include_directories(freertos_config SYSTEM INTERFACE ${PROJECT_SOURCE_DIR}/config)
    target_compile_definitions(freertos_config INTERFACE projCOVERAGE_TEST=0)

    # Add FreeRTOS as a subdirectory
    add_subdirectory(FreeRTOS)

    # FreeRTOS-specific include directories
    include_directories(${PROJECT_SOURCE_DIR}/FreeRTOS/include)
    include_directories(${PROJECT_SOURCE_DIR}/FreeRTOS/portable/ThirdParty/GCC/Posix)
    include_directories(${PROJECT_SOURCE_DIR}/config)

    # Add FreeRTOS sources
    file(GLOB FREERTOS_SOURCES
        "${PROJECT_SOURCE_DIR}/FreeRTOS/*.c"
        "${PROJECT_SOURCE_DIR}/FreeRTOS/portable/MemMang/heap_4.c"
        "${PROJECT_SOURCE_DIR}/FreeRTOS/portable/ThirdParty/GCC/Posix/*.c"
    )
else()
    message(STATUS "FreeRTOS is disabled")
    set(FREERTOS_SOURCES "")  # No FreeRTOS sources if FreeRTOS is disabled
endif()

# Main include files of the project
include_directories(${PROJECT_SOURCE_DIR}/main/inc)

# Define options for LVGL with default values (OFF)
option(LV_USE_DRAW_SDL "Use SDL draw unit" OFF)
option(LV_USE_LIBPNG "Use libpng to decode PNG" OFF)
option(LV_USE_LIBJPEG_TURBO "Use libjpeg turbo to decode JPEG" OFF)
option(LV_USE_FFMPEG "Use libffmpeg to display video using lv_ffmpeg" ON)
option(LV_USE_FREETYPE "Use freetype library" ON)

# Set C and C++ standards
set(CMAKE_C_STANDARD 99)
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# Set the output path for the executable
set(EXECUTABLE_OUTPUT_PATH ${PROJECT_SOURCE_DIR}/bin)
set(WORKING_DIRECTORY ${PROJECT_SOURCE_DIR})

# Find and include SDL2 library
find_package(SDL2 REQUIRED)

# Add compile definitions based on the selected options
add_compile_definitions($<$<BOOL:${LV_USE_DRAW_SDL}>:LV_USE_DRAW_SDL=1>)
add_compile_definitions($<$<BOOL:${LV_USE_LIBPNG}>:LV_USE_LIBPNG=1>)
add_compile_definitions($<$<BOOL:${LV_USE_LIBJPEG_TURBO}>:LV_USE_LIBJPEG_TURBO=1>)
add_compile_definitions($<$<BOOL:${LV_USE_FFMPEG}>:LV_USE_FFMPEG=1>)

# Add LVGL subdirectory
add_subdirectory(lvgl)
target_include_directories(lvgl PUBLIC ${PROJECT_SOURCE_DIR} ${SDL2_INCLUDE_DIRS})

set(MAIN_SOURCES src/mouse_cursor_icon.c src/hal/hal.c)
set(MAIN_LIBS lvgl lvgl::examples lvgl::demos lvgl::thorvg ${SDL2_LIBRARIES})

# Create the main executable, depending on the FreeRTOS option
if(USE_FREERTOS)
    list(APPEND MAIN_SOURCES src/freertos_main.c src/freertos/freertos_posix_port.c ${FREERTOS_SOURCES})
    list(APPEND MAIN_LIBS freertos_config freertos_kernel)
else()
    list(APPEND MAIN_SOURCES src/main.c)
endif()


if(NOT MSVC)
    list(APPEND MAIN_LIBS m pthread)
endif()

# Custom target to run the executable
add_custom_target(run COMMAND ${EXECUTABLE_OUTPUT_PATH}/main DEPENDS main)

# Conditionally include and link SDL2_image if LV_USE_DRAW_SDL is enabled
if(LV_USE_DRAW_SDL)
    set(CMAKE_MODULE_PATH ${CMAKE_MODULE_PATH} "${CMAKE_SOURCE_DIR}/cmake")
    find_package(SDL2_image REQUIRED)
    target_include_directories(lvgl PUBLIC ${SDL2_IMAGE_INCLUDE_DIRS})
    list(APPEND MAIN_LIBS ${SDL2_IMAGE_LIBRARIES})
endif()

# Conditionally include and link libpng if LV_USE_LIBPNG is enabled
if(LV_USE_LIBPNG)
    find_package(PNG REQUIRED)
    target_include_directories(lvgl PUBLIC ${PNG_INCLUDE_DIRS})
    list(APPEND MAIN_LIBS ${PNG_LIBRARIES})
endif()

# Conditionally include and link libjpeg-turbo if LV_USE_LIBJPEG_TURBO is enabled
if(LV_USE_LIBJPEG_TURBO)
    find_package(JPEG REQUIRED)
    target_include_directories(lvgl PUBLIC ${JPEG_INCLUDE_DIRS})
    list(APPEND MAIN_LIBS ${JPEG_LIBRARIES})
endif()

# Conditionally include and link FFmpeg libraries if LV_USE_FFMPEG is enabled
if(LV_USE_FFMPEG)
    list(APPEND MAIN_LIBS avformat avcodec avutil swscale z)
endif()

# Conditionally include and link FreeType if LV_USE_FREETYPE is enabled
if(LV_USE_FREETYPE)
    find_package(Freetype REQUIRED)
    target_include_directories(lvgl PUBLIC ${FREETYPE_INCLUDE_DIRS})
    list(APPEND MAIN_LIBS ${FREETYPE_LIBRARIES})
endif()

add_executable(main ${MAIN_SOURCES})
target_compile_definitions(main PRIVATE LV_CONF_INCLUDE_SIMPLE)
target_link_libraries(main ${MAIN_LIBS})

# PC Status Monitor Panel target (電腦狀態監測面板)
set(PC_MONITOR_SOURCES src/mouse_cursor_icon.c src/hal/hal.c project/pc_monitor/pc_monitor_main.c project/pc_monitor/lv_example_pc_monitor_1.c)
add_executable(pc_monitor ${PC_MONITOR_SOURCES})
target_compile_definitions(pc_monitor PRIVATE LV_CONF_INCLUDE_SIMPLE)
target_link_libraries(pc_monitor ${MAIN_LIBS})
add_custom_target(run_pc_monitor COMMAND ${EXECUTABLE_OUTPUT_PATH}/pc_monitor DEPENDS pc_monitor)

# NTTU Logo Image Recolor target (nttulogo 圖片著色範例)
set(NTTULOGO_SOURCES src/mouse_cursor_icon.c src/hal/hal.c project/nttulogo/nttulogo_main.c project/nttulogo/lv_example_nttulogo.c project/nttulogo/nttulogo.c)
add_executable(nttulogo ${NTTULOGO_SOURCES})
target_compile_definitions(nttulogo PRIVATE LV_CONF_INCLUDE_SIMPLE)
target_link_libraries(nttulogo ${MAIN_LIBS})
add_custom_target(run_nttulogo COMMAND ${EXECUTABLE_OUTPUT_PATH}/nttulogo DEPENDS nttulogo)

# 5x5 Sudoku target (5x5 數獨遊戲)
set(SUDOKU_SOURCES src/mouse_cursor_icon.c src/hal/hal.c project/sudoku/sudoku_main.c)
add_executable(sudoku ${SUDOKU_SOURCES})
target_compile_definitions(sudoku PRIVATE LV_CONF_INCLUDE_SIMPLE)
target_link_libraries(sudoku ${MAIN_LIBS})
add_custom_target(run_sudoku COMMAND ${EXECUTABLE_OUTPUT_PATH}/sudoku DEPENDS sudoku)

# Get Started CSIE Label target (CSIE 標籤入門範例)
set(GET_STARTED_CSIE_SOURCES src/mouse_cursor_icon.c src/hal/hal.c project/get_started/get_started_csie_main.c project/get_started/lv_example_get_started_csie.c)
add_executable(get_started_csie ${GET_STARTED_CSIE_SOURCES})
target_compile_definitions(get_started_csie PRIVATE LV_CONF_INCLUDE_SIMPLE)
target_link_libraries(get_started_csie ${MAIN_LIBS})
add_custom_target(run_get_started_csie COMMAND ${EXECUTABLE_OUTPUT_PATH}/get_started_csie DEPENDS get_started_csie)

# Get Started Keypad target (3x4 手機數字鍵盤範例)
set(GET_STARTED_KEYPAD_SOURCES src/mouse_cursor_icon.c src/hal/hal.c project/get_started/get_started_keypad_main.c project/get_started/lv_example_get_started_keypad.c)
add_executable(get_started_keypad ${GET_STARTED_KEYPAD_SOURCES})
target_compile_definitions(get_started_keypad PRIVATE LV_CONF_INCLUDE_SIMPLE)
target_link_libraries(get_started_keypad ${MAIN_LIBS})
add_custom_target(run_get_started_keypad COMMAND ${EXECUTABLE_OUTPUT_PATH}/get_started_keypad DEPENDS get_started_keypad)

# FreeType CJK target (FreeType CJK 多國語言字型範例)
set(FREETYPE_CJK_SOURCES src/mouse_cursor_icon.c src/hal/hal.c project/freetype_cjk/freetype_cjk_main.c project/freetype_cjk/lv_example_freetype_cjk.c)
add_executable(freetype_cjk ${FREETYPE_CJK_SOURCES})
target_compile_definitions(freetype_cjk PRIVATE LV_CONF_INCLUDE_SIMPLE)
target_link_libraries(freetype_cjk ${MAIN_LIBS})
add_custom_target(run_freetype_cjk COMMAND ${EXECUTABLE_OUTPUT_PATH}/freetype_cjk DEPENDS freetype_cjk)

# FFmpeg Practice 1 target (顯示 ffmpeg.png 圖片範例)
set(FFMPEG_IMG_SOURCES src/mouse_cursor_icon.c src/hal/hal.c project/ffmpeg/ffmpeg_img_main.c)
add_executable(ffmpeg_img ${FFMPEG_IMG_SOURCES})
target_compile_definitions(ffmpeg_img PRIVATE LV_CONF_INCLUDE_SIMPLE)
target_link_libraries(ffmpeg_img ${MAIN_LIBS})
add_custom_target(run_ffmpeg_img COMMAND ${EXECUTABLE_OUTPUT_PATH}/ffmpeg_img DEPENDS ffmpeg_img)

# FFmpeg Practice 2 target (播放 birds.mp4 影片範例)
set(FFMPEG_BIRDS_SOURCES src/mouse_cursor_icon.c src/hal/hal.c project/ffmpeg/ffmpeg_birds_main.c)
add_executable(ffmpeg_birds ${FFMPEG_BIRDS_SOURCES})
target_compile_definitions(ffmpeg_birds PRIVATE LV_CONF_INCLUDE_SIMPLE)
target_link_libraries(ffmpeg_birds ${MAIN_LIBS})
add_custom_target(run_ffmpeg_birds COMMAND ${EXECUTABLE_OUTPUT_PATH}/ffmpeg_birds DEPENDS ffmpeg_birds)

# FFmpeg Practice 3 + RTP Audio target (播放 TSMC.mp4 / ai-robot.mp4 並串流音訊至 VLC)
set(FFMPEG_AI_ROBOT_SOURCES src/mouse_cursor_icon.c src/hal/hal.c project/ffmpeg/ffmpeg_ai_robot_main.c project/ffmpeg/lv_example_ffmpeg_ai_robot.c)
add_executable(ffmpeg_ai_robot ${FFMPEG_AI_ROBOT_SOURCES})
target_compile_definitions(ffmpeg_ai_robot PRIVATE LV_CONF_INCLUDE_SIMPLE)
target_link_libraries(ffmpeg_ai_robot ${MAIN_LIBS})
add_custom_target(run_ffmpeg_ai_robot COMMAND ${EXECUTABLE_OUTPUT_PATH}/ffmpeg_ai_robot DEPENDS ffmpeg_ai_robot)

# FFmpeg RTP Audio Stream MP3 target (簡報二測試1：串流 02.mp3 至 Windows VLC)
set(FFMPEG_STREAM_MP3_SOURCES src/mouse_cursor_icon.c src/hal/hal.c project/ffmpeg/ffmpeg_stream_mp3_main.c project/ffmpeg/ffmpeg_rtp_audio_ui.c)
add_executable(ffmpeg_stream_mp3 ${FFMPEG_STREAM_MP3_SOURCES})
target_compile_definitions(ffmpeg_stream_mp3 PRIVATE LV_CONF_INCLUDE_SIMPLE)
target_link_libraries(ffmpeg_stream_mp3 ${MAIN_LIBS})
add_custom_target(run_ffmpeg_stream_mp3 COMMAND ${EXECUTABLE_OUTPUT_PATH}/ffmpeg_stream_mp3 DEPENDS ffmpeg_stream_mp3)

# FFmpeg RTP Audio Stream MP4 Audio-Only target (簡報二測試2：串流 TSMC.mp4 純音訊至 Windows VLC)
set(FFMPEG_STREAM_MP4_AUDIO_SOURCES src/mouse_cursor_icon.c src/hal/hal.c project/ffmpeg/ffmpeg_stream_mp4_audio_main.c project/ffmpeg/ffmpeg_rtp_audio_ui.c)
add_executable(ffmpeg_stream_mp4_audio ${FFMPEG_STREAM_MP4_AUDIO_SOURCES})
target_compile_definitions(ffmpeg_stream_mp4_audio PRIVATE LV_CONF_INCLUDE_SIMPLE)
target_link_libraries(ffmpeg_stream_mp4_audio ${MAIN_LIBS})
add_custom_target(run_ffmpeg_stream_mp4_audio COMMAND ${EXECUTABLE_OUTPUT_PATH}/ffmpeg_stream_mp4_audio DEPENDS ffmpeg_stream_mp4_audio)


# On Windows, GUI applications do not show a console by default,
# which hides log output. This ensures a console is available for logging.
if (WIN32)
    if (MSVC)
        target_link_options(main PRIVATE "/SUBSYSTEM:CONSOLE")
    else()
        target_link_options(main PRIVATE "-mconsole")
    endif()
endif()

# Apply additional compile options if the build type is Debug
if(CMAKE_BUILD_TYPE STREQUAL "Debug")
    message(STATUS "Debug mode enabled")

    target_compile_options(lvgl PRIVATE
        -pedantic-errors
        -Wall
        -Wclobbered
        -Wdeprecated
        -Wdouble-promotion
        -Wempty-body
        -Wextra
        -Wformat-security
        -Wmaybe-uninitialized
        # -Wmissing-prototypes
        -Wpointer-arith
        -Wmultichar
        -Wno-pedantic # ignored for now, we convert functions to pointers for properties table.
        -Wreturn-type
        -Wshadow
        -Wshift-negative-value
        -Wsizeof-pointer-memaccess
        -Wtype-limits
        -Wundef
        -Wuninitialized
        -Wunreachable-code
        -Wfloat-conversion
        -Wstrict-aliasing
    )

if (ASAN)
    message(STATUS "AddressSanitizer enabled")

    # Add AddressSanitizer flags
    set(CMAKE_CXX_FLAGS "${CMAKE_CXX_FLAGS} -fsanitize=address -fno-omit-frame-pointer")
    set(CMAKE_C_FLAGS "${CMAKE_C_FLAGS} -fsanitize=address -fno-omit-frame-pointer")
    set(CMAKE_EXE_LINKER_FLAGS "${CMAKE_EXE_LINKER_FLAGS} -fsanitize=address")
    set(CMAKE_SHARED_LINKER_FLAGS "${CMAKE_SHARED_LINKER_FLAGS} -fsanitize=address")
else()
    message(STATUS "AddressSanitizer disabled")
endif()
endif()
