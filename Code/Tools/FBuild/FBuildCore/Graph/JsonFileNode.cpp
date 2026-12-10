// JsonFileNode.cpp
//------------------------------------------------------------------------------

// Includes
//------------------------------------------------------------------------------
#include "JsonFileNode.h"

// FBuildCore
#include "Tools/FBuild/FBuildCore/BFF/BFFStackFrame.h"
#include "Tools/FBuild/FBuildCore/BFF/BFFVariable.h"
#include "Tools/FBuild/FBuildCore/BFF/Functions/Function.h"
#include "Tools/FBuild/FBuildCore/Error.h"
#include "Tools/FBuild/FBuildCore/FBuild.h"
#include "Tools/FBuild/FBuildCore/FLog.h"
#include "Tools/FBuild/FBuildCore/Graph/NodeGraph.h"

// Core
#include "Core/FileIO/FileStream.h"
#include "Core/Strings/AStackString.h"

// Reflection
//------------------------------------------------------------------------------
REFLECT_NODE_BEGIN( JsonFileNode, Node, MetaName( "JsonFileOutput" ) + MetaFile() )
    REFLECT( m_JsonFileAlways )
    REFLECT( m_Hidden )
    REFLECT_RENAME( m_PreBuildDependencyNames, "PreBuildDependencies", MetaFile() + MetaAllowNonFile() )
    REFLECT( m_JsonFileContents, MetaHidden() )
REFLECT_END( JsonFileNode )

// JsonFileNodeHelpers
//------------------------------------------------------------------------------
namespace JsonFileNodeHelpers
{
    void Indent( uint32_t depth, AString & outJson )
    {
        for ( uint32_t i = 0; i < depth; ++i )
        {
            outJson += '\t';
        }
    }

    void WriteString( const AString & string, AString & outJson )
    {
        outJson += '"';
        for ( const char * pos = string.Get(); pos < string.GetEnd(); ++pos )
        {
            const char c = *pos;
            switch ( c )
            {
                case '"': outJson += "\\\""; break;
                case '\\': outJson += "\\\\"; break;
                case '\n': outJson += "\\n"; break;
                case '\r': outJson += "\\r"; break;
                case '\t': outJson += "\\t"; break;
                default:
                {
                    if ( static_cast<unsigned char>( c ) < 0x20 )
                    {
                        outJson.AppendFormat( "\\u%04x", static_cast<uint32_t>( c ) );
                    }
                    else
                    {
                        outJson += c;
                    }
                    break;
                }
            }
        }
        outJson += '"';
    }

    // the member name of a struct variable: its name without the leading '.'
    void WriteMemberName( const AString & name, AString & outJson )
    {
        AStackString memberName( name );
        if ( memberName.BeginsWith( '.' ) )
        {
            memberName.Assign( name.Get() + 1, name.GetEnd() );
        }
        WriteString( memberName, outJson );
    }
}

// CONSTRUCTOR
//------------------------------------------------------------------------------
JsonFileNode::JsonFileNode()
    : FileNode()
    , m_JsonFileAlways( false )
{
    m_Type = JSON_FILE_NODE;
    m_LastBuildTimeMs = 10; // higher default than a file node
}

// Initialize
//------------------------------------------------------------------------------
/*virtual*/ bool JsonFileNode::Initialize( NodeGraph & /*nodeGraph*/, const BFFToken * iter, const Function * function )
{
    // .PreBuildDependencies
    m_PreBuildDependencies.Add( m_PreBuildDependencyNames );

    // .JsonFileInput: any variable, mirrored into json now, while the bff variables exist
    const BFFVariable * input = BFFStackFrame::GetVar( ".JsonFileInput" );
    if ( input == nullptr )
    {
        Error::Error_1101_MissingProperty( iter, function, AStackString( ".JsonFileInput" ) );
        return false;
    }
    m_JsonFileContents.Clear();
    WriteJson( *input, 0, m_JsonFileContents );
    m_JsonFileContents += '\n';

    return true;
}

// DESTRUCTOR
//------------------------------------------------------------------------------
JsonFileNode::~JsonFileNode() = default;

