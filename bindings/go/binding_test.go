package tree_sitter_eighth_test

import (
	"testing"

	tree_sitter "github.com/tree-sitter/go-tree-sitter"
	tree_sitter_eighth "github.com/exercism/tree-sitter-8th/bindings/go"
)

func TestCanLoadGrammar(t *testing.T) {
	language := tree_sitter.NewLanguage(tree_sitter_eighth.Language())
	if language == nil {
		t.Errorf("Error loading 8th grammar")
	}
}
