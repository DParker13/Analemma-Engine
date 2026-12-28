/**
 * @file source_tree_window.hpp
 * @author Daniel Parker (DParker13)
 * @brief Window for viewing the project module source tree.
 * @version 0.1
 * @date 2026-12-02
 *
 * @copyright Copyright (c) 2026
 */
#pragma once

#include <AnalemmaEngine/editor/window_base.hpp>

namespace AE::Editor {
    namespace Managers {
        class ProjectManager;
    }

    /**
     * @class SourceTreeWindow
     * @brief Window for viewing the source tree.
     *
     * Displays sources currently discovered under the project source directories.
     */
    class SourceTreeWindow : public WindowBase {
    private:
        Managers::ProjectManager &m_project_manager;

    public:
        SourceTreeWindow(Managers::ProjectManager &project_manager)
            : WindowBase("Source Tree", true, true), m_project_manager(project_manager) {}
        ~SourceTreeWindow() = default;

        void RenderWindow() override;
    };
} // namespace AE::Editor