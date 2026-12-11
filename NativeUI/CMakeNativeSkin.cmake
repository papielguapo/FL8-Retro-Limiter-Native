# Include this after JUCE is available. Link FL8NativeSkinData and compile
# NativeSkin.cpp in the independent native plugin target.
set(FL8_NATIVE_SKIN_DIR "${CMAKE_CURRENT_LIST_DIR}")
set(FL8_NATIVE_SKIN_ASSETS
 "${FL8_NATIVE_SKIN_DIR}/Assets/LimiterSkin.png"
 "${FL8_NATIVE_SKIN_DIR}/Assets/CompressorSkin.png"
 "${FL8_NATIVE_SKIN_DIR}/Assets/CleanSkin.png")
foreach(control Input Output Envelope Levels Pause Zoom)
 list(APPEND FL8_NATIVE_SKIN_ASSETS "${FL8_NATIVE_SKIN_DIR}/Assets/Analyzer${control}.png")
endforeach()
foreach(index RANGE 0 17)
 if(index LESS 10)
  set(name "Knob0${index}.png")
 else()
  set(name "Knob${index}.png")
 endif()
 list(APPEND FL8_NATIVE_SKIN_ASSETS "${FL8_NATIVE_SKIN_DIR}/Assets/${name}")
endforeach()
juce_add_binary_data(FL8NativeSkinData HEADER_NAME FL8NativeSkinData.h NAMESPACE FL8NativeSkinData SOURCES ${FL8_NATIVE_SKIN_ASSETS})
