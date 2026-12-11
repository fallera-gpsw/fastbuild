// JsonFileNode
//------------------------------------------------------------------------------
#pragma once

// Includes
//------------------------------------------------------------------------------
// FBuildCore
#include "Tools/FBuild/FBuildCore/Graph/FileNode.h"

// Core
#include "Core/Containers/Array.h"

// Forward Declarations
//------------------------------------------------------------------------------
class BFFVariable;

// JsonFileNode
//------------------------------------------------------------------------------
// Writes .JsonFileOutput with the json mirror of the .JsonFileInput variable:
// a struct is an object (one member per variable, the leading '.' dropped),
// an array of structs an array of objects, a string a json string, an array of
// strings an array of json strings, an int a number and a bool true/false.
class JsonFileNode : public FileNode
{
    REFLECT_NODE_DECLARE( JsonFileNode )
public:
    explicit JsonFileNode();
    virtual bool Initialize( NodeGraph & nodeGraph, const BFFToken * iter, const Function * function ) override;
    virtual ~JsonFileNode() override;

    static Node::Type GetTypeS() { return Node::JSON_FILE_NODE; }

    // the json text of a variable, nested at indentation level 'depth' (tabs)
    static void WriteJson( const BFFVariable & variable, uint32_t depth, AString & outJson );

private:
    virtual bool DetermineNeedToBuildStatic() const override;
    virtual BuildResult DoBuild( Job * job ) override;

    void EmitCompilationMessage() const;

    // Exposed Properties
    AString m_JsonFileOutput;
    bool m_JsonFileAlways;
    Array<Node *> m_PreBuildDependencyNames;

    // Internal State
    AString m_JsonFileContents; // generated from .JsonFileInput when the bff is parsed
};

//------------------------------------------------------------------------------
