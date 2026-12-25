#include <AnalemmaEngine/application/application.hpp>
#include <AnalemmaEngine/application/managers/serialization_manager.hpp>

#include <utility>

// BINARY
#include <AnalemmaEngine/serializers/binary/binary_entity_serializer.hpp> // Entity
#include <AnalemmaEngine/serializers/binary/binary_serializer.hpp>        // Basic
// YAML
#include <AnalemmaEngine/serializers/yaml/yaml_entity_serializer.hpp> // Entity
#include <AnalemmaEngine/serializers/yaml/yaml_serializer.hpp>        // Basic

namespace AE::Application::Managers {
    using namespace Serializers;

    namespace {
        std::string NormalizeExtension(std::string extension) {
            if (!extension.empty() && extension.front() != '.') {
                extension.insert(0, 1, '.');
            }
            return extension;
        }
    } // namespace

    /// @brief Construct a new Serialization Manager and register default serializers
    SerializationManager::SerializationManager() {
        // BINARY
        RegisterSerializer("Serializer", std::make_shared<BinarySerializer>());
        RegisterSerializer("EntitySerializer", std::make_shared<BinaryEntitySerializer>());

        // YAML
        RegisterSerializer("Serializer", std::make_shared<YamlSerializer>());
        RegisterSerializer("EntitySerializer", std::make_shared<YamlEntitySerializer>());
    }

    /// @brief Register a serializer for a specific file extension
    /// @param name The name of the serializer
    /// @param serializer The serializer instance to register; its extension may omit the leading dot.
    void SerializationManager::RegisterSerializer(std::string name, std::shared_ptr<Core::ISerializer> serializer) {
        std::string file_extension = NormalizeExtension(serializer->GetFileExtension());

        if (m_serializers.find(name) != m_serializers.end()) {
            if (m_serializers[name].find(file_extension) != m_serializers[name].end()) {
                LOG(LoggingType::Warning, "Serializer already registered for file extension: " + file_extension);
                return;
            }
            LOG(LoggingType::Info, "Registering serializer for file extension: " + file_extension);
            m_serializers[name].emplace(file_extension, std::move(serializer));
        }
        else {
            LOG(LoggingType::Info, "Registering serializer for file extension: " + file_extension);
            m_serializers.emplace(std::string(name), std::map<std::string, std::shared_ptr<Core::ISerializer>>{
                                                         {file_extension, std::move(serializer)}});
        }
    }

    /// @brief Unregister a serializer for a specific file extension
    /// @param name The name of the serializer
    /// @param file_extension The file extension associated with the serializer, with or without a leading dot.
    void SerializationManager::UnRegisterSerializer(std::string name, std::string file_extension) {
        file_extension = NormalizeExtension(std::move(file_extension));
        if (m_serializers.find(name) != m_serializers.end()) {
            if (m_serializers[name].find(file_extension) != m_serializers[name].end()) {
                m_serializers[name].erase(file_extension);
                if (m_serializers[name].empty()) {
                    LOG(LoggingType::Info, "No more serializers for: " + name + ", removing entry.");
                    m_serializers.erase(name);
                }
            }
            else {
                LOG(LoggingType::Info,
                    "Serializer not found for serializer: " + name + " file extension: " + file_extension);
            }
        }
    }

    /// @brief Get a serializer for a specific file extension
    /// @param name The name of the serializer
    /// @param file_extension The file extension associated with the serializer, with or without a leading dot.
    /// @return The serializer instance if found, nullptr otherwise
    std::shared_ptr<Core::ISerializer> SerializationManager::GetSerializer(std::string name,
                                                                           std::string file_extension) const {
        file_extension = NormalizeExtension(std::move(file_extension));
        const auto serializers = m_serializers.find(name);
        if (serializers != m_serializers.end()) {
            const auto serializer = serializers->second.find(file_extension);
            if (serializer != serializers->second.end()) {
                return serializer->second;
            }
        }

        LOG(LoggingType::Warning, "Serializer not found: " + name + " file extension: " + file_extension);
        return nullptr;
    }

