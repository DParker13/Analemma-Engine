#include <AnalemmaEngine/application/editor_module.hpp>
#include <AnalemmaEngine/application/game_module.hpp>
#include <AnalemmaEngine/editor/editor_gui.hpp>

/// @brief Creates an instance of the editor GUI.
/// @return Pointer to the newly created editor GUI instance.
AE_MODULE_API AE::Editor::EditorGUIBase *CreateEditorGUI() { return new AE::Editor::EditorGUI(); }

/// @brief Destroys an instance of the editor GUI.
/// @param p Pointer to the editor GUI instance to be destroyed.
/// @return None.
AE_MODULE_API void DestroyEditorGUI(AE::Editor::EditorGUIBase *p) { delete p; }