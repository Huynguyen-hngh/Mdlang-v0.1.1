#include "lexer.h"
#include <cctype>
#include <string_view>
#include <cstdint>

// Hashing O(1) tai Compile-time
constexpr uint64_t fnv1a_hash(std::string_view str) {
    uint64_t hash = 14695981039346656037ULL;
    for (char c : str) {
        hash ^= static_cast<uint64_t>(c);
        hash *= 1099511628211ULL;
    }
    return hash;
}

Lexer::Lexer(std::string s) : src(std::move(s)), pos(0) {}

char Lexer::peek() { return (pos >= src.size()) ? '\0' : src[pos]; }
char Lexer::peekNext() { return (pos + 1 >= src.size()) ? '\0' : src[pos + 1]; }
char Lexer::advance() { return (pos >= src.size()) ? '\0' : src[pos++]; }

void Lexer::skipWhitespace() {
    while (pos < src.size() && isspace(peek())) advance();
}

Token Lexer::identifier() {
    std::string v;
    while (isalnum(peek()) || peek() == '_') v += advance();

    // Fast O(1) Hash Map for Keywords
    switch (fnv1a_hash(v)) {
        case fnv1a_hash("func"):     return {TokenType::KEYWORD_FUNC, v};
        case fnv1a_hash("if"):       return {TokenType::KEYWORD_IF, v};
        case fnv1a_hash("elif"):     return {TokenType::KEYWORD_ELIF, v};
        case fnv1a_hash("else"):     return {TokenType::KEYWORD_ELSE, v};
        case fnv1a_hash("while"):    return {TokenType::KEYWORD_WHILE, v};
        case fnv1a_hash("integer"):  return {TokenType::KEYWORD_INTEGER, v};
        case fnv1a_hash("float"):    return {TokenType::KEYWORD_FLOAT, v};
        case fnv1a_hash("string"):   return {TokenType::KEYWORD_STRING, v};
        case fnv1a_hash("println"):  return {TokenType::KEYWORD_PRINTLN, v};
        case fnv1a_hash("linedone"): return {TokenType::LINEDONE, v};
        case fnv1a_hash("input"):    return {TokenType::KEYWORD_INPUT, v};
        default:                     return {TokenType::IDENTIFIER, v};
    }
}

Token Lexer::number() {
    std::string v;
    while (isdigit(peek())) v += advance();
    if (peek() == '.' && isdigit(peekNext())) {
        v += advance();
        while (isdigit(peek())) v += advance();
        return {TokenType::FLOAT_LITERAL, v};
    }
    return {TokenType::NUMBER, v};
}

Token Lexer::string() {
    advance(); // skip "
    std::string v;
    while (peek() != '"' && peek() != '\0') {
        unsigned char c = peek();
        v += advance(); // Cho phep UTF-8 di qua tu do
    }
    advance(); // skip "
    return {TokenType::STRING, v};
}

std::vector<Token> Lexer::tokenize() {
    std::vector<Token> t;
    while (pos < src.size()) {
        skipWhitespace();
        char c = peek();
        if (c == '\0') break;

        if (isalpha(c)) t.push_back(identifier());
        else if (isdigit(c)) t.push_back(number());
        else if (c == '"') t.push_back(string());
        else if (c == '+') { advance(); t.push_back({TokenType::PLUS, "+"}); }
        else if (c == '-') { advance(); t.push_back({TokenType::MINUS, "-"}); }
        else if (c == '*') { advance(); t.push_back({TokenType::STAR, "*"}); }
        else if (c == '/') { advance(); t.push_back({TokenType::SLASH, "/"}); }
        else if (c == '=' && peekNext() == '=') {
            advance(); advance();
            t.push_back({TokenType::EQEQ, "=="});
        }
        else if (c == '=') { advance(); t.push_back({TokenType::EQUAL, "="}); }
        else if (c == '<' && peekNext() == '<') {
            advance(); advance();
            t.push_back({TokenType::SHIFT, "<<"});
        }
        else if (c == '(') { advance(); t.push_back({TokenType::LPAREN, "("}); }
        else if (c == ')') { advance(); t.push_back({TokenType::RPAREN, ")"}); }
        else if (c == '{') { advance(); t.push_back({TokenType::LBRACE, "{"}); }
        else if (c == '}') { advance(); t.push_back({TokenType::RBRACE, "}"}); }
        else if (c == ';') { advance(); t.push_back({TokenType::SEMICOLON, ";"}); }
        else if (c == ',') { advance(); t.push_back({TokenType::COMMA, ","}); }
        else advance();
    }
    t.push_back({TokenType::END_OF_FILE, ""});
    return t;
}