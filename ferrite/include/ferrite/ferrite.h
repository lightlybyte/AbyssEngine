#pragma once
// ---------------------------------------------------------------------------
// ferrite/include/ferrite/ferrite.h — Ferrite language transpiler
// Ferrite is a C-like language that transpiles to high-performance C++.
// ---------------------------------------------------------------------------

#include <abyss/core/core.h>

#include <string>
#include <vector>
#include <optional>
#include <unordered_map>

namespace abyss::ferrite {

// ---------------------------------------------------------------------------
// AST Nodes
// ---------------------------------------------------------------------------

enum class NodeType {
    Program,
    FunctionDecl,
    Param,
    Block,
    VarDecl,
    Assign,
    BinaryExpr,
    UnaryExpr,
    CallExpr,
    Return,
    IfStmt,
    WhileStmt,
    ForStmt,
    StructDecl,
    StructField,
    IntegerLiteral,
    FloatLiteral,
    StringLiteral,
    BoolLiteral,
    True,
    False,
    Identifier,
    Break,
    Continue,
    ArrowAccess,
};

struct ASTNode {
    NodeType type;
    std::string text;          // raw source text (for identifiers, literals)
    std::vector<ASTNode> children;
    std::string typeName;      // resolved type (for type annotations)
    bool isMutable = false;
};

// ---------------------------------------------------------------------------
// Token
// ---------------------------------------------------------------------------

enum class TokenType {
    Unknown,
    Eof,
    Identifier,
    IntegerLiteral,
    FloatLiteral,
    StringLiteral,
    BoolLiteral,
    // Keywords
    Fn, Let, Mut, Struct, Return, If, Else, While, For, Break, Continue,
    True, False,
    // Punctuation
    LParen, RParen, LBrace, RBrace, LBracket, RBracket,
    Comma, Semicolon, Colon, Arrow,
    // Operators
    Plus, Minus, Star, Slash, Percent,
    Eq, Ne, Lt, Gt, Le, Ge,
    Assign, PlusAssign, MinusAssign, StarAssign, SlashAssign,
    And, Or, Not,
    Dot, ArrowAccess,
};

struct Token {
    TokenType type = TokenType::Unknown;
    std::string text;
    u32 line = 0;
    u32 column = 0;
};

// ---------------------------------------------------------------------------
// Compile result
// ---------------------------------------------------------------------------

struct CompileResult {
    bool success;
    std::string output;
    std::string errors;
};

// ---------------------------------------------------------------------------
// Transpiler
// ---------------------------------------------------------------------------

class Transpiler {
public:
    Transpiler();
    ~Transpiler();

    // Transpile source string to C++ header + source
    struct Output {
        std::string header;
        std::string source;
        std::string errors;
        bool success = false;
    };

    Output transpile(std::string_view source, std::string_view moduleName);

private:
    // Lexer
    std::vector<Token> tokenize(std::string_view source);

    // Parser
    ASTNode parseProgram(std::vector<Token>& tokens, usize& pos);
    ASTNode parseFunction(std::vector<Token>& tokens, usize& pos);
    ASTNode parseBlock(std::vector<Token>& tokens, usize& pos);
    ASTNode parseStatement(std::vector<Token>& tokens, usize& pos);
    ASTNode parseExpression(std::vector<Token>& tokens, usize& pos, i32 minPrec = 0);
    ASTNode parsePrimary(std::vector<Token>& tokens, usize& pos);

    // Code generation
    std::string generateHeader(const ASTNode& program);
    std::string generateSource(const ASTNode& program);

    std::string m_moduleName;
    std::vector<std::string> m_errors;
    u32 m_indent = 0;
};

// ---------------------------------------------------------------------------
// Convenience: compile a Ferrite file to C++ then invoke the C++ compiler
// ---------------------------------------------------------------------------

// Compile .ferrite source to an object file via the system C++ compiler.
CompileResult compileFerriteToObject(std::string_view ferriteSource,
                                     std::string_view moduleName,
                                     std::string_view outputObjectPath);

} // namespace abyss::ferrite