    /// @brief Serialize an object to a file using a specific serializer
    /// @param name The name of the serializer
    /// @param file_path The path to the file to serialize to (file extension is necessary)
    /// @param object The object to serialize
    /// @param append Whether to append to the file if it exists
    /// @return True if serialization was successful, false otherwise
    bool SerializationManager::Serialize(std::string name, std::filesystem::path file_path, Core::ISerializable &object,
                                         bool append) {
        return Serialize(name, file_path, file_path.extension().string(), object, append);
    }

    /// @brief Serialize an object to a file using a specific serializer and file extension
    /// @param name The name of the serializer
    /// @param file_path The path to the file to serialize to (with or without the file extension)
    /// @param file_extension The file extension associated with the serializer, with or without a leading dot.
    /// @param object The object to serialize
    /// @param append Whether to append to the file if it exists
    /// @return True if serialization was successful, false otherwise
    bool SerializationManager::Serialize(std::string name, std::filesystem::path file_path, std::string file_extension,
                                         Core::ISerializable &object, bool append) {
        if (name.empty() || file_extension.empty() || file_path.empty()) {
            LOG(LoggingType::Warning, "Serializer name, file extension, or file path is empty for serialization.");
            return false;
        }

        auto serializer = GetSerializer(name, file_extension);
        if (serializer) {
            if (file_path.has_extension()) {
                return serializer->Serialize(file_path, object, append);
            }
            else {
                return serializer->Serialize(file_path.replace_extension(file_extension), object, append);
            }
        }
        else {
            LOG(LoggingType::Warning,
                "Serializer not found for serialization: " + name + " file extension: " + file_extension);
            return false;
        }
    }

    /// @brief Deserialize an object from a file using a specific serializer and file extension
    /// @param name The name of the serializer
    /// @param file_path The path to the file to deserialize from (file extension not needed)
    /// @param file_extension The file extension associated with the serializer, with or without a leading dot.
    /// @param object The object to deserialize into
    /// @return True if deserialization was successful, false otherwise
    bool SerializationManager::Deserialize(std::string name, std::filesystem::path file_path,
                                           std::string file_extension, Core::ISerializable &object) {
        if (name.empty() || file_path.empty()) {
            LOG(LoggingType::Warning, "Serializer name or file path is empty for deserialization.");
            return false;
        }

        // Try to find the matching filename ignoring the extension if no file extension is provided
        if (file_extension.empty()) {
            for (const auto &file : std::filesystem::directory_iterator(file_path.parent_path())) {
                if (file.is_regular_file() && file.path().stem() == file_path.stem()) {
                    auto serializer = GetSerializer(name, file.path().extension().string());
                    if (serializer) {
                        return serializer->Deserialize(file.path(), object);
                    }
                }
            }
        }

        // Get the serializer with the provided file extension
        auto serializer = GetSerializer(name, file_extension);
        if (serializer) {
            if (file_path.has_extension()) {
                return serializer->Deserialize(file_path, object);
            }
            else {
                return serializer->Deserialize(file_path.replace_extension(file_extension), object);
            }
        }
        LOG(LoggingType::Warning,
            "Serializer not found for deserialization: " + name + " file extension: " + file_extension);
        return false;
    }

    /// @brief Deserialize an object from a file using a specific serializer, inferring the file extension from the file
    /// path
    /// @param name The name of the serializer
    /// @param file_path The path to the file to deserialize from (file extension is necessary)
    /// @param object The object to deserialize into
    /// @return True if deserialization was successful, false otherwise
    bool SerializationManager::Deserialize(std::string name, std::filesystem::path file_path,
                                           Core::ISerializable &object) {
        return Deserialize(name, file_path, file_path.extension().string(), object);
    }
} // namespace AE::Application::Managers