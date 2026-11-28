#include "tree_sitter/parser.h"

#include <stdbool.h>
#include <string.h>

// The order matches `externals` in grammar.js.
enum TokenType {
  WORD,
  IDENTIFIER,
  NUMBER,
  CHARACTER,
  REGEX,
  COMMENT,
  TICK,
  COLON,
  SEMICOLON,
  SEMICOLON_COLON,
  IF,
  NOT_IF,
  G_IF,
  G_NOT_IF,
  ELSE,
  G_ELSE,
  THEN,
  SEMICOLON_THEN,
  G_THEN,
  REPEAT,
  AGAIN,
  WHILE,
  WHILE_NOT,
  UNTIL,
  UNTIL_NOT,
  OPEN_PAREN,
  G_OPEN_PAREN,
  CLOSE_PAREN,
  G_CLOSE_PAREN,
  CONSTANT,
  VAR,
  VAR_COMMA,
  NEEDS,
  TRUE,
  FALSE,
  NULL_,
};

typedef struct {
  const char *text;
  enum TokenType symbol;
} Keyword;

static const Keyword KEYWORDS[] = {
    {"'", TICK},
    {":", COLON},
    {";", SEMICOLON},
    {";:", SEMICOLON_COLON},
    {"if", IF},
    {"!if", NOT_IF},
    {"G:if", G_IF},
    {"G:!if", G_NOT_IF},
    {"else", ELSE},
    {"G:else", G_ELSE},
    {"then", THEN},
    {";then", SEMICOLON_THEN},
    {"G:then", G_THEN},
    {"repeat", REPEAT},
    {"again", AGAIN},
    {"while", WHILE},
    {"while!", WHILE_NOT},
    {"until", UNTIL},
    {"until!", UNTIL_NOT},
    {"(", OPEN_PAREN},
    {"G:(", G_OPEN_PAREN},
    {")", CLOSE_PAREN},
    {"G:)", G_CLOSE_PAREN},
    {"constant", CONSTANT},
    {"var", VAR},
    {"var,", VAR_COMMA},
    {"needs", NEEDS},
    {"true", TRUE},
    {"false", FALSE},
    {"null", NULL_},
};

#define MAX_TEXT 32

void *tree_sitter_eighth_external_scanner_create(void) { return NULL; }

void tree_sitter_eighth_external_scanner_destroy(void *payload) {}

unsigned tree_sitter_eighth_external_scanner_serialize(void *payload, char *buffer) { return 0; }

void tree_sitter_eighth_external_scanner_deserialize(void *payload, const char *buffer, unsigned length) {}

static bool is_space(int32_t c) {
  return c == ' ' || c == '\t' || c == '\n' || c == '\r' || c == '\f' || c == '\v';
}

static bool at_end(TSLexer *lexer) { return lexer->eof(lexer) || is_space(lexer->lookahead); }

static void advance(TSLexer *lexer) { lexer->advance(lexer, false); }

static bool finish(TSLexer *lexer, enum TokenType symbol) {
  lexer->mark_end(lexer);
  lexer->result_symbol = symbol;
  return true;
}

static bool line_comment(TSLexer *lexer) {
  while (!lexer->eof(lexer) && lexer->lookahead != '\n') advance(lexer);
  return finish(lexer, COMMENT);
}

// `(*` has been read. The comment runs to the next `*)`.
static bool block_comment(TSLexer *lexer) {
  while (!lexer->eof(lexer)) {
    if (lexer->lookahead == '*') {
      advance(lexer);
      if (lexer->lookahead == ')') {
        advance(lexer);
        return finish(lexer, COMMENT);
      }
    } else {
      advance(lexer);
    }
  }
  return false;
}

static bool is_digit(char c) { return c >= '0' && c <= '9'; }

static bool is_hex(char c) {
  return is_digit(c) || (c >= 'a' && c <= 'f') || (c >= 'A' && c <= 'F');
}

// Numbers look like `42`, `-1`, `0.25`, `1e9`, `0xff`, `$ff`, or `1k`, `1g`
// and `1t` (thousand, giga and tera).
static bool is_number(const char *s, unsigned len) {
  unsigned i = 0;
  if (len == 0) return false;
  if (s[0] == '$') {
    if (len == 1) return false;
    for (i = 1; i < len; i++) {
      if (!is_hex(s[i])) return false;
    }
    return true;
  }
  if (s[i] == '-' || s[i] == '+') i++;
  if (i + 2 < len && s[i] == '0' && (s[i + 1] == 'x' || s[i + 1] == 'X')) {
    for (i += 2; i < len; i++) {
      if (!is_hex(s[i])) return false;
    }
    return true;
  }
  unsigned digits = 0;
  while (i < len && is_digit(s[i])) {
    i++;
    digits++;
  }
  if (i < len && s[i] == '.') {
    i++;
    while (i < len && is_digit(s[i])) {
      i++;
      digits++;
    }
  }
  if (digits == 0) return false;
  if (i < len && (s[i] == 'e' || s[i] == 'E')) {
    unsigned j = i + 1;
    if (j < len && (s[j] == '-' || s[j] == '+')) j++;
    if (j < len && is_digit(s[j])) {
      i = j;
      while (i < len && is_digit(s[i])) i++;
    }
  }
  if (i < len && strchr("kKmMgGtTpP", s[i]) != NULL) i++;
  return i == len;
}

