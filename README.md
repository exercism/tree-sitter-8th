# tree-sitter-8th

This is a [tree-sitter](https://tree-sitter.github.io/) grammar for [8th](https://8th-dev.com/), a Forth-like language. Exercism's [representer](https://github.com/exercism/representer) uses it to parse solutions on the [8th track](https://exercism.org/tracks/8th). It covers the 8th taught on that track. The track names no 8th version, so the grammar follows the syntax used in the track's example solutions and the 8th manual.

The grammar's language name is `eighth`, because `8th` can't be an identifier.

## What it parses

8th splits code on whitespace, so any run of non-whitespace characters is one word (`a:push`, `2drop`, `>r`). The external scanner in `src/scanner.c` reads each run and decides what it is. The grammar gives structure to:

- word definitions (`: name ... ;`, and `;:` to start the next definition straight away)
- `if ... else ... then`, `!if` and `;then`, with their `G:` forms
- `repeat ... again`, `repeat ... while`, `while!`, `until` and `until!`
- quotations (`( ... )` and `G:( ... G:)`)
- `' word`, `constant name`, `var name` and `needs path`
- numbers (`1k`, `1t`, `0xff`), strings, characters (`'a`), regex literals (`/[a-z]+/`), `true`, `false` and `null`
- JSON arrays and maps, including bare keys and `' word` values
- comments (`\ ...`, `-- ...`, `(* ... *)`) and stack effect diagrams (`SED: n -- n`)

Every other word, such as `swap`, `loop` or `with:`, is a plain `word` node.

## What it doesn't parse yet

- Words that change how 8th reads the code that follows them, other than those listed above. For example, `with: n ... ;with` and `locals:` parse as plain words.
- A regex can contain spaces only inside a bracket expression, such as `/[^[:digit:] ]+/`.

## Building and testing

```sh
npx tree-sitter-cli@0.25.10 generate
npx tree-sitter-cli@0.25.10 test
```

The tests in `test/corpus/` use code from the 8th track's example solutions and hand-written snippets.
