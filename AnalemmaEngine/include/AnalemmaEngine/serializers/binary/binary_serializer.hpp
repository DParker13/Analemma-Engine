/**
 * @file binary_serializer.hpp
 * @brief Generic serializer for flat binary-serialized objects (.dat).
 */

#pragma once

#include <filesystem>

#include <AnalemmaEngine/core/iserializer.hpp>

namespace AE::Serializers {
    class BinarySerializer : public Core::ISerializer {
    public:
        bool Serialize(std::filesystem::path file_path, Core::ISerializable &object, bool append = false) override;
        bool Deserialize(std::filesystem::path file_path, Core::ISerializable &object) override;
        std::string GetFileExtension() const override { return ".dat"; }
    };
} // namespace AE::Serializers