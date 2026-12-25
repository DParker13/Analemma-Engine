/**
 * @file yaml_serializer.cpp
 * @author Daniel Parker (DParker13)
 * @brief YAML-backed implementation of the ISerializer interface.
 * @version 1.0
 * @date 2025-10-11
 *
 * @copyright Copyright (c) 2025
 */

#include <AnalemmaEngine/application/application.hpp>
#include <AnalemmaEngine/serializers/yaml/yaml_serialization_reader.hpp>
#include <AnalemmaEngine/serializers/yaml/yaml_serialization_writer.hpp>
#include <AnalemmaEngine/serializers/yaml/yaml_serializer.hpp>

namespace AE::Serializers {
    using namespace Core;

    bool YamlSerializer::Serialize(std::filesystem::path file_path, Core::ISerializable &object, bool append) {
        if (file_path.empty()) {
            LOG(Core::LoggingType::Error, "Failed to serialize YAML object: file_path is empty.");
            return false;
        }

        NormalizeFileExtension(file_path);

        try {
            YAML::Emitter out;
            out.SetIndent(2);
            YamlWriter writer(out);

            out << YAML::BeginMap;
            object.Serialize(writer);
            out << YAML::EndMap;

            if (!out.good() ||
                !writer.WriteToFile(file_path, append ? ISerializationWriter::FileWriteMode::Append
                                                      : ISerializationWriter::FileWriteMode::Overwrite)) {
                LOG(Core::LoggingType::Error, "Failed to write YAML file: " + file_path.string());
                return false;
            }
            return true;
        } catch (const std::exception &e) {
            LOG(Core::LoggingType::Error,
                "Failed to serialize YAML object: " + file_path.string() + " with error: " + e.what());
        } catch (...) {
            LOG(Core::LoggingType::Error, "Failed to serialize YAML object: " + file_path.string());
        }
        return false;
    }

    bool YamlSerializer::Deserialize(std::filesystem::path file_path, Core::ISerializable &object) {
        if (file_path.empty()) {
            LOG(Core::LoggingType::Error, "Failed to deserialize YAML object: file_path is empty.");
            return false;
        }

        NormalizeFileExtension(file_path);

        try {
            // Parse the YAML data
            YAML::Node in = YAML::LoadFile(file_path.string());
            YamlReader reader(in, file_path);

            // Deserialize the object data into the provided object
            object.Deserialize(reader);
            return true;
        } catch (const std::exception &e) {
            LOG(Core::LoggingType::Error,
                "Failed to deserialize YAML object: " + file_path.string() + " with error: " + e.what());
        } catch (...) {
            LOG(Core::LoggingType::Error, "Failed to deserialize YAML object: " + file_path.string());
        }
        return false;
    }
} // namespace AE::Serializers