#include "ShaderManager.h"

#include <iostream>

namespace ECSEngine {

bool ShaderManager::RegisterShader(const std::string& shaderPath, const std::string& shaderName) {
    if (!sf::Shader::isAvailable()) {
        std::cerr << "Shaders are not supported on this machine\n";
        return false;
    }

    // already loaded under this name
    if (mShaders.find(shaderName) != mShaders.end()) return true;

    // build the shader in place, then load it; remove it again if loading fails
    auto it = mShaders.try_emplace(shaderName).first;
    if (!it->second.loadFromFile(shaderPath, sf::Shader::Type::Fragment)) {
        std::cerr << "Failed to load shader: " << shaderPath << "\n";
        mShaders.erase(it);
        return false;
    }
    return true;
}

sf::Shader* ShaderManager::GetShader(const std::string& shaderName) {
    auto it = mShaders.find(shaderName);
    return it == mShaders.end() ? nullptr : &it->second;
}

}  // namespace ECSEngine