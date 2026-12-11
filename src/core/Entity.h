#pragma once

#include <string>

namespace cm {

// Abstract base for every persisted domain object (Candidate, Job).
// Provides identity and forces subclasses to describe and validate themselves.
class Entity {
public:
    virtual ~Entity() = default;

    int id() const noexcept { return m_id; }
    void setId(int id) noexcept { m_id = id; }
    bool isNew() const noexcept { return m_id <= 0; }

    virtual std::string displayName() const = 0;
    virtual std::string summary() const = 0;

    // Returns true when the object can be saved; otherwise fills `error`.
    virtual bool isValid(std::string* error = nullptr) const = 0;

protected:
    Entity() = default;
    Entity(const Entity&) = default;
    Entity& operator=(const Entity&) = default;
    Entity(Entity&&) noexcept = default;
    Entity& operator=(Entity&&) noexcept = default;

private:
    int m_id = 0;
};

} // namespace cm
