#include <iostream>
#include <string>
#include <vector>
#include <sstream>
#include <cctype>

// v2.0: Added support for initialization and comparisons (<, >)
enum class TokenType {
    Identifier, Number, If, Else, While, Int,
    LBrace, RBrace, LParen, RParen, Semicolon,
    Assign, Plus, Minus, Less, Greater, // Added < and >
    EndOfFile, Unknown
};

struct Token {
    TokenType type;
    std::string lexeme;
};

class Lexer {
public:
    explicit Lexer(const std::string &src) : source(src), pos(0) {}
    Token nextToken() {
        skipWhitespace();
        if (pos >= source.size()) return {TokenType::EndOfFile, ""};
        char c = source[pos];
        if (std::isalpha(c) || c == '_') return identifierOrKeyword();
        if (std::isdigit(c)) return number();
        pos++;
        switch (c) {
            case '{': return {TokenType::LBrace, "{"};
            case '}': return {TokenType::RBrace, "}"};
            case '(': return {TokenType::LParen, "("};
            case ')': return {TokenType::RParen, ")"};
            case ';': return {TokenType::Semicolon, ";"};
            case '=': return {TokenType::Assign, "="};
            case '+': return {TokenType::Plus, "+"};
            case '-': return {TokenType::Minus, "-"};
            case '<': return {TokenType::Less, "<"};    // Added
            case '>': return {TokenType::Greater, ">"}; // Added
            default:  return {TokenType::Unknown, std::string(1, c)};
        }
    }
    Token peekToken() {
        size_t saved = pos;
        Token t = nextToken();
        pos = saved;
        return t;
    }
private:
    std::string source;
    size_t pos;
    void skipWhitespace() {
        while (pos < source.size() && std::isspace(source[pos])) pos++;
    }
    Token identifierOrKeyword() {
        size_t start = pos;
        while (pos < source.size() && (std::isalnum(source[pos]) || source[pos] == '_')) pos++;
        std::string text = source.substr(start, pos - start);
        if (text == "if") return {TokenType::If, text};
        if (text == "else") return {TokenType::Else, text};
        if (text == "while") return {TokenType::While, text};
        if (text == "int") return {TokenType::Int, text};
        return {TokenType::Identifier, text};
    }
    Token number() {
        size_t start = pos;
        while (pos < source.size() && std::isdigit(source[pos])) pos++;
        return {TokenType::Number, source.substr(start, pos - start)};
    }
};

enum class ASTType { Program, Block, VarDecl, Assign, If, While, Binary, Identifier, Number };

struct ASTNode {
    ASTType type;
    std::string value;
    std::vector<ASTNode*> children;
    explicit ASTNode(ASTType t, const std::string &v = "") : type(t), value(v) {}
};

class Parser {
public:
    explicit Parser(Lexer &lexer) : lex(lexer) { current = lex.nextToken(); }
    ASTNode* parseProgram() {
        ASTNode* prog = new ASTNode(ASTType::Program);
        while (current.type != TokenType::EndOfFile) prog->children.push_back(parseStatement());
        return prog;
    }
private:
    Lexer &lex;
    Token current;
    void advance() { current = lex.nextToken(); }
    void expect(TokenType t, const std::string &msg) {
        if (current.type != t) throw std::runtime_error(msg);
        advance();
    }
    ASTNode* parseStatement() {
        if (current.type == TokenType::Int) return parseVarDecl();
        if (current.type == TokenType::If) return parseIf();
        if (current.type == TokenType::While) return parseWhile();
        if (current.type == TokenType::LBrace) return parseBlock();
        return parseAssignment();
    }
    ASTNode* parseBlock() {
        expect(TokenType::LBrace, "Expected '{'");
        ASTNode* block = new ASTNode(ASTType::Block);
        while (current.type != TokenType::RBrace) block->children.push_back(parseStatement());
        expect(TokenType::RBrace, "Expected '}'");
        return block;
    }
    ASTNode* parseVarDecl() {
        expect(TokenType::Int, "Expected 'int'");
        std::string name = current.lexeme;
        expect(TokenType::Identifier, "Expected ID");
        ASTNode* decl = new ASTNode(ASTType::VarDecl, name);
        // Fix: Support "int a = 5;" initialization
        if (current.type == TokenType::Assign) {
            advance(); // skip =
            decl->children.push_back(parseExpression()); 
        }
        expect(TokenType::Semicolon, "Expected ';'");
        return decl;
    }
    ASTNode* parseAssignment() {
        std::string name = current.lexeme;
        expect(TokenType::Identifier, "Expected ID");
        expect(TokenType::Assign, "Expected '='");
        ASTNode* expr = parseExpression();
        expect(TokenType::Semicolon, "Expected ';'");
        ASTNode* node = new ASTNode(ASTType::Assign, name);
        node->children.push_back(expr);
        return node;
    }
    ASTNode* parseIf() {
        expect(TokenType::If, "Expected 'if'");
        expect(TokenType::LParen, "Expected '('");
        ASTNode* cond = parseExpression();
        expect(TokenType::RParen, "Expected ')'");
        ASTNode* node = new ASTNode(ASTType::If);
        node->children.push_back(cond);
        node->children.push_back(parseStatement());
        if (current.type == TokenType::Else) {
            advance();
            node->children.push_back(parseStatement());
        }
        return node;
    }
    ASTNode* parseWhile() {
        expect(TokenType::While, "Expected 'while'");
        expect(TokenType::LParen, "Expected '('");
        ASTNode* cond = parseExpression();
        expect(TokenType::RParen, "Expected ')'");
        ASTNode* node = new ASTNode(ASTType::While);
        node->children.push_back(cond);
        node->children.push_back(parseStatement());
        return node;
    }
    ASTNode* parseExpression() { return parseComparisons(); }
    ASTNode* parseComparisons() {
        ASTNode* left = parseTerm();
        while (current.type == TokenType::Plus || current.type == TokenType::Minus || 
               current.type == TokenType::Less || current.type == TokenType::Greater) {
            std::string op = current.lexeme;
            advance();
            ASTNode* right = parseTerm();
            ASTNode* bin = new ASTNode(ASTType::Binary, op);
            bin->children.push_back(left);
            bin->children.push_back(right);
            left = bin;
        }
        return left;
    }
    ASTNode* parseTerm() {
        if (current.type == TokenType::Number) {
            ASTNode* node = new ASTNode(ASTType::Number, current.lexeme);
            advance();
            return node;
        }
        if (current.type == TokenType::Identifier) {
            ASTNode* node = new ASTNode(ASTType::Identifier, current.lexeme);
            advance();
            return node;
        }
        if (current.type == TokenType::LParen) {
            advance();
            ASTNode* node = parseExpression();
            expect(TokenType::RParen, "Expected ')'");
            return node;
        }
        throw std::runtime_error("Unexpected token: " + current.lexeme);
    }
};

