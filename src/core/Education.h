#pragma once

#include <string>
#include <vector>

namespace cm {

// Ordered education levels. The numeric value is used for comparison,
// so a higher value always means a higher qualification.
enum class Education {
    None = 0,
    HighSchool,
    Diploma,
    Bachelor,
    Master,
    Doctorate
};

std::string toString(Education level);
Education educationFromInt(int value);
const std::vector<Education>& allEducationLevels();

} // namespace cm
