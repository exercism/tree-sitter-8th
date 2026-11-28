// swift-tools-version:5.3

import Foundation
import PackageDescription

var sources = ["src/parser.c"]
if FileManager.default.fileExists(atPath: "src/scanner.c") {
    sources.append("src/scanner.c")
}

let package = Package(
    name: "TreeSitterEighth",
    products: [
        .library(name: "TreeSitterEighth", targets: ["TreeSitterEighth"]),
    ],
    dependencies: [
        .package(name: "SwiftTreeSitter", url: "https://github.com/tree-sitter/swift-tree-sitter", from: "0.9.0"),
    ],
    targets: [
        .target(
            name: "TreeSitterEighth",
            dependencies: [],
            path: ".",
            sources: sources,
            resources: [
                .copy("queries")
            ],
            publicHeadersPath: "bindings/swift",
            cSettings: [.headerSearchPath("src")]
        ),
        .testTarget(
            name: "TreeSitterEighthTests",
            dependencies: [
                "SwiftTreeSitter",
                "TreeSitterEighth",
            ],
            path: "bindings/swift/TreeSitterEighthTests"
        )
    ],
    cLanguageStandard: .c11
)
