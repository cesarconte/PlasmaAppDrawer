# Additional clean files
cmake_minimum_required(VERSION 3.16)

if("${CONFIG}" STREQUAL "" OR "${CONFIG}" STREQUAL "Release")
  file(REMOVE_RECURSE
  "CMakeFiles/plasmaappdrawermodels_autogen.dir/AutogenUsed.txt"
  "CMakeFiles/plasmaappdrawermodels_autogen.dir/ParseCache.txt"
  "CMakeFiles/plasmaappdrawermodelsplugin_autogen.dir/AutogenUsed.txt"
  "CMakeFiles/plasmaappdrawermodelsplugin_autogen.dir/ParseCache.txt"
  "plasmaappdrawermodels_autogen"
  "plasmaappdrawermodelsplugin_autogen"
  )
endif()
