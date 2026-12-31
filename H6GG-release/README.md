# H6GG 8.0.0 release

H6GG is an arm64 build based on H5GG-Revamped. The package targets iOS 15.0 and was built with the iPhoneOS 15.6 SDK and Theos.

The runtime allowlist contains `com.test.h5gg` and the explicitly enumerated range `com.tencent.xin1` through `com.tencent.xin10000`. Other Bundle IDs remain blocked. `setTargetProc` accepts only the current process.

This release includes:

- `H6GG.dylib`
- `H6GG.plist`
- `com.test.h6gg_8.0.0_iphoneos-arm.deb`
- `SHA256SUMS.txt`

The floating button finds the key window from the foreground `UIWindowScene` and waits until a usable window exists. The menu panel adapts to screen dimensions and the bilingual UI is scaled to 1.3. The Chinese menu now includes unknown-value initial scans and the unchanged, changed, increased, and decreased refinement filters. Unknown scans sample evenly when the candidate count exceeds 250,000; later filters apply to the sampled set. The package must still be confirmed on the authorized iOS test devices.

Build from `H5GG-Revamped` with `THEOS=/path/to/theos make package`.
## Search modes

The Search Number dialog exposes exact-value search and an Unknown Value initial scan using the selected numeric type. The main panel shows nearby search beside Search Number and groups the remaining buttons by task. If the selected memory range contains more than 250,000 aligned candidates, the scan keeps a uniformly spaced sample capped at 250,000 and reports that to the user. Change filters then refine that initial candidate set.

