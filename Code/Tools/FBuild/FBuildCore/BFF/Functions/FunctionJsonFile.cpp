// FunctionJsonFile
//------------------------------------------------------------------------------

// Includes
//------------------------------------------------------------------------------
#include "FunctionJsonFile.h"
#include "Tools/FBuild/FBuildCore/Graph/JsonFileNode.h"

// CONSTRUCTOR
//------------------------------------------------------------------------------
FunctionJsonFile::FunctionJsonFile()
    : Function( "JsonFile" )
{
}

// DESTRUCTOR
//------------------------------------------------------------------------------
/*virtual*/ FunctionJsonFile::~FunctionJsonFile() = default;

// AcceptsHeader
//------------------------------------------------------------------------------
/*virtual*/ bool FunctionJsonFile::AcceptsHeader() const
{
    return true;
}

// CreateNode
//------------------------------------------------------------------------------
/*virtual*/ Node * FunctionJsonFile::CreateNode() const
{
    return FNEW( JsonFileNode );
}

//------------------------------------------------------------------------------
