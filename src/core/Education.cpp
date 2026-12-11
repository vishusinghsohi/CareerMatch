#include "core/Education.h"

namespace cm {

std::string toString(Education level)
{
    switch (level) {
    case Education::None:       return "No requirement";
    case Education::HighSchool: return "High school";
    case Education::Diploma:    return "College diploma";
    case Education::Bachelor:   return "Bachelor's degree";
    case Education::Master:     return "Master's degree";
    case Education::Doctorate:  return "Doctorate";
    }
    return "Unknown";
}

Education educationFromInt(int value)
{
    if (value <= static_cast<int>(Education::None))
        return Education::None;
    if (value >= static_cast<int>(Education::Doctorate))
        return Education::Doctorate;
    return static_cast<Education>(value);
}

const std::vector<Education>& allEducationLevels()
{
    static const std::vector<Education> levels = {
        Education::None, Education::HighSchool, Education::Diploma,
        Education::Bachelor, Education::Master, Education::Doctorate
    };
    return levels;
}

} // namespace cm
