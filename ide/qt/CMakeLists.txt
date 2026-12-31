set(AMIGAIDE_CORE_SOURCES
    editor/LineNumberArea.h
    editor/LineNumberArea.cpp
    editor/EditorWidget.h
    editor/EditorWidget.cpp
    editor/EditorTabWidget.h
    editor/EditorTabWidget.cpp
    editor/CHighlighter.h
    editor/CHighlighter.cpp
    editor/AsmHighlighter.h
    editor/AsmHighlighter.cpp
    editor/HighlighterFactory.h
    editor/HighlighterFactory.cpp
    editor/EditorTheme.h
    editor/EditorTheme.cpp
    editor/CompletionModel.h
    editor/CompletionModel.cpp

    app/AppSettings.h
    app/AppSettings.cpp
    app/MainWindow.h
    app/MainWindow.cpp
    app/MainWindowVcs.cpp
    vcs/VcsRunner.cpp
    vcs/VcsRunner.h
    vcs/VcsDock.cpp
    vcs/VcsDock.h
    vcs/VcsDialogs.cpp
    vcs/VcsDialogs.h
    vcs/HistoryDock.cpp
    vcs/HistoryDock.h
    app/SettingsDialog.h
    app/SettingsDialog.cpp

    project/Project.h
    project/Project.cpp
    project/ProjectAide.h
    project/ProjectAide.cpp
    project/ProjectTreeDock.h
    project/ProjectTreeDock.cpp
    project/ProjectSettingsDialog.h
    project/ProjectSettingsDialog.cpp
    project/AddFileDialog.h
    project/AddFileDialog.cpp

    sdk/SdkDescriptor.h
    sdk/SdkDescriptor.cpp
    sdk/SdkRegistry.h
    sdk/SdkRegistry.cpp
    sdk/SdkEditDialog.h
    sdk/SdkEditDialog.cpp

    index/Symbol.h
    index/SymbolDatabase.h
    index/SymbolDatabase.cpp
    index/IncludeGraph.h
    index/IncludeGraph.cpp
    index/CSymbolParser.h
    index/CSymbolParser.cpp
    project/ProjectTemplates.h
    project/ProjectTemplates.cpp
    help/AceQuickRef.h
    help/AceQuickRef.cpp
    editor/BasicHighlighter.h
    editor/BasicHighlighter.cpp
    editor/EvoHighlighter.h
    editor/EvoHighlighter.cpp
    index/AsmSymbolParser.h
    index/AsmSymbolParser.cpp
    index/BasicSymbolParser.h
    index/BasicSymbolParser.cpp
    index/EvoSymbolParser.h
    index/EvoSymbolParser.cpp
    index/SfdIndex.h
    index/SfdIndex.cpp
    index/SymbolIndexer.h
    index/SymbolIndexer.cpp
    index/StructLayout.h
    index/StructLayout.cpp

    build/ToolchainConfig.h
    build/ToolchainConfig.cpp
    build/VcConfigGenerator.h
    build/VcConfigGenerator.cpp
    build/MakefileGenerator.h
    build/MakefileGenerator.cpp
    build/DiagnosticsParser.h
    build/DiagnosticsParser.cpp
    build/EvoDiagnostics.h
    build/EvoDiagnostics.cpp
    build/BuildManager.h
    build/BuildManager.cpp
    build/IconWriter.h
    build/IconWriter.cpp
    build/EmulatorRunner.h
    build/EmulatorRunner.cpp

    panes/Issue.h
    panes/IssueListModel.h
    panes/IssueListModel.cpp
    panes/IssuesPane.h
    panes/IssuesPane.cpp
    panes/OutputPane.h
    panes/OutputPane.cpp
    panes/SymbolsDock.h
    panes/SymbolsDock.cpp
    panes/SearchResultsDock.h
    panes/SearchResultsDock.cpp
    panes/MemoryMapDock.h
    panes/MemoryMapDock.cpp

    help/HelpDock.h
    help/HelpDock.cpp
    help/AutodocIndex.h
    help/AutodocIndex.cpp

    disasm/HunkReader.h
    disasm/HunkReader.cpp
    disasm/M68kDisassembler.h
    disasm/M68kDisassembler.cpp
    disasm/DisassemblyDialog.h
    disasm/DisassemblyDialog.cpp

    search/ProjectSearch.h
    search/ProjectSearch.cpp
)

add_library(amigaide_core STATIC ${AMIGAIDE_CORE_SOURCES})
target_include_directories(amigaide_core PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}
                                                  ${AMIGAIDE_GENERATED_DIR})
add_dependencies(amigaide_core amigaide_buildstamp)
# So AppSettings can default to the toolchain this build was configured
# against, rather than a hardcoded home directory.
target_compile_definitions(amigaide_core PRIVATE
    AMIGAIDE_DEFAULT_TOOLCHAIN_ROOT="${AMIGAIDE_TOOLCHAIN_ROOT}")
target_link_libraries(amigaide_core PUBLIC Qt6::Widgets Qt6::Concurrent aide_core)
amigaide_set_warnings(amigaide_core)

