#include "const.h"

std::string xorString(const std::string& input)
{
    std::string result = input;
    for (size_t i = 0; i < result.size(); ++i) {
        result[i] = static_cast<char>(result[i] ^ 12);
    }
    return result;
}
