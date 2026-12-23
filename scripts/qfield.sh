#!/bin/bash
# Prepares the newest QFieldEmbedded delivery: sets the bundle versions, creates the dSYMs.
#   scripts/qfield.sh local [debug]      install to Framework/ (default: release build)
#   scripts/qfield.sh upload [version]   publish as GitHub release (default: last tag + 1)
set -euo pipefail

cd "$(dirname "$0")/.."
DELIVERIES="$HOME/Documents/qfieldembedded"
XCFRAMEWORK=QFieldEmbedded.xcframework

die() { echo "Fehler: $*" >&2; exit 1; }
uuids() { dwarfdump --uuid "$1" | awk '{print $2, $3}' | sort; }

mode="${1:-}"
config=release
version=""
case "$mode" in
  local) [ -z "${2:-}" ] || [ "$2" = debug ] || die "Unbekannte Option: $2"; config="${2:-release}" ;;
  upload) version="${2:-}" ;;
  *) sed -n '2,4p' "$0"; exit 1 ;;
esac

if [ "$mode" = upload ]; then
  command -v gh >/dev/null || die "GitHub CLI fehlt: brew install gh && gh auth login"
  gh auth status >/dev/null || die "Nicht bei GitHub angemeldet: gh auth login"
  [ "$(git branch --show-current)" = main ] || die "Upload nur von main"
  # "local" may have flipped the switch in Package.swift; that alone must not block an upload.
  [ -z "$(git diff HEAD -I'^let useLocalFramework'; git ls-files -o --exclude-standard)" ] || die "Es gibt uncommittete Änderungen"
  git fetch -q --tags origin main
  git merge-base --is-ancestor origin/main HEAD || die "main ist hinter origin/main, erst pullen"
fi

last_tag="$(git tag --sort=-v:refname | sed -n 1p)"
version="${version:-${last_tag%.*}.$((${last_tag##*.} + 1))}"
[[ "$version" =~ ^[0-9]+\.[0-9]+\.[0-9]+$ ]] || die "Ungültige Version: $version"
[ -z "$(git tag -l "$version")" ] || die "Tag $version existiert schon"

# Folder names are inconsistent (2026-30-11), so sort by the date in the file name.
zip="$(for z in "$DELIVERIES"/*/qfieldembedded-ios-$config-*.zip; do echo "${z##*-} $z"; done | sort | tail -1 | cut -d' ' -f2-)"
[ -f "$zip" ] || die "Keine $config-ZIP unter $DELIVERIES gefunden"
build="${zip##*-}"; build="${build%.zip}"
[[ "$build" =~ ^[0-9]{8}$ ]] || die "Kein Datum im Dateinamen: $zip"
echo "$(basename "$zip") -> Version $version, Build $build"

tmp="$(mktemp -d)"
trap 'rm -rf "$tmp"' EXIT
unzip -q "$zip" -d "$tmp/in"

args=()
for framework in "$tmp/in/$XCFRAMEWORK"/*/QFieldEmbedded.framework; do
  plutil -replace CFBundleShortVersionString -string "$version" "$framework/Info.plist"
  plutil -replace CFBundleVersion -string "$build" "$framework/Info.plist"
  # The vendor's .o files are not part of the delivery; dsymutil warns once for each of them.
  dsymutil "$framework/QFieldEmbedded" -o "$framework.dSYM" 2>"$tmp/dsymutil.log" || { tail -5 "$tmp/dsymutil.log" >&2; die "dsymutil fehlgeschlagen"; }
  [ "$(uuids "$framework/QFieldEmbedded")" = "$(uuids "$framework.dSYM")" ] || die "dSYM passt nicht zu $framework"
  args+=(-framework "$framework" -debug-symbols "$framework.dSYM")
done
# Rebuilding registers the dSYMs in the xcframework, so Xcode copies them into the app archive.
xcodebuild -create-xcframework "${args[@]}" -output "$tmp/$XCFRAMEWORK" >/dev/null

if [ "$mode" = local ]; then
  mkdir -p Framework
  rm -rf "Framework/$XCFRAMEWORK"
  ditto "$tmp/$XCFRAMEWORK" "Framework/$XCFRAMEWORK"
  sed -i '' 's/^let useLocalFramework = .*/let useLocalFramework = true/' Package.swift
  echo "Installiert: Framework/$XCFRAMEWORK"
  exit 0
fi

ditto -c -k --norsrc --keepParent "$tmp/$XCFRAMEWORK" "$tmp/$XCFRAMEWORK.zip"
checksum="$(shasum -a 256 "$tmp/$XCFRAMEWORK.zip" | cut -d' ' -f1)"

read -r -p "Version $version committen, taggen, pushen und veröffentlichen? [j/N] " answer
[ "$answer" = j ] || die "Abgebrochen, nichts hochgeladen"

cp Package.swift "$tmp/Package.swift"
head="$(git rev-parse HEAD)"
rollback() {
  gh release delete "$version" --yes || echo "Entwurf $version bitte auf GitHub löschen" >&2
  git tag -d "$version" >/dev/null 2>&1 || true
  git reset -q "$head"
  cp "$tmp/Package.swift" Package.swift
  die "$1, alles zurückgesetzt"
}

# Draft first: if the big upload fails, neither commit nor tag has been pushed.
gh release create "$version" "$tmp/$XCFRAMEWORK.zip" --draft --title "$version" --notes "QFieldEmbedded $build" || rollback "Upload fehlgeschlagen"
sed -i '' -E \
  -e "s/^let useLocalFramework = .*/let useLocalFramework = false/" \
  -e "s#(releases/download/)[^/]+/#\1$version/#" \
  -e "s#(checksum: \")[0-9a-f]{64}#\1$checksum#" Package.swift
git commit -q -m "Update download-url and checksum for $version" Package.swift || rollback "Commit fehlgeschlagen"
git tag -a "$version" -m "$version" || rollback "Tag fehlgeschlagen"
git push --atomic origin main "$version" || rollback "Push fehlgeschlagen"
gh release edit "$version" --draft=false || die "Tag ist gepusht, das Release aber noch ein Entwurf. Nachholen mit: gh release edit $version --draft=false"
