# --- Version ------------------------------------------------------------
# ChronoDiskMapTranslations.cmake 1.0.29

# --- Version history ----------------------------------------------------
# v1.0.29: Initial release, adapted from Chrono IP Scanner's (application-requirements.md 8.3)

# Translations with Poedit. US English is written in the code; every other language is a .po file in translations/,
# made in Poedit from the template translations/chrono-disk-map.pot, added later (the owner, Q48).
#
#   cmake --build build --target update_translations
#       gathers every text of the code into translations/chrono-disk-map.ts (Qt's own format), writes from that
#       translations/chrono-disk-map.pot, the template Poedit opens, and brings the plural forms of US English up to
#       date in translations/chrono-disk-map_en_US.ts ("1 message", "3 messages"), which is kept as
#       translations/chrono-disk-map_en_US.po.
#
# Every translations/chrono-disk-map_<language>.po is compiled at build time and carried inside the program, under
# :/i18n, with Qt's own texts in that language beside it as qtbase_<language>.qm: Qt's file where Qt has the
# language, our own translations/qt/qtbase_<language>.ts where it has not (pt_PT, nb). English needs none.

set(CHRONO_DISK_MAP_TRANSLATIONS_DIR "${PROJECT_SOURCE_DIR}/translations")

add_custom_target(update_translations
    COMMAND Qt6::lupdate -silent -locations relative -extensions cpp,h
            "${PROJECT_SOURCE_DIR}/src"
            -ts "${CHRONO_DISK_MAP_TRANSLATIONS_DIR}/chrono-disk-map.ts"
    COMMAND Qt6::lconvert -i "${CHRONO_DISK_MAP_TRANSLATIONS_DIR}/chrono-disk-map.ts"
            -o "${CHRONO_DISK_MAP_TRANSLATIONS_DIR}/chrono-disk-map.pot" -of pot
    COMMAND Qt6::lconvert -i "${CHRONO_DISK_MAP_TRANSLATIONS_DIR}/chrono-disk-map_en_US.po"
            -o "${CHRONO_DISK_MAP_TRANSLATIONS_DIR}/chrono-disk-map_en_US.ts" -target-language en_US
    COMMAND Qt6::lupdate -silent -pluralonly -locations none -extensions cpp,h
            "${PROJECT_SOURCE_DIR}/src"
            -ts "${CHRONO_DISK_MAP_TRANSLATIONS_DIR}/chrono-disk-map_en_US.ts"
    COMMAND Qt6::lconvert -i "${CHRONO_DISK_MAP_TRANSLATIONS_DIR}/chrono-disk-map_en_US.ts"
            -o "${CHRONO_DISK_MAP_TRANSLATIONS_DIR}/chrono-disk-map_en_US.po" -of po
    COMMAND ${CMAKE_COMMAND} -E remove "${CHRONO_DISK_MAP_TRANSLATIONS_DIR}/chrono-disk-map_en_US.ts"
    WORKING_DIRECTORY "${PROJECT_SOURCE_DIR}"
    COMMENT "Gathering the texts into translations/chrono-disk-map.ts, chrono-disk-map.pot and the US English plurals"
    VERBATIM
)

# Compiles every .po into a .qm and carries them inside the given target.
function(chrono_disk_map_add_translations target)
    file(GLOB po_files CONFIGURE_DEPENDS "${CHRONO_DISK_MAP_TRANSLATIONS_DIR}/chrono-disk-map_*.po")
    set(qm_files "")
    file(MAKE_DIRECTORY "${CMAKE_CURRENT_BINARY_DIR}/i18n")
    foreach(po_file IN LISTS po_files)
        get_filename_component(name "${po_file}" NAME_WE)
        set(qm_file "${CMAKE_CURRENT_BINARY_DIR}/i18n/${name}.qm")
        add_custom_command(
            OUTPUT "${qm_file}"
            COMMAND Qt6::lconvert -i "${po_file}" -o "${qm_file}" -of qm
            DEPENDS "${po_file}"
            VERBATIM
        )
        list(APPEND qm_files "${qm_file}")
        string(REGEX REPLACE "^chrono-disk-map_" "" code "${name}")
        if(code MATCHES "^en")
            continue()
        endif()
        set(qt_qm "${CMAKE_CURRENT_BINARY_DIR}/i18n/qtbase_${code}.qm")
        set(own_ts "${CHRONO_DISK_MAP_TRANSLATIONS_DIR}/qt/qtbase_${code}.ts")
        set(qt_shipped "${QT6_INSTALL_PREFIX}/${QT6_INSTALL_TRANSLATIONS}/qtbase_${code}.qm")
        if(EXISTS "${own_ts}")
            add_custom_command(
                OUTPUT "${qt_qm}"
                COMMAND Qt6::lconvert -i "${own_ts}" -o "${qt_qm}" -of qm
                DEPENDS "${own_ts}"
                VERBATIM
            )
        elseif(EXISTS "${qt_shipped}")
            configure_file("${qt_shipped}" "${qt_qm}" COPYONLY)
        else()
            message(FATAL_ERROR "Qt's own texts in '${code}' are missing: ${qt_shipped}")
        endif()
        list(APPEND qm_files "${qt_qm}")
    endforeach()
    if(qm_files)
        qt_add_resources(${target} chrono_disk_map_translations
            PREFIX "/i18n"
            BASE "${CMAKE_CURRENT_BINARY_DIR}/i18n"
            FILES ${qm_files}
        )
    endif()
endfunction()