// A word that starts with `/` is a regex literal, such as
// `/[^[:alpha:] ]+/`, if a later `/` ends it, followed by whitespace. The
// regex can hold spaces inside a bracket expression. `/` on its own is
// the division word, and `/2up` is a word, because nothing closes it.
static bool slash_word(TSLexer *lexer, const bool *valid_symbols) {
  advance(lexer);
  if (at_end(lexer)) return finish(lexer, WORD);

  bool marked = false;
  bool in_bracket = false;
  while (!lexer->eof(lexer) && lexer->lookahead != '\n') {
    int32_t c = lexer->lookahead;
    if (is_space(c)) {
      if (!marked) {
        lexer->mark_end(lexer);
        marked = true;
      }
      if (!in_bracket) break;
      advance(lexer);
    } else if (c == '\\') {
      advance(lexer);
      if (lexer->eof(lexer) || lexer->lookahead == '\n') break;
      advance(lexer);
    } else if (in_bracket) {
      advance(lexer);
      if (c == ']') {
        in_bracket = false;
      } else if (c == '[' && lexer->lookahead == ':') {
        while (!lexer->eof(lexer) && lexer->lookahead != '\n' && lexer->lookahead != ']') advance(lexer);
        if (lexer->lookahead == ']') advance(lexer);
      }
    } else if (c == '[') {
      in_bracket = true;
      advance(lexer);
      if (lexer->lookahead == '^') advance(lexer);
      if (lexer->lookahead == ']') advance(lexer);
    } else if (c == '/') {
      advance(lexer);
      if (at_end(lexer) && valid_symbols[REGEX]) return finish(lexer, REGEX);
    } else {
      advance(lexer);
    }
  }

  if (!marked) lexer->mark_end(lexer);
  lexer->result_symbol = WORD;
  return true;
}

// Inside a JSON literal, tokens aren't separated by whitespace, so the
// internal lexer reads them. Only comments are read here.
static bool json_comment(TSLexer *lexer) {
  switch (lexer->lookahead) {
    case '\\':
      advance(lexer);
      return at_end(lexer) ? line_comment(lexer) : false;
    case '-':
      advance(lexer);
      if (lexer->lookahead != '-') return false;
      advance(lexer);
      return at_end(lexer) ? line_comment(lexer) : false;
    case '(':
      advance(lexer);
      if (lexer->lookahead != '*') return false;
      advance(lexer);
      return at_end(lexer) ? block_comment(lexer) : false;
    default:
      return false;
  }
}

bool tree_sitter_eighth_external_scanner_scan(void *payload, TSLexer *lexer, const bool *valid_symbols) {
  while (is_space(lexer->lookahead)) lexer->advance(lexer, true);
  if (lexer->eof(lexer)) return false;

  if (!valid_symbols[WORD] && !valid_symbols[IDENTIFIER]) {
    return valid_symbols[COMMENT] ? json_comment(lexer) : false;
  }

  // Strings and JSON literals belong to the internal lexer.
  int32_t first = lexer->lookahead;
  if (first == '"' || first == '[' || first == '{') return false;

  // In a name position, such as after `:` or `constant`, any word is a name.
  bool name = !valid_symbols[WORD];

  if (first == '/' && !name) return slash_word(lexer, valid_symbols);

  char text[MAX_TEXT + 1];
  unsigned len = 0;
  while (!at_end(lexer)) {
    if (len < MAX_TEXT) text[len] = (char)lexer->lookahead;
    len++;
    advance(lexer);
  }
  bool fits = len <= MAX_TEXT;
  text[fits ? len : MAX_TEXT] = '\0';

  if (fits && valid_symbols[COMMENT]) {
    if (strcmp(text, "\\") == 0 || strcmp(text, "--") == 0 || strcmp(text, "SED:") == 0) {
      return line_comment(lexer);
    }
    if (strcmp(text, "(*") == 0) return block_comment(lexer);
  }

  if (name) return finish(lexer, IDENTIFIER);

  if (len == 2 && text[0] == '\'' && valid_symbols[CHARACTER]) return finish(lexer, CHARACTER);

  if (fits) {
    for (unsigned i = 0; i < sizeof(KEYWORDS) / sizeof(KEYWORDS[0]); i++) {
      if (strcmp(text, KEYWORDS[i].text) == 0) {
        if (valid_symbols[KEYWORDS[i].symbol]) return finish(lexer, KEYWORDS[i].symbol);
        break;
      }
    }
    if (valid_symbols[NUMBER] && is_number(text, len)) return finish(lexer, NUMBER);
  }

  return finish(lexer, WORD);
}
