#pragma once

#include <string>
#include <unordered_map>

#include <SFML/Graphics/Shader.hpp>

namespace ECSEngine {

// owns the shaders of one scene, looked up by name
// pointers returned by GetShader stay valid until this ShaderManager (its scene) is destroyed
class ShaderManager {
public:
    // loads a fragment shader from shaderPath and stores it under shaderName
    // returns false (and prints why) if shaders are unsupported or the file fails to load
    bool RegisterShader(const std::string& shaderPath, const std::string& shaderName);

    // returns the shader registered as shaderName, or nullptr if there is none
    // the ShaderManager owns it: never delete the pointer
    sf::Shader* GetShader(const std::string& shaderName);

private:
    // unordered_map never moves its elements, so returned pointers stay valid
    std::unordered_map<std::string, sf::Shader> mShaders;
};

}  // namespace ECSEngine