// swift-tools-version: 6.1
// The swift-tools-version declares the minimum version of Swift required to build this package.

import PackageDescription

// Set by scripts/qfield.sh: "local" uses the gitignored Framework/, "upload" switches to the published release.
let useLocalFramework = false
let qfieldEmbedded: Target = useLocalFramework
    ? .binaryTarget(name: "QFieldEmbedded", path: "Framework/QFieldEmbedded.xcframework")
    : .binaryTarget(
        name: "QFieldEmbedded",
        url: "https://github.com/K3V-Solutions/QField-Swift-Package/releases/download/0.0.9/QFieldEmbedded.xcframework.zip",
        checksum: "c21c80b6efa68afe91cf4ea4654ee663fa590fb32ab46ce379734e25bb0e58cf"
    )

let package = Package(
    name: "QField",
    platforms: [
        .iOS(.v14)
    ],
    products: [
        // Products define the executables and libraries a package produces, making them visible to other packages.
        .library(
            name: "QField",
            targets: ["QField"]),
    ],
    targets: [
        // Targets are the basic building blocks of a package, defining a module or a test suite.
        // Targets can depend on other targets in this package and products from dependencies.
        qfieldEmbedded,
        .target(
            name: "QField",
            dependencies: [
                .target(name: "QFieldEmbedded")
            ],
            path: "Sources/QFieldMap",
            publicHeadersPath: ".",
			linkerSettings: [
				.linkedFramework("Foundation")
			]
        ),
    ]
)
