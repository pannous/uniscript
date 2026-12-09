- TODO: 151 hieroglyphs have no description in Wikipedia's list (e.g. Aa28…Aa32); only their Gardiner numbers name them.
- TODO: `swift test` with the swiftly toolchain first on PATH fails (`unknown argument: '-target-arch-variant'` against the Xcode SDK); `xcrun swift test` works.
- TODO: Sublime plugin: typing the closer `<:/greek>` could convert the whole block on that line; for now blocks need the command.
- TODO: intellij/ plugin: no Settings page (colors, folding on/off); unknown `\:name` is an error in every file, also LaTeX's `\:` spacing command in .tex files.
- TODO: combinations Unicode lacks (`<:double bold A>`, `<:bold italic 7>`) stay in the inner style with a warning; the Uniscript fonts could render them with a style control instead.
- ports (wasm, C, Python) do not cover index building from data/entities/*.wasp (index::build, Entities::parse); only TypeScript rebuilds the idx
- every reference change needs a manual re-port: run the differential tests (js, python/native, c/native) after src/ changes
- DONE deploy docs/demo.html (needs fonts/ and built wasm/pkg next to docs/) (pannous.com/uniscript/rust/); TODO publish js to npm and python packages to PyPI
- 2026-10-03: harden and optimize the published libraries (fuzzing, Linux/Windows builds, CI wheel matrix, re-port drift checks); reminder set in Reminders
- The live pages at pannous.com/uniscript/ are deployed from working trees (docs/make_demo.sh deploy, warp's web/uniscript/build.sh deploy), so they can carry another session's uncommitted changes; without rsync --delete, files removed from a build stay on the server.
- Packages ready, not yet uploaded (no credentials on this machine): crates.io uniscript, PyPI uniscript-py + uniscript-rs, npm @pannous/uniscript + @pannous/uniscript-wasm; `scripts/publish.sh --publish` after npm login, cargo login and a PyPI token in ~/.pypirc
- uniscript-rs has no Windows wheel (maturin + cargo-xwin or CI); other platforms build from the sdist, which needs Rust. Linux wheels are cross-built with zig; only the x86_64 one was smoke-tested (on pannous.com, Python 3.12)
- uniscript-py and uniscript-rs both install the module `uniscript`: installing both makes pip overwrite one with the other silently
- js/ and wasm/ copy entities.idx over their symlink in prepack: an interrupted npm pack leaves a 3.6 MB regular file that git sees as a type change (restore with `ln -sf ../data/entities.idx entities.idx`)
- Swift: Linux build unverified (podman machine fails: vfkit exited with code 1); Bundle.module + Data(.alwaysMapped) should work on Linux Foundation, SPI will show it
- Swift: `swift` in PATH is swiftly 6.0.3 and cannot build against the current macOS SDK (Foundation module error); use `xcrun swift`
- C packaging: the Linux shared library has no soname/versioned name (libuniscript.so only), and the install is untested on Linux
- C packaging: c/native `make install` and c/ffi both name the library libuniscript: installing both would collide (c/ffi has no install target)
- TODO: IntelliJ plugin first upload to JetBrains Marketplace is manual (website); later versions via `PUBLISH_TOKEN=… ./gradlew publishPlugin`. No signing certificate yet.
- TODO: Sublime package depends on the `uniscript` CLI (cargo install): Package Control users without Rust cannot use it. Bundle python/native + entities.idx (loaded via sublime.load_binary_resource, no mmap in a zip) to make it self-contained.
- TODO: Sublime package not yet in Package Control's default channel: needs a release `sublime-0.1.0` with asset Uniscript.sublime-package and a PR to wbond/package_control_channel (entry in sublime/repository.json). Untested against Package Control itself until the release exists.
- TODO: IntelliJ build compiles against 2025.3 but declares since-build 243 (verifyPluginProjectConfiguration warns); verifyPlugin on IC-2024.3.6 says Compatible.
- chunked index: the C, Python and Swift ports have no chunked reader (only Rust/wasm and TypeScript); not needed off the web
- chunked index: a text with many distinct short names (`alpha`, `beta`, …) fetches one 4 KB chunk per name (spread by hash); a names→block directory would need per-key data, so it isn't done
- chunked index: fetch rounds are sequential (2–3 per ensure); HTTP/2 on the server would cut the latency of the 6-parallel limit
- chunked index: manifest.usxc is fetched without cache busting; a stale cached manifest with new chunks would mix builds (`?v=` only protects the chunks). Serve it with Cache-Control: no-cache or name the chunk directory by version
- chunked index: the manifest is now 36 KB (the filter of absent names is 20 KB, incompressible); a smaller filter (8 bits per name, 2 % false positives) or leaving out the hieroglyph groups would cut 5–8 KB
- chunked index: init makes two requests one after the other (manifest, then the common chunk); a common.idx next to the manifest could come in parallel
- The deployed demo requests ../fonts/UniscriptSans-Regular.ttf, NewGardinerOmni2d4.ttf and UniscriptCJK-Regular.otf (404, 0 bytes): the local-font fallbacks of docs/demo.html, needed for docs/make_demo.sh screenshots, do not exist on the server.
- pannous.com/uniscript/ (the wasp page) still downloads the whole 1.2 MB entities.idx on every load; the chunked index of the Rust demo (54 chunks, ~100 KB) is not ported to the wasp page.
- Stale whole fonts stay on the server (no rsync --delete): /var/www/pannous/uniscript/fonts/UniscriptCJK-Regular.woff2 and NewGardinerOmni2d4.woff2 are no longer referenced.
- Anatolian hieroglyphs: NamesList gives no reading for 246 of the 583 signs (only their Laroche numbers name them), and uncertain readings (`?`, `-x`) are skipped.
- Other hieroglyphic scripts could join `hieroglyph: "egyptian anatolian"`: Meroitic hieroglyphs (letter names), Egyptian Extended-A once it has Gardiner/Unikemet numbers.
- TODO: release 1.0.0 is on crates.io, PyPI (uniscript-py, uniscript-rs), GitHub (v1.0.0 with the C tarball and the IntelliJ zip, sublime-1.0.0), Homebrew (pannous/homebrew-tap) and pending at the Swift Package Index (SwiftPackageIndex/PackageList#15450). Still open: npm (@pannous/uniscript, @pannous/uniscript-wasm) needs the user's 2FA per publish: `npm publish probes/publish/dist/pannous-uniscript{,-wasm}-1.0.0.tgz --access public`; the first JetBrains Marketplace upload by hand; the Package Control PR (line above).
- warp: returning a `const` from a function makes the analyzer type the function as text (`const no_value = -1 … return no_value` → "f needs an Int for parameter v"); `{ return -1 }` parses as `return - 1` ("undefined variable: return"); `if c {⏎ call()⏎ return x⏎ }` misparses (probes/codepoints workarounds in uniscript.wasp: `return (-1)`, `unsupported(…) + written`).
- warp: `/` of integers that do not divide gives a float, which later fails as a byte_slice index ("index out of range") instead of a type error.


Open problems:

warp has four bugs I had to work around in uniscript.wasp, recorded in TODO.md:
returning a constant breaks type inference;
return -1 parses as return - 1;
a multi-line if block misparses;
/ on integers that don't divide gives a float.
- TODO: Maven Central: com.pannous:uniscript-kotlin (kotlin/) is built, signed (checked with a throwaway key) and smoke-tested from a local repository, not uploaded. Needs: the namespace com.pannous verified on central.sonatype.com (DNS TXT on pannous.com), a Central Portal user token as mavenCentralUsername/mavenCentralPassword and the GPG key (0DA96849CA330895 is passphrase-protected) as signingInMemoryKey/signingInMemoryKeyPassword in ~/.gradle/gradle.properties, the public key on keys.openpgp.org; then `scripts/publish.sh --publish` and *Publish* the deployment on central.sonatype.com.

- warp: `while i < 3 and not f(i, 5) { … }` misparses ("f needs a value for parameter b"); outside a while condition it works (probes/group_clashes/warp_not_call.wasp). uniscript.wasp writes `(f(a, b) == false)`.
- C#: NuGet package Uniscript not yet pushed: needs a nuget.org API key in NUGET_API_KEY for `scripts/publish.sh --publish`. win-x64, linux-arm64 and osx-x64 natives are built and packed but never loaded by .NET at runtime here (no Windows, no x64 .NET); a CI matrix (GitHub Actions windows-latest, ubuntu-24.04-arm) running csharp/tests would close that.
- C#: no netstandard2.0 / .NET Framework / Unity target (LibraryImport needs .NET 7+; see notes/csharp.md).
- TODO: Maven Central: com.pannous:uniscript (java/, the Rust core over FFM) is built, signed (checked with a throwaway key) and smoke-tested from a local repository, not uploaded. Same blockers as uniscript-kotlin: com.pannous namespace verification, Central Portal token, GPG key passphrase in ~/.gradle/gradle.properties.
- Java: the jar's linux-arm64 and win-x64 natives were never loaded by a JVM here (docker daemon down, `podman machine start` fails: vfkit exit 1; no Windows host); osx-arm64, osx-x64 (Rosetta) and linux-x64 (pannous.com) were. A CI matrix running `cd java && ./gradlew test` on windows-latest and ubuntu-24.04-arm would close that.
- TODO: C/C++ release: the v1.0.0 asset uniscript-c-1.0.0.tar.gz predates c/CMakeLists.txt, so the CMake-based Conan recipe and vcpkg port fail against it. Needs a new release tarball (a new version, or a re-cut v1.0.0 asset, which changes the Homebrew sha too), then its sha256/sha512 in conandata.yml and portfile.cmake (notes/c-packaging.md).
- TODO: C/C++ upstream: PRs to conan-io/conan-center-index (packaging/conan/recipes/uniscript) and microsoft/vcpkg (prepared on branch uniscript-port in probes/uniscript-cpp/vcpkg) not opened; wait for the release above and the go.
- C/C++: no MSVC build: c/native/src/index.c embeds entities.idx with `.incbin` in top-level asm. A generated C array (or C23 `#embed`) under `_MSC_VER` would open Windows for Conan/vcpkg (ConanCenter and vcpkg CI build MSVC; both now mark it unsupported).
- C/C++: no private Conan remote to upload to (only conancenter is configured); `conan upload` needs an Artifactory/conan_server the user hosts, else ConanCenter by PR.
- C/C++: Linux aarch64 and MinGW builds of c/CMakeLists.txt untested (Linux x86_64 gcc 13 passes on pannous.com).
- TODO: open the microsoft/vcpkg PR for the uniscript port once the project is 6 months old (2027-03-30); branch uniscript-port in probes/uniscript-cpp/vcpkg, notes/c-packaging.md.
- Debian: the apt signing key (EF86F972…, GNUPGHOME /root/.gnupg-uniscript-apt on pannous.com, no passphrase, no expiry) exists only on the server: back it up somewhere offline (notes/packaging-debian.md).
- Debian: publish.sh builds the .debs from HEAD (packaged crate, `make dist`); for 1.0.0 they came from the released crate and C tarball with HEAD's c/cmake via `probes/uniscript-packages/run_deb_step.sh --release --publish`. At the next version both are the same thing.
- Debian: lintian info tags left: .comment sections, no _FORTIFY_SOURCE (zig), no symbols file for libuniscript1 (shlibs only). The packages are tested on Ubuntu 24.04 (amd64 on pannous.com, arm64 in Apple's container); older glibc targets (2.17 claimed) untested.
- Homebrew: machines that installed the one-day-old pannous/tap/libuniscript must `brew uninstall libuniscript` before uniscript 1.0.0_1 links (same lib/ files); no automatic migration.

From CHANGES.md (changes that need to be propagated through all implementations), merged 2026-10-01:
- TODO DYM "did you mean" mechanism: `uniscript: no greek form of c at byte 26, did you mean <:greek chi> or <:greek kappa> or <:greek zeta>?` (also for unknown names); in every implementation.
- TODO html mode?? Partially implemented: `--html` renders meta information (fonts, colors, angles) as spans, but styles stay Unicode (`<:bold a>` ⩵ 𝐚 rather than `<b>a</b>`). Which features can be done in HTML and which can't? Do we really want that?

Uniscript Hanzi (notes/hanzi.md), 2026-10-01:
- TODO Firefox: an IDS right after Latin text is not composed (the IDC joins the Latin run); `--html` could wrap IDS in `<span lang="zh">`.
- TODO Uniscript Hanzi is 36 MB of unsubroutinized CFF: subroutinize (cffsubr) and slice before serving it on the web page.
- TODO Uniscript Hanzi: parts keep their standalone form (no 木→dot-ending left form, 火→灬); no interlocking (介 under 田).
- `<:eg>` alone now opens the Egyptian block instead of the HTML entity ⪚ (blocks shadow names of the same word)
- Omni4 (finer stacking) breaks in HarfBuzz after 3 consecutive stacked groups (Chrome/Firefox, the web demo) and puts small groups 0.045 em above the descender (probes/egyptian_baseline_test.py fails test_stacked_group_composes_on_the_descender_too); CoreText is fine. Way out: our own Omni built with hieropy (smaller sep, finer scales), or back to 2d4 via OMNI_URL
- suffix names : `<:SANS-SERIF DIGIT NINE>` for MATHEMATICAL SANS-SERIF DIGIT NINE is unknown and not even unique (DINGBAT CIRCLED SANS-SERIF DIGIT NINE …); unique word-suffix aliases of the Unicode names would add ~42.7k index entries (23.5k when only the first word is dropped)
- Sublime completion glue (uniscript.py: on_query_completions, popup after `<:`/`\:`, commit_completion hooks) is untested in a live Sublime; only uniscript_cli.completions is probed
- `~/.cargo/bin/uniscript` must be reinstalled (`cargo install --path .`) whenever the CLI gains commands the editor plugins use (`names`)
- swift: build and test with `xcrun swift test` (Xcode toolchain); the swiftly `swift` on PATH cannot build Foundation against the Xcode SDK
- local `.uniscript` entity files (`virus: 🦠`) are read by the Rust library and CLI only: the native ports (Swift, TypeScript, Python, C, Kotlin, wasp) and the editor plugins (VS Code, Sublime, IntelliJ completion) do not see them yet
- Inline tags warn : usage.md, README, sample.md and test.md still write inline tags (`<:alpha> <:fracture A>`, `<:color red 𓀀>`), so their examples print the new warnings; rewrite the inputs to explicit forms (`uniscript --explicit` per language string, minding each language's escaping)?
- IntelliJ and VS Code plugins: rebuild against the ports with explicit(), maybe offer "Make Tags Explicit" as a quick fix there too
- warp: a function with parameters cannot write a global (the assignment becomes a local); uniscript.wasp works around it with a U+FDD0 mark in unsupported() (notes/wasp.md, also: a variable named like a function parses as a call; a text const built from an expression breaks the module's types)
- warp repo tests/test_uniscript.rs expect the old reverse spelling (spells("α","<:alpha>")); they will break once warp's packages/uniscript copy is updated past ed75f9a: switch them to \:alpha
- wasp port has no shared cases.json runner (and no meta/TAG sequences)
- probes/egyptian_baseline_test.py fails test_stacked_group_composes_on_the_descender_too (bottom −0.125, expected −0.17 of Aegyptus): fix, then promote it with egyptian_private_use_test.py (which imports its constants) to tests/fonts/
- warp: `list += [x]` fails WASM validation (type mismatch i64 vs ref); `list = list + [x]` works (found by the wasp *readings port, notes/wasp.md)
- the case fallback leaks a capital into a bare name kept free for a block operand: before nicknames.wasp, \:bee was Deseret 𐐒 (Bee) although the small 𐐺 is \:deseret-bee because egyptian has the operand bee; the fallback should skip short names whose lowercase is taken
- DONE Phaistos Disc signs have only their long names (\:phaistos-disc-sign-bee 𐇱): the short-name rule covers cased letters only; consider \:phaistos-bee for non-letter signs of a script
- the Rust CLI ignores nicknames.wasp: `uniscript.wasm` types \:bee as Deseret 𐐒 and rejects \:wasp, while data/entities.idx (read by the wasp port and warp) has both → 🐝
- IntelliJ UniscriptPluginTest fails 2 of 5 (unrelated to completion): testTagsFoldToTheirUnicode expects `<:greek q>` to fold to `c` but Greek q has no form since 4c81493; testActionsConvertTheSelectionOrTheFile expects ToUniscript to write `<:alpha> <:fracture A> <:infinity>`, the converter writes `\:alpha` forms
- swiftly's Swift 6.0.3 cannot build against the current SDK; `xcrun swift test` (6.4) works: `swiftly install latest`
- DONE (status_message in the shared stub of test_sublime_quiet_completions.py) tests/sublime/test_sublime_names_reload.py: its sublime stub lacks status_message, so the test crashes instead of passing whenever the dev binary is older than data/entities.idx (stale_build warns); seen 2026-11-10
- DONE (warp 46080afc16) wasp port: every warp build (dev/bin/warp-builds, 2026-11-10) traps (out of bounds array access in code_point_at ← equal_texts ← offset_of_text ← unmarked) when a converted text holds an emoji, e.g. uniscript("\\U1F60D"): warp's text `!=` canonicalizes (NFC) byte slices that cut a character; 13 of tests/wasp/*.wasp and 3 warns.sh cases fail. /opt/cargo/release/warp (2026-10-28, picked first by run.sh) refuses to run without /opt/cargo/release/warp.wasm
- DONE (vscode test "an escaped short marker is no tag") VS Code plugin (vscode/src/tags.ts TAG, completion.ts TYPED_TAG) still reads `\\:name` as a tag: port the escaped short marker as in intellij/ UniscriptTags.kt (skip the `\\:` `\\U1F60D` match) and Sublime's `(?<!\\)`
- DONE (pytest 9.2 installed for python3 3.15: native 356, ffi 369 pass) python3 is 3.15 without pytest; python3.14's pytest crashes loading the broken phoenix plugin (pydantic_ai mcp): python tests run with `PYTEST_DISABLE_PLUGIN_AUTOLOAD=1 python3.14 -m pytest`, python/ffi with `PYTHON=python3.14` (build.sh and test.sh)
- warp: `warning("w") + "y"` gives "øy" (every build, 2026-11-10; warp card `warning`): unsupported() appends its mark to warning(...), so the text starts with "ø" and the mark logic misfires; 6 tests/wasp files (codepoints, groups, inner_groups, lenient, readings, strict_first_problem) still fail after the emoji fix (probes/warp_emoji/warn_plus.wasp)
- TODO: `\:double-struck-N` reads as the block `double` + `struck-N` (x𝕤𝕥𝕣𝕦𝕔𝕜ℕ), not double-struck N; `<:double-struck N/>` works
- TODO: reverse spells λ as `\:greek-l` (shortest name), not the well known `\:lambda`; same for ∃ `\:Exists`, ≠ `\:ne`
- TODO: LaTeX → Unicode (`uniscript --latex`) is in the Sublime plugin only; VS Code and IntelliJ could offer the same commands
- TODO: the Swift port has LaTeX → Unicode (Uniscript.fromLatex) but not latex_to_uniscript
