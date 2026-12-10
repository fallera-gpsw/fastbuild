// TestJsonFile.cpp
//------------------------------------------------------------------------------

// Includes
//------------------------------------------------------------------------------
#include "FBuildTest.h"

// FBuildCore
#include "Tools/FBuild/FBuildCore/FBuild.h"
#include "Tools/FBuild/FBuildCore/Graph/NodeGraph.h"

#include "Core/Strings/AStackString.h"

//------------------------------------------------------------------------------
TEST_GROUP( TestJsonFile, FBuildTest )
{
public:
    const char * const mOutput = "../tmp/Test/JsonFile/catalog.json";
};

//------------------------------------------------------------------------------
TEST_CASE( TestJsonFile, Build )
{
    FBuildTestOptions options;
    options.m_ConfigFile = "Tools/FBuild/FBuildTest/Data/TestJsonFile/fbuild.bff";
    options.m_ForceCleanBuild = true;
    FBuildForTest fBuild( options );
    TEST_ASSERT( fBuild.Initialize() );

    // build (via alias)
    TEST_ASSERT( fBuild.Build( "JsonFile" ) );
    TEST_ASSERT( fBuild.SaveDependencyGraph( "../tmp/Test/JsonFile/fbuild.fdb" ) );

    // Check stats: Seen, Built, Type
    CheckStatsNode( 1, 1, Node::JSON_FILE_NODE );
    CheckStatsNode( 1, 1, Node::ALIAS_NODE );
    CheckStatsTotal( 2, 2 );

    // the json mirror of .Catalog: structs are objects, arrays of strings and of
    // structs are arrays, strings are escaped, ints and bools are json values,
    // and the merged structs (.Defaults + .Overrides) have their members merged
    AString json;
    LoadFileContentsAsString( mOutput, json );
    AString expected;
    LoadFileContentsAsString( "Tools/FBuild/FBuildTest/Data/TestJsonFile/expected.json", expected );
    json.Replace( "\r", "" );
    expected.Replace( "\r", "" );
    if ( json != expected )
    {
        OUTPUT( "Unexpected json:\n%s\nExpected:\n%s\n", json.Get(), expected.Get() );
        TEST_ASSERT( false );
    }
}

//------------------------------------------------------------------------------
TEST_CASE( TestJsonFile, Build_NoRebuild )
{
    FBuildTestOptions options;
    options.m_ConfigFile = "Tools/FBuild/FBuildTest/Data/TestJsonFile/fbuild.bff";
    FBuildForTest fBuild( options );
    TEST_ASSERT( fBuild.Initialize( "../tmp/Test/JsonFile/fbuild.fdb" ) );

    // build (via alias)
    TEST_ASSERT( fBuild.Build( "JsonFile" ) );

    // Check stats: Seen, Built, Type
    CheckStatsNode( 1, 0, Node::JSON_FILE_NODE );
    CheckStatsNode( 1, 1, Node::ALIAS_NODE );
    CheckStatsTotal( 2, 1 );
}

//------------------------------------------------------------------------------
TEST_CASE( TestJsonFile, Build_NoRebuild_BFFChange )
{
    FBuildTestOptions options;
    options.m_ConfigFile = "Tools/FBuild/FBuildTest/Data/TestJsonFile/fbuild.bff";
    options.m_ForceDBMigration_Debug = true; // Force bff modified re-parse

    FBuildForTest fBuild( options );
    TEST_ASSERT( fBuild.Initialize( "../tmp/Test/JsonFile/fbuild.fdb" ) );

    // build (via alias): the same json, nothing to write
    TEST_ASSERT( fBuild.Build( "JsonFile" ) );

    // Check stats: Seen, Built, Type
    CheckStatsNode( 1, 0, Node::JSON_FILE_NODE );
    CheckStatsNode( 1, 1, Node::ALIAS_NODE );
    CheckStatsTotal( 2, 1 );
}

//------------------------------------------------------------------------------
