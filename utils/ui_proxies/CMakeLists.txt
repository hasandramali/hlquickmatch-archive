cmake_minimum_required(VERSION 3.9)
project(UIProxies)

if(NOT WIN32)
	return()
endif()

option(BUILD_UI_PROXIES "Build vgui/vgui2/gameui proxy DLLs (GoldSrc compatibility)" ON)
if(NOT BUILD_UI_PROXIES)
	return()
endif()

function(add_ui_proxy target_name dll_basename)
	add_library(${target_name} SHARED ui_proxy.cpp)
	target_compile_definitions(${target_name} PRIVATE PROXY_DLL_BASENAME="${dll_basename}")
	set_target_properties(${target_name} PROPERTIES OUTPUT_NAME "${dll_basename}")

	# Put proxies into cl_dlls alongside client.dll so they're colocated with the mod's client code.
	set(_ui_proxy_outdir "${CMAKE_BINARY_DIR}/cleanout/${GAMEDIR}/${CLIENT_INSTALL_DIR}")
	add_custom_command(TARGET ${target_name}
		POST_BUILD
		COMMAND ${CMAKE_COMMAND} -E make_directory
			"${_ui_proxy_outdir}"
		COMMAND ${CMAKE_COMMAND} -E copy
			"$<TARGET_FILE:${target_name}>"
			"${_ui_proxy_outdir}/"
	)

	install(TARGETS ${target_name}
		RUNTIME DESTINATION "${GAMEDIR}/${CLIENT_INSTALL_DIR}/"
		LIBRARY DESTINATION "${GAMEDIR}/${CLIENT_INSTALL_DIR}/"
		PERMISSIONS OWNER_READ OWNER_WRITE OWNER_EXECUTE
			GROUP_READ GROUP_EXECUTE
			WORLD_READ WORLD_EXECUTE)
endfunction()

add_ui_proxy(vgui_proxy vgui)
add_ui_proxy(vgui2_proxy vgui2)
add_ui_proxy(gameui_proxy gameui)
