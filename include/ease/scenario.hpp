#pragma once

#include "ease/simulation.hpp"

#include <iosfwd>
#include <string>

namespace ease {

Scenario loadScenario(std::istream& input, const std::string& source_name);

}  // namespace ease
