#pragma once
#include <string>
#include "third_party/json.hpp" // Utilizing your exact workspace path

class Validation {
public:
    // Checks that necessary fields are present, types align, and schemas are valid
    static bool validateJobPayload(const nlohmann::json& payload, std::string& outError);
};