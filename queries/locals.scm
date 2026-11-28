(source_file) @local.scope
(quotation) @local.scope

(word_definition name: (identifier) @local.definition.function)
(constant_definition name: (identifier) @local.definition.constant)
(variable_definition name: (identifier) @local.definition.var)

(word) @local.reference
