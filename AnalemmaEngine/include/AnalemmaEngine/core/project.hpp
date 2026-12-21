/**
 * @file project.hpp
 * @author Daniel Parker (DParker13)
 * @brief Managing project data and state.
 * @version 0.1
 * @date 2026-03-25
 *
 * @copyright Copyright (c) 2026
 *
 */

#pragma once

#include <AnalemmaEngine/core/config.hpp>
#include <AnalemmaEngine/core/iserializable.hpp>
#include <filesystem>
#include <string>

namespace AE::Core {
    class Project : public ISerializable {
    private:
        std::string m_name = "New Project";
        float m_version;
        std::string m_file_name;
        std::filesystem::path m_directory;

    public:
        Project() : m_version(VERSION) {
            m_file_name = GenerateFileNameWithoutExtension();
            m_directory = std::filesystem::current_path();
        }

        std::string GetName() const { return m_name; }
        void SetName(std::string_view name) {
            m_name = name;
            m_file_name = GenerateFileNameWithoutExtension();
        }
        float GetVersion() const { return m_version; }
        std::string GetFileName() const { return m_file_name; }
        std::filesystem::path GetDirectory() const { return m_directory; }
        void SetDirectory(std::filesystem::path const &directory) { m_directory = directory; }

        void Serialize(ISerializationWriter &out) const override {
            out.BeginSection("Project");
            out.Write("name", m_name);
            out.Write("version", m_version);
            out.EndSection();
        }

        void Deserialize(ISerializationReader &in) override {
            in.BeginSection("Project");
            std::string name;
            in.Read("name", name);
            SetName(name);
            in.Read("version", m_version);
            m_directory = in.GetSourcePath().parent_path();
            in.EndSection();
        }

    private:
        /// @brief Generates a lowercase filename from the scene name, replacing spaces with underscores.
        /// @return The scene filename.
        std::string GenerateFileNameWithoutExtension() const {
            std::string filename = m_name;
            for (char &character : filename) {
                character =
                    character == ' ' ? '_' : static_cast<char>(std::tolower(static_cast<unsigned char>(character)));
            }

            return filename;
        }
    };
} // namespace AE::Core