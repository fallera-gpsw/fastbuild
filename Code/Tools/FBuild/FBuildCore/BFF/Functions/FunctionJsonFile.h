// FunctionJsonFile
//------------------------------------------------------------------------------
#pragma once

// Includes
//------------------------------------------------------------------------------
#include "Function.h"

// FunctionJsonFile
//------------------------------------------------------------------------------
class FunctionJsonFile : public Function
{
public:
    explicit FunctionJsonFile();
    virtual ~FunctionJsonFile() override;

protected:
    virtual bool AcceptsHeader() const override;
    virtual Node * CreateNode() const override;
};

//------------------------------------------------------------------------------
