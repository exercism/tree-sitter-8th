/**
 * @file Tree-sitter grammar for 8th, used by Exercism's representer
 * @author Exercism
 * @license MIT
 */

/// <reference types="tree-sitter-cli/dsl" />
// @ts-check

// 8th, like Forth, splits source code on whitespace. Any run of
// non-whitespace characters is a word, so `a:push`, `2drop`, `>r` and
// `+gigasecond` are all single words. The external scanner in
// src/scanner.c reads each of these runs and decides whether it is a
// keyword, a number, a character, a regex, a comment or a word. The
// internal lexer reads strings and the inside of JSON literals, where
// tokens such as `[1,2]` aren't separated by whitespace.
const KEYWORDS = [
  "'", ':', ';', ';:',
  'if', '!if', 'G:if', 'G:!if', 'else', 'G:else', 'then', ';then', 'G:then',
  'repeat', 'again', 'while', 'while!', 'until', 'until!',
  '(', 'G:(', ')', 'G:)',
  'constant', 'var', 'var,', 'needs',
  'true', 'false', 'null',
];

module.exports = grammar({
  name: 'eighth',

  extras: $ => [/\s/, $.comment],

  externals: $ => [
    $.word,
    $.identifier,
    $.number,
    $.character,
    $.regex,
    $.comment,
    ...KEYWORDS,
  ],

  rules: {
    source_file: $ => repeat(choice($.word_definition, $._statement)),

    // `: name ... ;`. In 8th, `;:` ends one definition and starts the next,
    // so a definition followed by `;:` has no `;` of its own.
    word_definition: $ => prec.right(seq(
      choice(':', ';:'),
      field('name', $.identifier),
      repeat($._statement),
      optional(';'),
    )),

    _statement: $ => choice(
      $.if_statement,
      $.loop_statement,
      $.quotation,
      $.tick,
      $.constant_definition,
      $.variable_definition,
      $.needs,
      $._literal,
      $.word,
    ),

    // `if ... else ... then`. `;then` exits the word and closes the `if`.
    // The `G:` forms name the same words in the global namespace.
    if_statement: $ => seq(
      field('keyword', choice('if', '!if', 'G:if', 'G:!if')),
      field('consequence', optional($.block)),
      optional(seq(
        choice('else', 'G:else'),
        field('alternative', optional($.block)),
      )),
      choice('then', ';then', 'G:then'),
    ),

    // `repeat ... again`, `repeat ... while` and `repeat ... while!`.
    // `break` and `;;` are ordinary words inside the loop.
    loop_statement: $ => seq(
      'repeat',
      field('body', optional($.block)),
      choice('again', 'while', 'while!', 'until', 'until!'),
    ),

    block: $ => repeat1($._statement),

    // An anonymous word, pushed onto the stack: `( n:1+ ) a:map`.
    quotation: $ => seq(
      choice('(', 'G:('),
      field('body', optional($.block)),
      choice(')', 'G:)'),
    ),

    // `' word` pushes the word itself onto the stack.
    tick: $ => seq("'", field('word', $.word)),

    // `46 constant period`
    constant_definition: $ => seq('constant', field('name', $.identifier)),

    // `var position`
    variable_definition: $ => seq(choice('var', 'var,'), field('name', $.identifier)),

    // `needs incs/string.8th`
    needs: $ => seq('needs', field('path', $.word)),

    _literal: $ => choice(
      $.number,
      $.string,
      $.character,
      $.regex,
      $.true,
      $.false,
      $.null,
      $.array,
      $.map,
    ),

    string: _ => token(/"([^"\\]|\\(.|\n))*"/),

    true: _ => 'true',
    false: _ => 'false',
    null: _ => 'null',

    // 8th reads `[` and `{` as JSON, with bare words allowed as keys.
    array: $ => seq('[', repeat(choice($._json_value, ',')), ']'),

    map: $ => seq('{', repeat(choice($.pair, ',')), '}'),

    pair: $ => seq(
      field('key', choice($.string, alias($._bare_key, $.key), alias($._json_number, $.number))),
      ':',
      field('value', $._json_value),
    ),

    _json_number: _ => /[-+]?(\d+(\.\d*)?|\.\d+)([eE][-+]?\d+)?/,

    _bare_key: _ => /[A-Za-z_$][A-Za-z0-9_$\-]*/,

    // Inside JSON, `' word` ends at a comma or a closing bracket:
    // `{ read: ' read, write: ' write }`.
    _json_tick: $ => seq("'", field('word', alias(/[^\s,\]}]+/, $.word))),

    _json_value: $ => choice(
      alias($._json_number, $.number),
      alias($._json_tick, $.tick),
      $.string,
      $.true,
      $.false,
      $.null,
      $.array,
      $.map,
    ),
  },
});
