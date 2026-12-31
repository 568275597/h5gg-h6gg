# H6GG 8.0.0 release

H6GG is an arm64 build based on H5GG-Revamped. The package targets iOS 15.0 and was built with the iPhoneOS 15.6 SDK and Theos.

The runtime allowlist contains `com.test.h5gg` and the explicitly enumerated range `com.tencent.xin1` through `com.tencent.xin10000`. Other Bundle IDs remain blocked. `setTargetProc` accepts only the current process.

This release includes:

- `H6GG.dylib`
- `H6GG.plist`
- `com.test.h6gg_8.0.0_iphoneos-arm.deb`
- `SHA256SUMS.txt`

The floating button finds the key window from the foreground `UIWindowScene` and waits until a usable window exists. The menu panel adapts to screen dimensions and the bilingual UI is scaled to 1.3. The package must still be confirmed on the authorized iOS test devices.

Build from `H5GG-Revamped` with `THEOS=/path/to/theos make package`.
## Search modes

The visible UI currently exposes exact-value search and nearby search in Index.html and Index-en.html. The JavaScript API in h5gg.mm also supports searchChange with Unchanged, Changed, Increased, and Decreased. These change filters are not shown as menu controls; an initial fuzzy or unknown-value scan is not exposed in the current UI.
