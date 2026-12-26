# Use a separate LMMS build with CMake 3.19+ and add this configure flag:
#   -DCMAKE_PROJECT_lmms_INCLUDE=/absolute/path/to/roll.cmake
# Run the resulting lmms --config /absolute/path/to/test.xml in an empty
# directory with LMMS_TEST_LABELS=1 and QT_QPA_PLATFORM=offscreen.
# Use the usual LMMS data/plugin paths and this test.xml (replace WORK
# with an absolute path inside the empty directory):
# <lmms version="1.3.0-alpha" configversion="10">
#   <app configured="1" language="en" />
#   <paths workingdir="WORK/" vstdir="WORK/vst/" ladspadir="WORK/ladspa/" />
#   <audioengine audiodev="Dummy (no sound output)" />
#   <ui pianorollzoom="6" pianorollzoomvertical="3" enableautosave="0" />
# </lmms>
# Exit 1 means the new action is missing. Exit 0 means the checks passed.
# The captured View menus and piano roll images land in the working directory.
if(PROJECT_NAME STREQUAL "lmms" AND CMAKE_SOURCE_DIR STREQUAL CMAKE_CURRENT_SOURCE_DIR)
    function(add_roll_test)
        target_sources(lmms PRIVATE "${CMAKE_CURRENT_FUNCTION_LIST_DIR}/roll.cpp")
    endfunction()
    cmake_language(DEFER CALL add_roll_test)
endif()