add_executable(amigaide MACOSX_BUNDLE main.cpp icons/icons.qrc)

# Program icon (icons/, made by tools/release/mkappicon.py)
if(WIN32)
    target_sources(amigaide PRIVATE icons/amigaide.rc)
    # windres looks for the .ico in the include paths, not next to the .rc
    target_include_directories(amigaide PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/icons)
elseif(APPLE)
    set(AMIGAIDE_ICNS "${CMAKE_CURRENT_SOURCE_DIR}/icons/amigaide.icns")
    set_source_files_properties("${AMIGAIDE_ICNS}" PROPERTIES MACOSX_PACKAGE_LOCATION Resources)
    target_sources(amigaide PRIVATE "${AMIGAIDE_ICNS}")
endif()
target_link_libraries(amigaide PRIVATE amigaide_core)
amigaide_set_warnings(amigaide)

# the bundle version is the program version from aide_version.h (it was
# a second, forgotten copy here)
file(STRINGS "${CMAKE_CURRENT_SOURCE_DIR}/../core/include/aide/aide_version.h"
     _aide_version_line REGEX "^#define AMIGAIDE_VERSION_STRING ")
string(REGEX REPLACE ".*\"([0-9.]+)\".*" "\\1" AMIGAIDE_BUNDLE_VERSION "${_aide_version_line}")
set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS
             "${CMAKE_CURRENT_SOURCE_DIR}/../core/include/aide/aide_version.h")

set_target_properties(amigaide PROPERTIES
    MACOSX_BUNDLE_BUNDLE_NAME "AmigaIDE"
    MACOSX_BUNDLE_ICON_FILE amigaide.icns
    MACOSX_BUNDLE_GUI_IDENTIFIER "org.amigaide.AmigaIDE"
    MACOSX_BUNDLE_BUNDLE_VERSION "${AMIGAIDE_BUNDLE_VERSION}"
    MACOSX_BUNDLE_SHORT_VERSION_STRING "${AMIGAIDE_BUNDLE_VERSION}"
    MACOSX_BUNDLE_COPYRIGHT "Copyright © 2026 Ronny Krüger"
)

amigaide_add_deploy_target(amigaide)

# Deploy the built binary into the toolchain's bin/ directory, alongside
# vc/vasmm68k_mot/vlink, so it can be launched from the same place as the
# rest of the AmigaOS cross-compile toolchain.
#
# This used to fan out to three destinations, two of them outside the build
# tree entirely (~/Dev/amiga/bin and the source tree's own bin/). One is
# enough: the toolchain root is generated by the bootstrap and is where every
# other tool already lives.
if(APPLE)
    # Only the bundle is deployed. Copying the bare executable out of it
    # produces something that cannot run: macdeployqt rewrites its rpath to
    # @executable_path/../Frameworks, which resolves to <toolchain>/Frameworks
    # once the binary sits in <toolchain>/bin -- the dynamic loader then fails
    # with "Library not loaded: @rpath/QtWidgets.framework". The old tree
    # shipped exactly that broken copy.
    #
    # A launcher script keeps `toolchain/bin/amigaide` working from a shell,
    # and double-clicking the bundle still launches without a Terminal window.
    add_custom_command(TARGET amigaide POST_BUILD
        COMMAND ${CMAKE_COMMAND} -E make_directory "${AMIGAIDE_TOOLCHAIN_ROOT}/bin"
        COMMAND ${CMAKE_COMMAND} -E rm -rf "${AMIGAIDE_TOOLCHAIN_ROOT}/bin/AmigaIDE.app"
        # ditto, not "cmake -E copy_directory": that resolves the symlinks
        # inside the frameworks, leaving an ambiguous bundle whose signature
        # no longer verifies (macOS then kills it at launch)
        COMMAND ditto $<TARGET_BUNDLE_DIR:amigaide> "${AMIGAIDE_TOOLCHAIN_ROOT}/bin/AmigaIDE.app"
        COMMAND ${CMAKE_COMMAND}
                -DDEST=${AMIGAIDE_TOOLCHAIN_ROOT}/bin/amigaide
                -P "${AMIGAIDE_ROOT}/cmake/WriteBundleLauncher.cmake"
        COMMENT "Deploying AmigaIDE.app into ${AMIGAIDE_TOOLCHAIN_ROOT}/bin"
        VERBATIM
    )
else()
    add_custom_command(TARGET amigaide POST_BUILD
        COMMAND ${CMAKE_COMMAND} -E make_directory "${AMIGAIDE_TOOLCHAIN_ROOT}/bin"
        COMMAND ${CMAKE_COMMAND} -E copy $<TARGET_FILE:amigaide> "${AMIGAIDE_TOOLCHAIN_ROOT}/bin/$<TARGET_FILE_NAME:amigaide>"
        COMMENT "Copying amigaide into ${AMIGAIDE_TOOLCHAIN_ROOT}/bin"
        VERBATIM
    )
endif()
