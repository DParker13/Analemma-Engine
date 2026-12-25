/**
 * @file iserializer.hpp
 * @author Daniel Parker (DParker13)
 * @brief Abstract interface for serialization.
 * @version 0.1
 * @date 2026-06-19
 *
 * @copyright Copyright (c) 2026
 */

#pragma once

#include <filesystem>
#include <string>

#include <AnalemmaEngine/core/iserializable.hpp>

namespace AE::Core {
    struct ISerializer {
        virtual ~ISerializer() = default;

        virtual bool Serialize(std::filesystem::path file_path, Core::ISerializable &object, bool append = false) = 0;

        /// @brief Deserializes an object from a file. When implemented it should check if the file exists and is valid
        /// before attempting deserialization.
        /// @param file_path The path to the file to deserialize from.
        /// @param object The object to populate with deserialized data.
        /// @return True if deserialization was successful, false otherwise.
        virtual bool Deserialize(std::filesystem::path file_path, Core::ISerializable &object) = 0;
        virtual std::string GetFileExtension() const = 0;
        virtual bool FileExists(std::filesystem::path file_path) { return std::filesystem::exists(file_path); }

    protected:
        /// @brief Replaces or appends the serializer's extension to a nonempty file path.
        void NormalizeFileExtension(std::filesystem::path &file_path) const {
            file_path.replace_extension(GetFileExtension());
        }
    };
} // namespace AE::Core
