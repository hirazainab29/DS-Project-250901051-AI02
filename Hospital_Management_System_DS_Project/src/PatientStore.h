#pragma once
#include <cstddef>
#include <functional>
#include "Patient.h"

class PatientStore {
public:
    virtual ~PatientStore() {}
    virtual const char* name() const = 0;
    virtual void insert(const Patient& p) = 0;              
    virtual Patient* find(int id) = 0;                     
    virtual bool remove(int id, Patient& removed) = 0;
    virtual bool update(const Patient& p) = 0;             
    virtual bool popHighest(Patient& out) = 0;              
    virtual void forEach(const std::function<void(const Patient&)>& visit) const = 0;
    virtual size_t size() const = 0;
};