// WriteJson
//------------------------------------------------------------------------------
/*static*/ void JsonFileNode::WriteJson( const BFFVariable & variable, uint32_t depth, AString & outJson )
{
    switch ( variable.GetType() )
    {
        case BFFVariable::VAR_STRING:
        {
            JsonFileNodeHelpers::WriteString( variable.GetString(), outJson );
            return;
        }
        case BFFVariable::VAR_BOOL:
        {
            outJson += variable.GetBool() ? "true" : "false";
            return;
        }
        case BFFVariable::VAR_INT:
        {
            outJson.AppendFormat( "%i", variable.GetInt() );
            return;
        }
        case BFFVariable::VAR_ARRAY_OF_STRINGS:
        {
            const Array<AString> & strings = variable.GetArrayOfStrings();
            if ( strings.IsEmpty() )
            {
                outJson += "[]";
                return;
            }
            outJson += "[\n";
            for ( size_t i = 0; i < strings.GetSize(); ++i )
            {
                JsonFileNodeHelpers::Indent( depth + 1, outJson );
                JsonFileNodeHelpers::WriteString( strings[ i ], outJson );
                outJson += ( i + 1 < strings.GetSize() ) ? ",\n" : "\n";
            }
            JsonFileNodeHelpers::Indent( depth, outJson );
            outJson += ']';
            return;
        }
        case BFFVariable::VAR_STRUCT:
        {
            const Array<const BFFVariable *> & members = variable.GetStructMembers();
            if ( members.IsEmpty() )
            {
                outJson += "{}";
                return;
            }
            outJson += "{\n";
            for ( size_t i = 0; i < members.GetSize(); ++i )
            {
                JsonFileNodeHelpers::Indent( depth + 1, outJson );
                JsonFileNodeHelpers::WriteMemberName( members[ i ]->GetName(), outJson );
                outJson += ": ";
                WriteJson( *members[ i ], depth + 1, outJson );
                outJson += ( i + 1 < members.GetSize() ) ? ",\n" : "\n";
            }
            JsonFileNodeHelpers::Indent( depth, outJson );
            outJson += '}';
            return;
        }
        case BFFVariable::VAR_ARRAY_OF_STRUCTS:
        {
            const Array<const BFFVariable *> & structs = variable.GetArrayOfStructs();
            if ( structs.IsEmpty() )
            {
                outJson += "[]";
                return;
            }
            outJson += "[\n";
            for ( size_t i = 0; i < structs.GetSize(); ++i )
            {
                JsonFileNodeHelpers::Indent( depth + 1, outJson );
                WriteJson( *structs[ i ], depth + 1, outJson );
                outJson += ( i + 1 < structs.GetSize() ) ? ",\n" : "\n";
            }
            JsonFileNodeHelpers::Indent( depth, outJson );
            outJson += ']';
            return;
        }
        case BFFVariable::VAR_ANY:
        case BFFVariable::MAX_VAR_TYPES:
        {
            break;
        }
    }
    ASSERT( false ); // all variable types are handled above
    outJson += "null";
}

// DetermineNeedToBuildStatic
//------------------------------------------------------------------------------
/*virtual*/ bool JsonFileNode::DetermineNeedToBuildStatic() const
{
    if ( m_JsonFileAlways )
    {
        FLOG_VERBOSE( "Need to build '%s' (JsonFileAlways = true)", GetName().Get() );
        return true;
    }
    return Node::DetermineNeedToBuildStatic();
}

// DoBuild
//------------------------------------------------------------------------------
/*virtual*/ Node::BuildResult JsonFileNode::DoBuild( Job * /*job*/ )
{
    EmitCompilationMessage();

    FileStream stream;
    if ( !stream.Open( GetName().Get(), FileStream::WRITE_ONLY ) )
    {
        FLOG_ERROR( "Could not open '%s' for writing", GetName().Get() );
        return BuildResult::eFailed;
    }
    const uint64_t nWritten = stream.WriteBuffer( m_JsonFileContents.Get(), m_JsonFileContents.GetLength() );
    stream.Close();

    if ( nWritten != m_JsonFileContents.GetLength() )
    {
        FLOG_ERROR( "Failed to write all to '%s'", GetName().Get() );
        return BuildResult::eFailed;
    }

    Node::RecordStampFromBuiltFile();

    return BuildResult::eOk;
}

// EmitCompilationMessage
//------------------------------------------------------------------------------
void JsonFileNode::EmitCompilationMessage() const
{
    if ( FBuild::Get().GetOptions().m_ShowCommandSummary )
    {
        AStackString output;
        output += "Json: ";
        output += GetName();
        output += '\n';

        // output all at once for contiguousness
        FLOG_OUTPUT( output );
    }
}

//------------------------------------------------------------------------------
