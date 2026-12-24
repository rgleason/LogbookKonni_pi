# ~~~
# Summary:      Local, non-generic plugin setup
# Copyright (c) 2020-2021 Mike Rossiter
# License:      GPLv3+
# ~~~

# This program is free software; you can redistribute it and/or modify
# it under the terms of the GNU General Public License as published by
# the Free Software Foundation; either version 3 of the License, or
# (at your option) any later version.


# -------- Options ----------

set(OCPN_TEST_REPO
    "opencpn/logbookkonni-alpha"
    CACHE STRING "Default repository for untagged builds"
)
set(OCPN_BETA_REPO
    "opencpn/logbookkonni-beta"
    CACHE STRING 
    "Default repository for tagged builds matching 'beta'"
)
set(OCPN_RELEASE_REPO
    "opencpn/logbookkonni-prod"
    CACHE STRING 
    "Default repository for tagged builds not matching 'beta'"
)

option(PLUGIN_USE_SVG "Use SVG graphics" ON)

#
#
# -------  Plugin setup --------

set(PKG_NAME LogbookKonni_pi)
set(PKG_VERSION  1.5.10.0) 
set(PKG_PRERELEASE "")  # Empty, or a tag like 'beta'

set(DISPLAY_NAME Logbook)    # Dialogs, installer artifacts, ...
set(PLUGIN_API_NAME Logbook) # As of GetCommonName() in plugin API
set(PKG_SUMMARY "Complex, feature-rich logbook")
set(PKG_DESCRIPTION [=[ Marine Logbook
with flexible and customizable layout. Help on YouTube,
search LogbookKonni
]=])

set(PKG_AUTHOR "Del Elson")
set(PKG_IS_OPEN_SOURCE "yes")
set(PKG_HOMEPAGE_URL https://github.com/rgleason/LogbookKonni_pi)
set(PKG_INFO_URL https://opencpn.org/OpenCPN/plugins/logbookkonni.html)


SET(SRC
  src/logbook_pi.h
  src/logbook_pi.cpp
  src/Options.h
  src/Options.cpp
  src/icons.h
  src/DpiUtils.cpp
  src/DpiUtils.h
  src/LongPress.cpp
  src/LongPress.h
  src/TouchFrame.cpp
  src/TouchFrame.h
  src/TouchScroll.cpp
  src/TouchScroll.h
  src/UiColours.cpp
  src/UiColours.h
  src/icons.cpp
  src/Logbook.h
  src/Logbook.cpp
  src/LogbookDialog.h
  src/LogbookDialog.cpp
  src/LogbookOptions.h
  src/LogbookOptions.cpp
  src/LogbookHTML.h
  src/LogbookHTML.cpp
  src/CrewList.h
  src/CrewList.cpp
  src/boat.h
  src/boat.cpp
  src/Maintenance.h
  src/Maintenance.cpp
  src/OverView.h
  src/OverView.cpp
  src/Export.h
  src/Export.cpp
)

set(PKG_API_LIB api-18)  #  A directory in libs/ e. g., api-17 or api-16

# Minimum version which should be loaded. Ignored if api < 22. 
# Allows plugins using functions from 1.22+ API to be loaded by 
# hosts only supporting 1.21; plugins then needs to check if host 
# supports 1.22+ before using such functions. 
# If undefined, plugin will only be loaded by host supporting the 
# included api. 
## set(MIN_API_VERSION 1.21) 

  

macro(late_init)
  # Perform initialization after the PACKAGE_NAME library, compilers
  # and ocpn::api is available.
  if (PLUGIN_USE_SVG)
    target_compile_definitions(${PACKAGE_NAME} PUBLIC PLUGIN_USE_SVG)
  endif ()
  if (QT_ANDROID)
    # Android 15 and later can use 16 KB memory pages. A library which is
    # aligned for 4 KB pages only does not load on such devices.
    target_link_options(${PACKAGE_NAME} PRIVATE
      "-Wl,-z,max-page-size=16384" "-Wl,-z,common-page-size=16384"
    )
  endif ()
endmacro ()

macro(add_plugin_libraries)

# Add libraries required by this plugin

  add_subdirectory("${CMAKE_SOURCE_DIR}/opencpn-libs/tinyxml")
  target_link_libraries(${PACKAGE_NAME} ocpn::tinyxml)

  add_subdirectory("${CMAKE_SOURCE_DIR}/opencpn-libs/wxJSON")
  target_link_libraries(${PACKAGE_NAME} ocpn::wxjson)

#  add_subdirectory("${CMAKE_SOURCE_DIR}/opencpn-libs/plugin_dc")
#  target_link_libraries(${PACKAGE_NAME} ocpn::plugin_dc)

  # Added by Shipdriver
  add_subdirectory("${CMAKE_SOURCE_DIR}/opencpn-libs/jsoncpp")
  target_link_libraries(${PACKAGE_NAME} ocpn::jsoncpp)
  
  # Needed for Logbook - opencpn-libs does not have a nmea0183/nmea0183.h file 
  add_subdirectory("${CMAKE_SOURCE_DIR}/libs/nmea0183")
  target_link_libraries(${PACKAGE_NAME} ocpn::nmea0183

#  The wxsvg library enables SVG overall in the plugin
# add_subdirectory("${CMAKE_SOURCE_DIR}/opencpn-libs/wxsvg")
#  target_link_libraries(${PACKAGE_NAME} ocpn::wxsvg)

)

endmacro ()



