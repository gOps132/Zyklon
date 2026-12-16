#include "Component.h"

namespace Zyklon {

Component::Component(const std::string &p_name) : m_name(p_name), m_uuid() {}

void Component::setActive(bool p_active) { m_active = p_active; }

} // namespace Zyklon