// --- CFG Generator (Same logic, slightly adapted) ---
struct CFGBuilder {
    int count = 0;
    std::string out;
    int addNode(std::string label) {
        out += "  n" + std::to_string(count) + " [label=\"" + label + "\"];\n";
        return count++;
    }
    void addEdge(int from, int to) {
        if (from >= 0 && to >= 0)
            out += "  n" + std::to_string(from) + " -> n" + std::to_string(to) + ";\n";
    }
};

struct CFGRes { int entry; int exit; };
std::string nodeLabel(ASTNode* n) {
    if (n->type == ASTType::VarDecl) return "int " + n->value;
    if (n->type == ASTType::Assign) return n->value + " = ...";
    return "stmt";
}

CFGRes buildCFG(ASTNode* node, CFGBuilder& ctx);
CFGRes buildSeq(const std::vector<ASTNode*>& nodes, CFGBuilder& ctx) {
    if (nodes.empty()) { int n = ctx.addNode("noop"); return {n, n}; }
    CFGRes res = buildCFG(nodes[0], ctx);
    int prevExit = res.exit;
    for (size_t i = 1; i < nodes.size(); i++) {
        CFGRes next = buildCFG(nodes[i], ctx);
        ctx.addEdge(prevExit, next.entry);
        prevExit = next.exit;
    }
    return {res.entry, prevExit};
}

CFGRes buildCFG(ASTNode* n, CFGBuilder& ctx) {
    if (n->type == ASTType::Program || n->type == ASTType::Block) return buildSeq(n->children, ctx);
    if (n->type == ASTType::If) {
        int cond = ctx.addNode("if condition");
        CFGRes thenB = buildCFG(n->children[1], ctx);
        ctx.addEdge(cond, thenB.entry);
        int merge = ctx.addNode("merge");
        ctx.addEdge(thenB.exit, merge);
        if (n->children.size() > 2) { // Else
            CFGRes elseB = buildCFG(n->children[2], ctx);
            ctx.addEdge(cond, elseB.entry);
            ctx.addEdge(elseB.exit, merge);
        } else { ctx.addEdge(cond, merge); }
        return {cond, merge};
    }
    if (n->type == ASTType::While) {
        int cond = ctx.addNode("while condition");
        CFGRes body = buildCFG(n->children[1], ctx);
        ctx.addEdge(cond, body.entry);
        ctx.addEdge(body.exit, cond);
        int exit = ctx.addNode("exit loop");
        ctx.addEdge(cond, exit);
        return {cond, exit};
    }
    int id = ctx.addNode(nodeLabel(n));
    return {id, id};
}

int main() {
    std::ostringstream buf; buf << std::cin.rdbuf();
    try {
        Lexer lex(buf.str());
        Parser p(lex);
        ASTNode* root = p.parseProgram();
        CFGBuilder ctx;
        ctx.out = "digraph CFG {\n  node [shape=box];\n";
        buildCFG(root, ctx);
        ctx.out += "}\n";
        std::cout << ctx.out;
    } catch (std::exception& e) { std::cerr << "Error: " << e.what() << "\n"; }
}