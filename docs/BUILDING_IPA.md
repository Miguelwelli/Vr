# Building the iOS (.ipa) build

## Fastest way: GitHub Actions (already wired)

`.github/workflows/build-ipa.yml` runs on a `macos-15` runner on every push to
`main`/`arena/**`, on `v*` tags and on manual dispatch:

1. `Scripts/build-core.sh` — `cargo test` (host), then cross-compiles
   `PojarushCore` to `aarch64-apple-ios` and packs
   `Frameworks/PojarushCore.xcframework`.
2. `xcodegen generate` from `PojarushIOS/project.yml`.
3. `xcodebuild` (Release, iphoneos) → `PojarushIOS.app`.
4. Packages `Payload/PojarushIOS.app` into **`Pojarush_Test3-iOS.ipa`** and
   uploads it as the workflow artifact `Pojarush_Test3-iOS` (30 days). On a
   `v*` tag it also creates/updates a GitHub Release with the IPA attached.

Download it from the run's **Artifacts** section.

## Signing: unsigned by default, signed if you configure secrets

The default build passes `CODE_SIGNING_ALLOWED=NO`. That is deliberate: an IPA
signed with a personal certificate can only be installed by that team, and
sideloading tools (AltStore/SideStore/TrollStore) re-sign anyway. Install the
unsigned IPA with any of:

- **AltStore / SideStore** — open the `.ipa` in the app; it rewrites the
  bundle id to your App ID and signs with your free personal team. Free-team
  apps expire after 7 days; AltStore/SideStore refresh them in background.
- **Xcode (pessoal)** — open `PojarushIOS.xcodeproj` after running the scripts,
  set your personal team and run on the device.
- **TrollStore** — if your iOS version supports it.

### Signed CI build (optional)

Add these repository **secrets** and the workflow imports the certificate
into a temporary keychain and signs:

| Secret | Value |
|---|---|
| `IOS_CERTIFICATE_P12_BASE64` | base64 of your `.p12` (distribution/development cert + key) |
| `IOS_CERTIFICATE_PASSWORD` | password of that `.p12` |
| `IOS_PROVISIONING_PROFILE_BASE64` | base64 of the `.mobileprovision` for the app id |

And these repository **vars**:

| Var | Value |
|---|---|
| `BUNDLE_ID` | the app id in the provisioning profile (default `com.wanderstest3.pojarush.ios`) |
| `APPLE_TEAM_ID` | your Apple team id |

No secret is ever printed by the workflow.

## Local build on a Mac

Requirements: full Xcode, [XcodeGen](https://github.com/yonaskolb/XcodeGen)
(`brew install xcodegen`), Rust via rustup with the iOS target.

```sh
rustup target add aarch64-apple-ios
BUNDLE_ID=com.seunome.pojarush ./PojarushIOS/Scripts/build-ipa.sh
```

`build-ipa.sh` runs `build-core.sh`, generates the project, builds Release
for `iphoneos` and writes `PojarushIOS/build/Pojarush_Test3-iOS.ipa`.

Signed local build:

```sh
DEVELOPMENT_TEAM=YOURTEAMID \
SIGNING_IDENTITY="Apple Development: you@example.com (YOURTEAMID)" \
PROVISIONING_PROFILE=/path/to/profile.mobileprovision \
BUNDLE_ID=com.seunome.pojarush \
./PojarushIOS/Scripts/build-ipa.sh
```

To open the project interactively in Xcode first, run the two scripts'
steps manually (core first, then `xcodegen generate` in `PojarushIOS/`):
the app target links `Frameworks/PojarushCore.xcframework`, so it must exist
before the first build. `rm -rf PojarushIOS/Frameworks/*.xcframework` +
re-running `build-core.sh` refreshes it.

## Configuration constants

- Bundle id default: `com.wanderstest3.pojarush.ios` (override with
  `BUNDLE_ID` env/CI var — needed for personal-team installs, where the id
  must be unique to your team).
- Version mirrors the Android app: `MARKETING_VERSION 3.0.6`,
  `CURRENT_PROJECT_VERSION 1132` (`pojarush_version_code 113` × 10 + 2).
- Deployment target: iOS 17.0, iPhone + iPad.

## Troubleshooting

- **`xcodebuild` says signing identity not found (signed path):** check that
  the `.p12` contains the private key and that `IOS_CERTIFICATE_PASSWORD`
  matches; the workflow lists identities only in its own logs if you add a
  debug step — never commit the `.p12`.
- **App dismissed by iOS after 7 days:** free personal-team signature
  expiry. Re-install/refresh with AltStore/SideStore/Xcode.
- **`PojarushCore.xcframework` missing:** run `Scripts/build-core.sh`
  (needs `rustup target add aarch64-apple-ios` once).
- **XcodeGen `spec` errors:** the spec lives at `PojarushIOS/project.yml`;
  run `xcodegen generate` from that directory.
