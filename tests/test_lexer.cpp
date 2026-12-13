#include <iostream>
#include <string>
#include <fstream>
#include <unordered_map>
#include "lexer.hpp"
using namespace std;

const unordered_map<TokenType, string> token_names = {
    {ENDOF, "ENDOF"},
    {NEWLINE, "NEWLINE"},
    {NUMBER, "NUMBER"},
    {IDENT, "IDENT"},
    {STRING, "STRING"},
    {INPUT, "INPUT"},
    {LABEL, "LABEL"},
    {GOTO, "GOTO"},
    {PRINT, "PRINT"},
    {LET, "LET"},
    {IF, "IF"},
    {THEN, "THEN"},
    {ENDIF, "ENDIF"},
    {WHILE, "WHILE"},
    {REPEAT, "REPEAT"},
    {ENDWHILE, "ENDWHILE"},
    {EQ, "EQ"},
    {PLUS, "PLUS"},
    {MINUS, "MINUS"},
    {ASTERISK, "ASTERISK"},
    {SLASH, "SLASH"},
    {EQEQ, "EQEQ"},
    {NOTEQ, "NOTEQ"},
    {LT, "LT"},
    {LTEQ, "LTEQ"},
    {GT, "GT"},
    {GTEQ, "GTEQ"}
};

std::string read_file(const std::string& path) {
    std::ifstream file(path, std::ios::binary | std::ios::ate);
    if (!file) {
        throw runtime_error("Cannot open lexer fixture " + path);
    }

    streamsize size = file.tellg();
    if (size < 0 || !file.seekg(0, std::ios::beg)) {
        throw runtime_error("Cannot read lexer fixture " + path);
    }

    string content(size, '\0');
    if (!file.read(content.data(), size)) {
        throw runtime_error("Cannot read lexer fixture " + path);
    }
    return content;
}

void print_result(const vector<Token>& token_list){
    for (const Token& token: token_list){
        if (token.get_attribute() != ""){
            cout << token_names.at(token.get_type()) << "(" << token.get_attribute() << ")" << endl;
        }
        else{
            cout << token_names.at(token.get_type()) << endl;
        }
    }
}

void expect_types(const string& test, const vector<Token>& tokens, const vector<TokenType>& expected) {
    if (tokens.size() != expected.size()) {
        throw runtime_error(test + " returned an unexpected number of tokens");
    }
    for (size_t i = 0; i < expected.size(); ++i) {
        if (tokens[i].get_type() != expected[i]) {
            throw runtime_error(test + " expected " + token_names.at(expected[i])
                + " at token index " + to_string(i) + ", got " + token_names.at(tokens[i].get_type()));
        }
    }
}

void check_statement_boundaries() {
    const auto tokens = Lexer("\r\n# comment\r\nPRINT -2147483648 # trailing comment").tokenize();
    expect_types("Blank lines, comments, and EOF", tokens, {NEWLINE, NEWLINE, PRINT, MINUS, NUMBER, ENDOF});
    const auto print_location = tokens[2].get_location();
    if (print_location.line != 2 || print_location.column != 0 || tokens[4].get_attribute() != "2147483648") {
        throw runtime_error("Incorrect token location or integer magnitude");
    }

    expect_types("Final newline", Lexer("PRINT 1\n").tokenize(), {PRINT, NUMBER, NEWLINE, ENDOF});
    expect_types("Empty source", Lexer("").tokenize(), {ENDOF});
}

void check_lexical_error() {
    try {
        Lexer("PRINT 1\r\n  !").tokenize();
    } catch (const CompileError& error) {
        const auto location = error.location();
        if (location.line != 1 || location.column != 2 || string(error.what()) != "Expected '=' after '!'") {
            throw runtime_error("Incorrect lexical error location or message");
        }
        return;
    }
    throw runtime_error("Expected a lexical error for a lone '!'");
}

int main(){
    try {
        const auto tokens = Lexer(read_file("../examples/lexer_test.cute")).tokenize();
        expect_types("Lexer fixture", tokens, {
            LET, IDENT, EQ, NUMBER, PLUS, NUMBER, ASTERISK, NUMBER, NEWLINE,
            LET, IDENT, EQ, NUMBER, PLUS, NUMBER, MINUS, NUMBER, NEWLINE,
            LET, IDENT, EQ, IDENT, SLASH, IDENT, NEWLINE,
            PRINT, IDENT, ENDOF
        });
        check_statement_boundaries();
        check_lexical_error();
        print_result(tokens);
    } catch (const CompileError& error) {
        const auto location = error.location();
        cerr << location.line + 1 << ':' << location.column + 1 << ": " << error.what() << '\n';
        return 1;
    } catch (const exception& error) {
        cerr << error.what() << '\n';
        return 1;
    }
}
