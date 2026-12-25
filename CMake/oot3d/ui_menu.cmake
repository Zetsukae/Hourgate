# The in-game menu: a controller-friendly settings menu drawn by the
# integrated UI renderer (no ImGui), with its baked open fonts. The model,
# fonts and presentation are game-neutral; the rows bound to the title's
# setting owners live in native_game_runtime (oot3d_in_game_menu.cpp).
# Button prompts follow Input's prompt families (three_ds_recomp_input), with
# the menu's own glyph art.
add_library(oot3d_ui_menu STATIC EXCLUDE_FROM_ALL
    tools/oot3d/ui_menu/oot3d_menu_model.cpp
    tools/oot3d/ui_menu/oot3d_menu_font.cpp
    tools/oot3d/ui_menu/oot3d_menu_font_atlas_data.cpp
    tools/oot3d/ui_menu/oot3d_menu_art.cpp
    tools/oot3d/ui_menu/oot3d_menu_pages.cpp
    tools/oot3d/ui_menu/oot3d_menu_file_screen.cpp
    tools/oot3d/ui_menu/oot3d_menu_page_data.cpp
    tools/oot3d/ui_menu/oot3d_menu_glyphs.cpp
    tools/oot3d/ui_menu/oot3d_menu_button_glyphs.cpp
    tools/oot3d/ui_menu/oot3d_menu_pad_art.cpp
    tools/oot3d/ui_menu/oot3d_menu_pad_art_data.cpp
    tools/oot3d/ui_menu/oot3d_menu_prompts.cpp
    tools/oot3d/ui_menu/oot3d_menu_presentation.cpp
    tools/oot3d/ui_menu/oot3d_menu_help.cpp
    tools/oot3d/ui_menu/oot3d_menu_audio.cpp
)
target_include_directories(oot3d_ui_menu PUBLIC tools/oot3d/ui_menu)
target_link_libraries(oot3d_ui_menu PUBLIC
    oot3d_native_ui_contract
    oot3d_ui_n64_renderer
    three_ds_recomp_input
    stb)
oot3d_target_defaults(oot3d_ui_menu FOLDER Tools)

add_executable(oot3d_menu_tests EXCLUDE_FROM_ALL
    tools/oot3d/ui_menu/oot3d_menu_tests.cpp)
target_link_libraries(oot3d_menu_tests PRIVATE oot3d_ui_menu)
oot3d_target_defaults(oot3d_menu_tests FOLDER Tests)

# The TopScreen HUD's button labels as the glyphs of the bound inputs: the
# controls owner, the TopScreen labels and the menu's glyph art together.
add_executable(oot3d_hud_button_labels_tests EXCLUDE_FROM_ALL
    tools/oot3d/native_game_runtime/oot3d_hud_button_labels.cpp
    tools/oot3d/native_game_runtime/oot3d_hud_button_labels_tests.cpp)
target_link_libraries(oot3d_hud_button_labels_tests PRIVATE
    oot3d_ui_menu oot3d_ui_topscreen oot3d_native_control_config)
oot3d_target_defaults(oot3d_hud_button_labels_tests FOLDER Tests)

# The play screens of the modern controls: the item bar, the song sheet and
# the pause menu's four tabs. No guest memory; the title's part reads and
# writes the game's state (titles/oot3d/topscreen/oot3d_play_ui_runtime.cpp).
add_library(oot3d_ui_play STATIC EXCLUDE_FROM_ALL
    tools/oot3d/ui_play/oot3d_play_ui.cpp
    tools/oot3d/ui_play/oot3d_item_model.cpp
    tools/oot3d/ui_play/oot3d_item_model_view.cpp
    tools/oot3d/ui_play/oot3d_play_answers.cpp
    tools/oot3d/ui_play/oot3d_play_cinematic.cpp
    tools/oot3d/ui_play/oot3d_play_ui_presentation.cpp)
target_include_directories(oot3d_ui_play PUBLIC tools/oot3d/ui_play)
target_link_libraries(oot3d_ui_play PUBLIC oot3d_ui_menu PRIVATE oot3d_renderer_texture_decode)
oot3d_target_defaults(oot3d_ui_play FOLDER Tools)

add_executable(oot3d_play_ui_tests EXCLUDE_FROM_ALL
    tools/oot3d/ui_play/oot3d_play_ui_tests.cpp
    tools/oot3d/ui_play/oot3d_item_model_tests.cpp)
target_link_libraries(oot3d_play_ui_tests PRIVATE oot3d_ui_play)
oot3d_target_defaults(oot3d_play_ui_tests FOLDER Tests)
