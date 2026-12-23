#pragma once
#include <cstddef>
#include <functional>
#include "Patient.h"

// Common interface, so the three structures solve the SAME problem.
class PatientStore {
public:
    virtual ~PatientStore() {}
    virtual const char* name() const = 0;
    virtual void insert(const Patient& p) = 0;              // ID must be new
    virtual Patient* find(int id) = 0;                      // nullptr if absent
    virtual bool remove(int id, Patient& removed) = 0;
    virtual bool update(const Patient& p) = 0;              // match by p.id
    virtual bool popHighest(Patient& out) = 0;              // emergency scheduling
    virtual void forEach(const std::function<void(const Patient&)>& visit) const = 0;
    virtual size_t size() const = 0;
};
