#pragma once

#include <AnalemmaEngine/core/all_core.hpp>

namespace AE::Application::Managers {

    class SerializationManager {
    private:
        std::map<std::string, std::map<std::string, std::shared_ptr<Core::ISerializer>>> m_serializers;

    public:
        SerializationManager();
        ~SerializationManager() = default;

        void RegisterSerializer(std::string name, std::shared_ptr<Core::ISerializer> serializer);
        void UnRegisterSerializer(std::string name, std::string file_extension);
        std::shared_ptr<Core::ISerializer> GetSerializer(std::string name, std::string file_extension) const;

        /// @brief Serialize an object to a file
        /// @param name The name of the serializer
        /// @param file_path The path to the file (with the file extension)
        /// @param object The object to serialize
        /// @param append Whether to append to the file if it exists
        /// @return True if serialization was successful, false otherwise
        bool Serialize(std::string name, std::filesystem::path file_path, Core::ISerializable &object,
                       bool append = false);

        /// @brief Serialize an object to a file with a specific file extension
        /// @param name The name of the serializer
        /// @param file_path The path to the file (with or without the file extension)
        /// @param file_extension The file extension associated with the serializer
        /// @param object The object to serialize
        /// @param append Whether to append to the file if it exists
        /// @return True if serialization was successful, false otherwise
        bool Serialize(std::string name, std::filesystem::path file_path, std::string file_extension,
                       Core::ISerializable &object, bool append = false);

        bool Deserialize(std::string name, std::filesystem::path file_path, Core::ISerializable &object);
        bool Deserialize(std::string name, std::filesystem::path file_path, std::string file_extension,
                         Core::ISerializable &object);
    };
} // namespace AE::Application::Managers