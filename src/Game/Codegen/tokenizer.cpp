
#ifndef TOKENIZER_
#define TOKENIZER_
#include <string>
#endif

enum TOKEN_TYPE {
    Identifier, // EXPORT, static, void, function_name
    Number,
    LParen,
    RParen,
    LBrace,
    RBrace,
    Comma,
    Semicolon,
    Asterisk,
    EndOfFile,
    Unknown,
};

struct token {
    TOKEN_TYPE type;
    std::string text;
    int line;
    int col;
};

struct tokenizer {
    const std::string &src;
    size_t pos = 0;
    int line = 1;
    int col = 1;

    tokenizer(const std::string &s) : src(s)
    {
    }

    char peek() const
    {
        char c = pos < src.size() ? src[pos] : '\0';
        return c;
    }

    char get()
    {
        char c = peek();
        if(c == '\n') {
            line++;
            col = 1;
        } else {
            col++;
        }
        pos++;
        return c;
    }

    void eat_whitespace()
    {
        while(isspace(peek()))
            get();
    }

    void eat_comment()
    {
        if(peek() == '/' && pos + 1 < src.size()) {
            if(src[pos + 1] == '/') {
                while(peek() != '\n' && peek() != '\0')
                    get();
            } else if(src[pos + 1] == '*') {
                get();
                get();
                while(pos + 1 < src.size() && !(peek() == '*' && src[pos + 1] == '/')) {
                    get();
                }
                get();
                get();
            }
        }
    }

    token next()
    {
        eat_whitespace();

        // Comments
        while(peek() == '/' && (src[pos + 1] == '/' || src[pos + 1] == '*')) {
            eat_comment();
            eat_whitespace();
        }

        token tok;
        tok.line = line;
        tok.col = col;

        char c = peek();
        if(c == '\0') {
            // Should maybe contain internal state like `bool parsing` and set to false here.
            tok.type = TOKEN_TYPE::EndOfFile;
            return tok;
        }

        // Identifiers
        if(isalpha(c) || c == '_') {
            std::string text;
            while(isalnum(peek()) || peek() == '_')
                text += get();

            tok.type = TOKEN_TYPE::Identifier;
            tok.text = text;
            return tok;
        }

        // Numbers
        if(isdigit(c)) {
            std::string text;
            while(isdigit(peek()))
                text += get();

            tok.type = TOKEN_TYPE::Number;
            tok.text = text;
            return tok;
        }

        // Special chars
        switch(c) {
        case '(':
            tok.type = TOKEN_TYPE::LParen;
            get();
            return tok;
        case ')':
            tok.type = TOKEN_TYPE::RParen;
            get();
            return tok;
        case '{':
            tok.type = TOKEN_TYPE::LBrace;
            get();
            return tok;
        case '}':
            tok.type = TOKEN_TYPE::RBrace;
            get();
            return tok;
        case '*':
            tok.type = TOKEN_TYPE::Asterisk;
            get();
            return tok;
        case ',':
            tok.type = TOKEN_TYPE::Comma;
            get();
            return tok;
        case ';':
            tok.type = TOKEN_TYPE::Semicolon;
            get();
            return tok;
        }

        // Other token
        tok.type = TOKEN_TYPE::Unknown;
        tok.text = std::string(1, get());
        return tok;
    }
};
