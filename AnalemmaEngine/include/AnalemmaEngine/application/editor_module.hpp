/**
 * @file editor_module.hpp
 * @author Daniel Parker (DParker13)
 * @brief Helper header for implementing a native editor module.
 * @version 0.1
 * @date 2026-12-16
 *
 * @copyright Copyright (c) 2026
 */

#pragma once

namespace AE::Editor {
    class EditorGUIBase;
}
using CreateEditorFn = AE::Editor::EditorGUIBase *(*)();
using DestroyEditorFn = void (*)(AE::Editor::EditorGUIBase *);