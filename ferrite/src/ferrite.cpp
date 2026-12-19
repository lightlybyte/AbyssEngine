// ---------------------------------------------------------------------------
// ferrite/src/ferrite.cpp — Ferrite language transpiler
// ---------------------------------------------------------------------------

#include <ferrite/ferrite.h>

#include <iostream>
#include <sstream>
#include <algorithm>
#include <cctype>

namespace abyss::ferrite {

static bool isIdentifierStart(char c) {
    return std::isalpha((unsigned char)c) || c == '_';
}

static bool isIdentifierCont(char c) {
    return std::isalnum((unsigned char)c) || c == '_';
}

static bool isDigit(char c) { return std::isdigit((unsigned char)c); }

static TokenType keywordType(const std::string& text) {
    if (text == "fn") return TokenType::Fn;
    if (text == "let") return TokenType::Let;
    if (text == "mut") return TokenType::Mut;
    if (text == "struct") return TokenType::Struct;
    if (text == "return") return TokenType::Return;
    if (text == "if") return TokenType::If;
    if (text == "else") return TokenType::Else;
    if (text == "while") return TokenType::While;
    if (text == "for") return TokenType::For;
    if (text == "break") return TokenType::Break;
    if (text == "continue") return TokenType::Continue;
    if (text == "true") return TokenType::True;
    if (text == "false") return TokenType::False;
    return TokenType::Identifier;
}

std::vector<Token> Transpiler::tokenize(std::string_view source) {
    std::vector<Token> tokens;
    u32 line = 1, col = 1;
    usize i = 0;
    auto peek = [&](usize offset = 0) -> char {
        if (i + offset < source.size()) return source[i + offset];
        return '\0';
    };
    auto next = [&]() -> char {
        char c = peek();
        i++;
        if (c == '\n') { line++; col = 1; } else { col++; }
        return c;
    };

    while (i < source.size()) {
        char c = peek();
        if (std::isspace((unsigned char)c)) { next(); continue; }
        if (c == '/' && peek(1) == '/') { while (i < source.size() && peek() != '\n') next(); continue; }
        if (c == '/' && peek(1) == '*') { next(); next(); while (i < source.size() && !(peek() == '*' && peek(1) == '/')) next(); if (i < source.size()) { next(); next(); } continue; }

        Token tok;
        tok.line = line;
        tok.column = col;

        if (isIdentifierStart(c)) {
            std::string text;
            while (i < source.size() && isIdentifierCont(peek())) text += next();
            tok.type = keywordType(text);
            tok.text = text;
            tokens.push_back(tok);
            continue;
        }
        if (isDigit(c) || (c == '.' && isDigit(peek(1)))) {
            std::string text;
            bool isFloat = false;
            while (i < source.size() && (isDigit(peek()) || peek() == '.')) {
                if (peek() == '.') isFloat = true;
                text += next();
            }
            tok.type = isFloat ? TokenType::FloatLiteral : TokenType::IntegerLiteral;
            tok.text = text;
            tokens.push_back(tok);
            continue;
        }
        if (c == '"') {
            next();
            std::string text;
            while (i < source.size() && peek() != '"') {
                if (peek() == '\\' && peek(1) != '\0') { next(); text += next(); }
                else text += next();
            }
            if (i < source.size()) next();
            tok.type = TokenType::StringLiteral;
            tok.text = text;
            tokens.push_back(tok);
            continue;
        }

        if (c == '=' && peek(1) == '=') { next(); next(); tok.type = TokenType::Eq; tok.text = "=="; tokens.push_back(tok); continue; }
        if (c == '!' && peek(1) == '=') { next(); next(); tok.type = TokenType::Ne; tok.text = "!="; tokens.push_back(tok); continue; }
        if (c == '<' && peek(1) == '=') { next(); next(); tok.type = TokenType::Le; tok.text = "<="; tokens.push_back(tok); continue; }
        if (c == '>' && peek(1) == '=') { next(); next(); tok.type = TokenType::Ge; tok.text = ">="; tokens.push_back(tok); continue; }
        if (c == '+' && peek(1) == '=') { next(); next(); tok.type = TokenType::PlusAssign; tok.text = "+="; tokens.push_back(tok); continue; }
        if (c == '-' && peek(1) == '=') { next(); next(); tok.type = TokenType::MinusAssign; tok.text = "-="; tokens.push_back(tok); continue; }
        if (c == '*' && peek(1) == '=') { next(); next(); tok.type = TokenType::StarAssign; tok.text = "*="; tokens.push_back(tok); continue; }
        if (c == '/' && peek(1) == '=') { next(); next(); tok.type = TokenType::SlashAssign; tok.text = "/="; tokens.push_back(tok); continue; }
        if (c == '&' && peek(1) == '&') { next(); next(); tok.type = TokenType::And; tok.text = "&&"; tokens.push_back(tok); continue; }
        if (c == '|' && peek(1) == '|') { next(); next(); tok.type = TokenType::Or; tok.text = "||"; tokens.push_back(tok); continue; }
        if (c == '-' && peek(1) == '>') { next(); next(); tok.type = TokenType::ArrowAccess; tok.text = "->"; tokens.push_back(tok); continue; }

        switch (c) {
            case '(': next(); tok.type = TokenType::LParen; tok.text = "("; break;
            case ')': next(); tok.type = TokenType::RParen; tok.text = ")"; break;
            case '{': next(); tok.type = TokenType::LBrace; tok.text = "{"; break;
            case '}': next(); tok.type = TokenType::RBrace; tok.text = "}"; break;
            case '[': next(); tok.type = TokenType::LBracket; tok.text = "["; break;
            case ']': next(); tok.type = TokenType::RBracket; tok.text = "]"; break;
            case ',': next(); tok.type = TokenType::Comma; tok.text = ","; break;
            case ';': next(); tok.type = TokenType::Semicolon; tok.text = ";"; break;
            case ':': next(); tok.type = TokenType::Colon; tok.text = ":"; break;
            case '+': next(); tok.type = TokenType::Plus; tok.text = "+"; break;
            case '-': next(); tok.type = TokenType::Minus; tok.text = "-"; break;
            case '*': next(); tok.type = TokenType::Star; tok.text = "*"; break;
            case '/': next(); tok.type = TokenType::Slash; tok.text = "/"; break;
            case '%': next(); tok.type = TokenType::Percent; tok.text = "%"; break;
            case '=': next(); tok.type = TokenType::Assign; tok.text = "="; break;
            case '<': next(); tok.type = TokenType::Lt; tok.text = "<"; break;
            case '>': next(); tok.type = TokenType::Gt; tok.text = ">"; break;
            case '.': next(); tok.type = TokenType::Dot; tok.text = "."; break;
            case '!': next(); tok.type = TokenType::Not; tok.text = "!"; break;
            default:
                tok.type = TokenType::Unknown;
                tok.text = std::string(1, c);
                next();
                break;
        }
        tokens.push_back(tok);
    }

    Token eof;
    eof.type = TokenType::Eof;
    eof.line = line;
    eof.column = col;
    tokens.push_back(eof);
    return tokens;
}

static i32 precedence(TokenType t) {
    switch (t) {
        case TokenType::Or: return 1;
        case TokenType::And: return 2;
        case TokenType::Eq: case TokenType::Ne: return 3;
        case TokenType::Lt: case TokenType::Gt: case TokenType::Le: case TokenType::Ge: return 4;
        case TokenType::Plus: case TokenType::Minus: return 5;
        case TokenType::Star: case TokenType::Slash: case TokenType::Percent: return 6;
        default: return 0;
    }
}

Transpiler::Transpiler() = default;
Transpiler::~Transpiler() = default;

Transpiler::Output Transpiler::transpile(std::string_view source,
                                         std::string_view moduleName) {
    Output out;
    m_moduleName = moduleName;
    m_errors.clear();

    auto tokens = tokenize(source);
    usize pos = 0;
    ASTNode program = parseProgram(tokens, pos);

    if (!m_errors.empty()) {
        out.success = false;
        for (const auto& e : m_errors) out.errors += e + "\n";
        return out;
    }

    out.header = generateHeader(program);
    out.source = generateSource(program);
    out.success = true;
    return out;
}

ASTNode Transpiler::parseProgram(std::vector<Token>& tokens, usize& pos) {
    ASTNode program;
    program.type = NodeType::Program;
    while (pos < tokens.size() && tokens[pos].type != TokenType::Eof) {
        if (tokens[pos].type == TokenType::Semicolon) { pos++; continue; }
        if (tokens[pos].type == TokenType::Fn) {
            program.children.push_back(parseFunction(tokens, pos));
        } else if (tokens[pos].type == TokenType::Struct) {
            ASTNode node;
            node.type = NodeType::StructDecl;
            pos++;
            if (pos < tokens.size() && tokens[pos].type == TokenType::Identifier) {
                node.text = tokens[pos].text;
                pos++;
            }
            if (pos < tokens.size() && tokens[pos].type == TokenType::LBrace) pos++;
            while (pos < tokens.size() && tokens[pos].type != TokenType::RBrace &&
                   tokens[pos].type != TokenType::Eof) {
                ASTNode field;
                field.type = NodeType::StructField;
                if (tokens[pos].type == TokenType::Identifier) {
                    field.text = tokens[pos].text;
                    pos++;
                }
                if (pos < tokens.size() && tokens[pos].type == TokenType::Colon) pos++;
                if (pos < tokens.size() && tokens[pos].type == TokenType::Identifier) {
                    field.typeName = tokens[pos].text;
                    pos++;
                }
                if (pos < tokens.size() && tokens[pos].type == TokenType::Semicolon) pos++;
                node.children.push_back(field);
            }
            if (pos < tokens.size() && tokens[pos].type == TokenType::RBrace) pos++;
            program.children.push_back(node);
        } else {
            m_errors.push_back("Unexpected token: " + tokens[pos].text);
            pos++;
        }
    }
    return program;
}

ASTNode Transpiler::parseFunction(std::vector<Token>& tokens, usize& pos) {
    ASTNode node;
    node.type = NodeType::FunctionDecl;
    pos++;
    if (pos < tokens.size() && tokens[pos].type == TokenType::Identifier) {
        node.text = tokens[pos].text;
        pos++;
    }
    if (pos < tokens.size() && tokens[pos].type == TokenType::LParen) pos++;
    while (pos < tokens.size() && tokens[pos].type != TokenType::RParen &&
           tokens[pos].type != TokenType::Eof) {
        ASTNode param;
        param.type = NodeType::Param;
        if (tokens[pos].type == TokenType::Mut) { param.isMutable = true; pos++; }
        if (pos < tokens.size() && tokens[pos].type == TokenType::Identifier) {
            param.text = tokens[pos].text;
            pos++;
        }
        if (pos < tokens.size() && tokens[pos].type == TokenType::Colon) pos++;
        if (pos < tokens.size() && tokens[pos].type == TokenType::Identifier) {
            param.typeName = tokens[pos].text;
            pos++;
        }
        node.children.push_back(param);
        if (pos < tokens.size() && tokens[pos].type == TokenType::Comma) pos++;
    }
    if (pos < tokens.size() && tokens[pos].type == TokenType::RParen) pos++;
    if (pos < tokens.size() && tokens[pos].type == TokenType::Arrow) pos++;
    if (pos < tokens.size() && tokens[pos].type == TokenType::Identifier) {
        node.typeName = tokens[pos].text;
        pos++;
    }
    if (pos < tokens.size() && tokens[pos].type == TokenType::LBrace) pos++;
    node.children.push_back(parseBlock(tokens, pos));
    return node;
}

ASTNode Transpiler::parseBlock(std::vector<Token>& tokens, usize& pos) {
    ASTNode node;
    node.type = NodeType::Block;
    while (pos < tokens.size() && tokens[pos].type != TokenType::RBrace &&
           tokens[pos].type != TokenType::Eof) {
        node.children.push_back(parseStatement(tokens, pos));
    }
    if (pos < tokens.size() && tokens[pos].type == TokenType::RBrace) pos++;
    return node;
}

ASTNode Transpiler::parseStatement(std::vector<Token>& tokens, usize& pos) {
    ASTNode node;
    if (tokens[pos].type == TokenType::Let || tokens[pos].type == TokenType::Mut) {
        node.type = NodeType::VarDecl;
        if (tokens[pos].type == TokenType::Mut) node.isMutable = true;
        pos++;
        if (pos < tokens.size() && tokens[pos].type == TokenType::Identifier) {
            node.text = tokens[pos].text;
            pos++;
        }
        if (pos < tokens.size() && tokens[pos].type == TokenType::Colon) {
            pos++;
            if (pos < tokens.size() && tokens[pos].type == TokenType::Identifier) {
                node.typeName = tokens[pos].text;
                pos++;
            }
        }
        if (pos < tokens.size() && tokens[pos].type == TokenType::Assign) pos++;
        node.children.push_back(parseExpression(tokens, pos));
        if (pos < tokens.size() && tokens[pos].type == TokenType::Semicolon) pos++;
    } else if (tokens[pos].type == TokenType::Return) {
        node.type = NodeType::Return;
        pos++;
        node.children.push_back(parseExpression(tokens, pos));
        if (pos < tokens.size() && tokens[pos].type == TokenType::Semicolon) pos++;
    } else if (tokens[pos].type == TokenType::If) {
        node.type = NodeType::IfStmt;
        pos++;
        if (pos < tokens.size() && tokens[pos].type == TokenType::LParen) pos++;
        node.children.push_back(parseExpression(tokens, pos));
        if (pos < tokens.size() && tokens[pos].type == TokenType::RParen) pos++;
        node.children.push_back(parseBlock(tokens, pos));
        if (pos < tokens.size() && tokens[pos].type == TokenType::Else) {
            pos++;
            ASTNode elseNode;
            elseNode.type = NodeType::Block;
            if (pos < tokens.size() && tokens[pos].type == TokenType::If) {
                elseNode.children.push_back(parseStatement(tokens, pos));
            } else if (pos < tokens.size() && tokens[pos].type == TokenType::LBrace) {
                elseNode = parseBlock(tokens, pos);
            }
            node.children.push_back(elseNode);
        }
    } else if (tokens[pos].type == TokenType::While) {
        node.type = NodeType::WhileStmt;
        pos++;
        if (pos < tokens.size() && tokens[pos].type == TokenType::LParen) pos++;
        node.children.push_back(parseExpression(tokens, pos));
        if (pos < tokens.size() && tokens[pos].type == TokenType::RParen) pos++;
        node.children.push_back(parseBlock(tokens, pos));
    } else if (tokens[pos].type == TokenType::For) {
        node.type = NodeType::ForStmt;
        pos++;
        if (pos < tokens.size() && tokens[pos].type == TokenType::LParen) pos++;
        if (pos < tokens.size() && tokens[pos].type != TokenType::Semicolon)
            node.children.push_back(parseStatement(tokens, pos));
        if (pos < tokens.size() && tokens[pos].type == TokenType::Semicolon) pos++;
        if (pos < tokens.size() && tokens[pos].type != TokenType::Semicolon)
            node.children.push_back(parseExpression(tokens, pos));
        if (pos < tokens.size() && tokens[pos].type == TokenType::Semicolon) pos++;
        if (pos < tokens.size() && tokens[pos].type != TokenType::RParen)
            node.children.push_back(parseExpression(tokens, pos));
        if (pos < tokens.size() && tokens[pos].type == TokenType::RParen) pos++;
        node.children.push_back(parseBlock(tokens, pos));
    } else if (tokens[pos].type == TokenType::Break) {
        node.type = NodeType::Break;
        pos++;
        if (pos < tokens.size() && tokens[pos].type == TokenType::Semicolon) pos++;
    } else if (tokens[pos].type == TokenType::Continue) {
        node.type = NodeType::Continue;
        pos++;
        if (pos < tokens.size() && tokens[pos].type == TokenType::Semicolon) pos++;
    } else if (tokens[pos].type == TokenType::LBrace) {
        node = parseBlock(tokens, pos);
    } else {
        node = parseExpression(tokens, pos);
        if (pos < tokens.size() && tokens[pos].type == TokenType::Semicolon) pos++;
    }
    return node;
}

ASTNode Transpiler::parseExpression(std::vector<Token>& tokens, usize& pos, i32 minPrec) {
    ASTNode left = parsePrimary(tokens, pos);
    while (pos < tokens.size()) {
        TokenType t = tokens[pos].type;
        i32 prec = precedence(t);
        if (prec < minPrec) break;
        if (t == TokenType::Assign || t == TokenType::PlusAssign ||
            t == TokenType::MinusAssign || t == TokenType::StarAssign ||
            t == TokenType::SlashAssign) {
            std::string op = tokens[pos].text;
            pos++;
            ASTNode right = parseExpression(tokens, pos, prec);
            ASTNode assign;
            assign.type = NodeType::Assign;
            assign.text = op;
            assign.children.push_back(left);
            assign.children.push_back(right);
            left = assign;
            continue;
        }
        if (t == TokenType::LParen) {
            pos++;
            ASTNode call;
            call.type = NodeType::CallExpr;
            call.text = left.text;
            call.children.push_back(left);
            while (pos < tokens.size() && tokens[pos].type != TokenType::RParen) {
                call.children.push_back(parseExpression(tokens, pos));
                if (pos < tokens.size() && tokens[pos].type == TokenType::Comma) pos++;
            }
            if (pos < tokens.size() && tokens[pos].type == TokenType::RParen) pos++;
            left = call;
            continue;
        }
        if (prec == 0) break;
        std::string op = tokens[pos].text;
        pos++;
        ASTNode right = parseExpression(tokens, pos, prec + 1);
        ASTNode bin;
        bin.type = NodeType::BinaryExpr;
        bin.text = op;
        bin.children.push_back(left);
        bin.children.push_back(right);
        left = bin;
    }
    return left;
}

ASTNode Transpiler::parsePrimary(std::vector<Token>& tokens, usize& pos) {
    ASTNode node;
    TokenType t = tokens[pos].type;
    if (t == TokenType::IntegerLiteral || t == TokenType::FloatLiteral ||
        t == TokenType::StringLiteral || t == TokenType::True ||
        t == TokenType::False || t == TokenType::Identifier) {
        node.type = (t == TokenType::IntegerLiteral) ? NodeType::IntegerLiteral :
                    (t == TokenType::FloatLiteral) ? NodeType::FloatLiteral :
                    (t == TokenType::StringLiteral) ? NodeType::StringLiteral :
                    (t == TokenType::True) ? NodeType::BoolLiteral :
                    (t == TokenType::False) ? NodeType::BoolLiteral : NodeType::Identifier;
        node.text = tokens[pos].text;
        pos++;
    } else if (t == TokenType::LParen) {
        pos++;
        node = parseExpression(tokens, pos);
        if (pos < tokens.size() && tokens[pos].type == TokenType::RParen) pos++;
    } else if (t == TokenType::Minus) {
        pos++;
        ASTNode inner = parsePrimary(tokens, pos);
        node.type = NodeType::UnaryExpr;
        node.text = "-";
        node.children.push_back(inner);
    } else if (t == TokenType::Not) {
        pos++;
        ASTNode inner = parsePrimary(tokens, pos);
        node.type = NodeType::UnaryExpr;
        node.text = "!";
        node.children.push_back(inner);
    } else {
        m_errors.push_back("Unexpected token in expression: " + tokens[pos].text);
        pos++;
    }
    while (pos < tokens.size() && tokens[pos].type == TokenType::Dot) {
        pos++;
        ASTNode member;
        member.type = NodeType::Identifier;
        if (pos < tokens.size() && tokens[pos].type == TokenType::Identifier) {
            member.text = tokens[pos].text;
            pos++;
        }
        ASTNode access;
        access.type = NodeType::ArrowAccess;
        access.text = ".";
        access.children.push_back(node);
        access.children.push_back(member);
        node = access;
    }
    return node;
}

static std::string indentStr(u32 indent) {
    return std::string(indent * 4, ' ');
}

static std::string cppType(const std::string& ferriteType) {
    if (ferriteType == "i32") return "i32";
    if (ferriteType == "u32") return "u32";
    if (ferriteType == "f32") return "f32";
    if (ferriteType == "f64") return "f64";
    if (ferriteType == "bool") return "bool";
    if (ferriteType == "void") return "void";
    if (ferriteType == "String") return "std::string";
    return ferriteType;
}

static std::string ferriteLiteral(const ASTNode& n) {
    if (n.type == NodeType::True) return "true";
    if (n.type == NodeType::False) return "false";
    return n.text;
}

static std::string genExpr(const ASTNode& n, u32& indent) {
    (void)indent;
    switch (n.type) {
        case NodeType::IntegerLiteral:
        case NodeType::FloatLiteral:
        case NodeType::StringLiteral:
        case NodeType::BoolLiteral:
        case NodeType::Identifier:
            return n.text;
        case NodeType::UnaryExpr:
            return "(" + n.text + genExpr(n.children[0], indent) + ")";
        case NodeType::BinaryExpr:
            return "(" + genExpr(n.children[0], indent) + " " + n.text + " " +
                   genExpr(n.children[1], indent) + ")";
        case NodeType::Assign:
            return genExpr(n.children[0], indent) + " " + n.text + " " +
                   genExpr(n.children[1], indent);
        case NodeType::CallExpr: {
            std::string call = genExpr(n.children[0], indent) + "(";
            for (size_t i = 1; i < n.children.size(); ++i) {
                if (i > 1) call += ", ";
                call += genExpr(n.children[i], indent);
            }
            call += ")";
            return call;
        }
        case NodeType::ArrowAccess:
            return genExpr(n.children[0], indent) + n.text + genExpr(n.children[1], indent);
        default:
            return "/* unknown expr */";
    }
}

static std::string genStmt(const ASTNode& n, u32& indent) {
    std::string s;
    switch (n.type) {
        case NodeType::Block: {
            s += indentStr(indent) + "{\n";
            indent++;
            for (const auto& c : n.children) {
                s += genStmt(c, indent);
            }
            indent--;
            s += indentStr(indent) + "}\n";
            break;
        }
        case NodeType::VarDecl: {
            s += indentStr(indent);
            if (!n.typeName.empty()) {
                s += cppType(n.typeName) + " ";
            } else {
                s += "auto ";
            }
            s += n.text + " = " + genExpr(n.children[0], indent) + ";\n";
            break;
        }
        case NodeType::Return: {
            s += indentStr(indent) + "return " +
                 (n.children.empty() ? "" : genExpr(n.children[0], indent)) + ";\n";
            break;
        }
        case NodeType::IfStmt: {
            s += indentStr(indent) + "if (" + genExpr(n.children[0], indent) + ") ";
            s += genStmt(n.children[1], indent);
            if (n.children.size() > 2) {
                s += indentStr(indent) + "else ";
                s += genStmt(n.children[2], indent);
            }
            break;
        }
        case NodeType::WhileStmt: {
            s += indentStr(indent) + "while (" + genExpr(n.children[0], indent) + ") ";
            s += genStmt(n.children[1], indent);
            break;
        }
        case NodeType::ForStmt: {
            s += indentStr(indent) + "for (";
            if (!n.children[0].children.empty())
                s += genStmt(n.children[0], indent) + " ";
            else s += "; ";
            s += genExpr(n.children[1], indent) + "; ";
            if (n.children.size() > 2 && !n.children[2].children.empty())
                s += genExpr(n.children[2], indent);
            s += ") ";
            s += genStmt(n.children[3], indent);
            break;
        }
        case NodeType::Break:
            s += indentStr(indent) + "break;\n";
            break;
        case NodeType::Continue:
            s += indentStr(indent) + "continue;\n";
            break;
        default:
            s += indentStr(indent) + genExpr(n, indent) + ";\n";
            break;
    }
    return s;
}

std::string Transpiler::generateHeader(const ASTNode& program) {
    std::stringstream ss;
    ss << "#pragma once\n";
    ss << "// Auto-generated by Ferrite transpiler (AbyssEngine " << ABYSS_VERSION_STRING << ")\n";
    ss << "// Do not edit by hand.\n\n";
    ss << "#include <abyss/core/core.h>\n\n";

    for (const auto& child : program.children) {
        if (child.type == NodeType::FunctionDecl) {
            ss << cppType(child.typeName) << " " << child.text << "(";
            for (size_t i = 0; i < child.children.size(); ++i) {
                if (i > 0) ss << ", ";
                const auto& param = child.children[i];
                if (param.type != NodeType::Param) continue;
                ss << cppType(param.typeName) << " " << param.text;
            }
            ss << ");\n";
        }
    }
    return ss.str();
}

std::string Transpiler::generateSource(const ASTNode& program) {
    std::stringstream ss;
    ss << "// Auto-generated by Ferrite transpiler\n";
    ss << "#include \"" << m_moduleName << ".h\"\n\n";

    for (const auto& child : program.children) {
        if (child.type == NodeType::FunctionDecl) {
            u32 indent = 0;
            ss << cppType(child.typeName) << " " << child.text << "(";
            bool first = true;
            for (const auto& param : child.children) {
                if (param.type != NodeType::Param) continue;
                if (!first) ss << ", ";
                first = false;
                ss << cppType(param.typeName) << " " << param.text;
            }
            ss << ") {\n";
            for (const auto& stmt : child.children) {
                if (stmt.type == NodeType::Block) {
                    ss << genStmt(stmt, indent);
                }
            }
            ss << "}\n\n";
        }
    }
    return ss.str();
}

CompileResult compileFerriteToObject(
    std::string_view ferriteSource, std::string_view moduleName,
    std::string_view outputObjectPath) {

    CompileResult result;
    result.success = false;

    Transpiler transpiler;
    auto output = transpiler.transpile(ferriteSource, moduleName);
    if (!output.success) {
        result.errors = output.errors;
        return result;
    }

    (void)outputObjectPath;
    result.success = true;
    result.output = "Transpiled " + std::string(moduleName) + " successfully.";
    return result;
}

} // namespace abyss::ferrite