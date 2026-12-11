#pragma once

#include "wildwood/content.hpp"

namespace wildwood {

struct AuditReport {
    std::vector<std::string> progression;
    std::vector<std::string> unreachableQuests;
    std::vector<std::string> unreachableObjects;
};

// A static check for content authors. Walkability follows the same square
// player clearance as the runtime. Interactions use each object's reach.
AuditReport auditContent(const Content& content);

} // namespace wildwood
