(comment) @comment

(string) @string
(regex) @string.regexp
(character) @character
(number) @number
[(true) (false)] @boolean
(null) @constant.builtin

(key) @property
(pair key: (string) @property)

(word_definition name: (identifier) @function)
(constant_definition name: (identifier) @constant)
(variable_definition name: (identifier) @variable)
(tick word: (word) @function)
(needs path: (word) @string.special.path)

(word) @function.call

[
  ":"
  ";"
  ";:"
] @punctuation.delimiter

[
  "if"
  "!if"
  "G:if"
  "G:!if"
  "else"
  "G:else"
  "then"
  ";then"
  "G:then"
] @keyword.conditional

[
  "repeat"
  "again"
  "while"
  "while!"
  "until"
  "until!"
] @keyword.repeat

[
  "constant"
  "var"
  "var,"
] @keyword

"needs" @keyword.import

"'" @operator

[
  "("
  ")"
  "G:("
  "G:)"
  "["
  "]"
  "{"
  "}"
] @punctuation.bracket
