#include <assert.h>
#include <cstdio>
#include <cstdlib>
#include <functional>
#include <iostream>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string>
#include <vector>

// General syntax
//<opcode>{<cond>}{S} <Rd>, <Rn>, <shifter_operand>

struct LexerState {
  FILE *program;
  char current_char = 0x00;

  char next_char() { return fgetc(this->program); }
};

namespace Lexer {
LexerState *init(FILE *program) {

  LexerState *lex_state = (LexerState *)malloc(sizeof(LexerState));

  lex_state->program = program;
  lex_state->current_char = lex_state->next_char();

  return lex_state;
}

using NextCharCallback = std::function<char()>;

// skip tabs and spaces
char skip_spaces(NextCharCallback next_char) {
  char ch;
  do {
    ch = next_char();
  } while (ch == ' ' || ch == 0x09);
  return ch;
}

void skip_comment(NextCharCallback next_char) {
  while (next_char() != '\n') {
  }
}

std::string scan_ident(char init_char, NextCharCallback next_char) {
  char ch = init_char;
  std::string ident = "";

  while ((65 <= ch && ch <= 90) || (97 <= ch && ch <= 122) || ch == '_' ||
         (48 <= ch && ch <= 57)) {
    ident.push_back(ch);
    ch = next_char();
  }

  return ident;
}

std::string next_token(LexerState *state) {

  char ch = state->current_char;

  auto wrap_next_char = [&state]() {
    char ch = state->next_char();
    state->current_char = ch;
    return ch;
  };

  // first char a-z or A-B or _
  if ((65 <= ch && ch <= 90) || (97 <= ch && ch <= 122) || ch == '_') {
    return scan_ident(ch, wrap_next_char);

    // space or tab
  } else if (ch == ' ' || ch == 0x09) {
    skip_spaces(wrap_next_char);
    return next_token(state);
  } else {
    switch (ch) {
    case ':':
    case ',':
    case '\n':
      wrap_next_char();
      return {ch};
    case ';':
      skip_comment(wrap_next_char);
      return ";";
    default:
      return "NULL";
    }
  }
}

} // namespace Lexer

int main(int arg_count, char **args) {

  char *program_file_path = args[1];

  FILE *ftxt = fopen(program_file_path, "r");

  if (ftxt == NULL) {
    std::cout << "Unable to access file at path: " << program_file_path << std::endl;
    assert(0);
  }

  LexerState *lex_state = Lexer::init(ftxt);

  auto wrap_next_token = [&lex_state]() {
    return Lexer::next_token(lex_state);
  };

  std::vector<std::string> test_cases = {
      "label", ":",   "add", "r1", ",",  "r2", ",",  "r3", ";",
      "\n",    "add", "r1",  ",",  "r2", ",",  "r3", ";",  "\n",
      "add",   "r1",  ",",   "r2", ",",  "r3", "\n", ";",  "\n",
      "label", ":",   "add", "r1", ",",  "r2", ";",  "\n"};

  for (std::string t_case : test_cases) {
    std::string token = wrap_next_token();

    if (t_case != token) {
      std::string err_msg = "Expected this: ";
      err_msg.append("\"");
      err_msg.append(t_case);
      err_msg.append("\"");
      err_msg.append("\n");
      err_msg.append("But instead got this: ");
      err_msg.append("\"");
      err_msg.append(token);
      err_msg.append("\"");
      err_msg.append("\n");
      err_msg.append("\n");
      perror(err_msg.c_str());
    }
  }

  return 0;
}
